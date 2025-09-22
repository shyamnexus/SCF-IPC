#include "systimemanage.h"
#include "httpapi_chnstream.h"
#include "httpapi_optlog.h"
#include "httpapi_common.h"
#include "httpapi_session.h"
#include "NewEventAlarm.h"
#include "usermanage.h"
#include "dome_public.h"
#include "rsapplyparams.h"
#include "netinterface.h"
#ifdef _SUPPORT_THERMAL_
#include "thermalmanage.h"
#endif
#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
#include "privacyzone.h"
#endif
#include "json_param_manage.h"
#include "lightsiren_manager.h"
#include "sensormanage.h"
#include "mediamanage.h"
#include "pub_customer.h"

namespace mini_http
{
    
    void Handle_FlickerCtrl(int Flicker, IpcSysJsonPara::MainStreamParam_t *pstMainStreamParam,
                            IpcSysJsonPara::SubStreamParam_t *pstSubStreamParam,
                            IpcSysJsonPara::MobileStreamParam_t *pstMobileStreamParam, int channel)
    {
        if ((pstMainStreamParam == NULL) || (pstSubStreamParam == NULL) || (pstMobileStreamParam == NULL))
        {
            return;
        }

        if (Flicker == 0 || (Flicker == 3 && pIpcJParmManage().getFuncSwitch()->SupportHDPROFlickerCtrl == RS_TRUE)) /*50Hz*/
        {
            RS_S32 maxFps = 25;

#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_) || defined(_SDK_NT98529_) || defined(_SDK_NT98525_)
#if defined(_SDK_NT98529_)
            if (ProductType::Instance()->GetProductTypeInfo()->sensorType[channel] == SENSOR_SC4210)
#elif defined(_SDK_NT98525_)
            if (ProductType::Instance()->GetProductTypeInfo()->sensorType[channel] == SENSOR_SC200AI)
#else
            if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[channel] == SENSOR_IMX307_2M) ||
                (ProductType::Instance()->GetProductTypeInfo()->sensorType[channel] == SENSOR_SC2330) ||
                (ProductType::Instance()->GetProductTypeInfo()->sensorType[channel] == SENSOR_SC200AI))
#endif
            {
                const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
                GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

                if ((CIntelligent::Instance()->CheckAiSwitchValue(channel) == 0) && (pstCamera[channel].DwdrMode == 0))
                {
                    maxFps = 50;
                }
            }
#endif

             
            if (pstMainStreamParam[channel].Fps > maxFps)
            {
                 
                if (pstMainStreamParam[channel].IFrameInterval == pstMainStreamParam[channel].Fps)
                {
                    pstMainStreamParam[channel].IFrameInterval = maxFps;
                }
                else
                {
                    pstMainStreamParam[channel].IFrameInterval = maxFps * 2;
                }

                pstMainStreamParam[channel].Fps = maxFps;

                for (RS_S32 idx = 0; idx < 8; idx++)
                {
                    if (pstMainStreamParam[channel].RoiParam[idx].ROIBgFrameRate > maxFps)
                    {
                        pstMainStreamParam[channel].RoiParam[idx].ROIBgFrameRate = maxFps;
                    }
                }
            }

            if (pstSubStreamParam[channel].Fps > maxFps)
            {
                 
                if (pstSubStreamParam[channel].IFrameInterval == pstSubStreamParam[channel].Fps)
                {
                    pstSubStreamParam[channel].IFrameInterval = maxFps;
                }
                else
                {
                    pstSubStreamParam[channel].IFrameInterval = maxFps * 2;
                }

                pstSubStreamParam[channel].Fps = maxFps;

                for (RS_S32 idx = 0; idx < 8; idx++)
                {
                    if (pstSubStreamParam[channel].RoiParam[idx].ROIBgFrameRate > maxFps)
                    {
                        pstSubStreamParam[channel].RoiParam[idx].ROIBgFrameRate = maxFps;
                    }
                }
            }

            if (pstMobileStreamParam[channel].Fps > maxFps)
            {
                 
                if (pstMobileStreamParam[channel].IFrameInterval == pstMobileStreamParam[channel].Fps)
                {
                    pstMobileStreamParam[channel].IFrameInterval = maxFps;
                }
                else
                {
                    pstMobileStreamParam[channel].IFrameInterval = maxFps * 2;
                }

                pstMobileStreamParam[channel].Fps = maxFps;

                for (RS_S32 idx = 0; idx < 8; idx++)
                {
                    if (pstMobileStreamParam[channel].RoiParam[idx].ROIBgFrameRate > maxFps)
                    {
                        pstMobileStreamParam[channel].RoiParam[idx].ROIBgFrameRate = maxFps;
                    }
                }
            }
        }
        else if (Flicker == 1 || ((Flicker == 2 || Flicker == 4) && pIpcJParmManage().getFuncSwitch()->SupportHDPROFlickerCtrl == RS_TRUE)) /*60Hz*/
        {
            RS_S32 maxFps_50Hz = 25;
            RS_S32 maxFps_60Hz = 30;

#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_) || defined(_SDK_NT98529_) || defined(_SDK_NT98525_)
#if defined(_SDK_NT98529_)
            if (ProductType::Instance()->GetProductTypeInfo()->sensorType[channel] == SENSOR_SC4210)
#elif defined(_SDK_NT98525_)
            if (ProductType::Instance()->GetProductTypeInfo()->sensorType[channel] == SENSOR_SC200AI)
#else
            if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[channel] == SENSOR_IMX307_2M) ||
                (ProductType::Instance()->GetProductTypeInfo()->sensorType[channel] == SENSOR_SC2330) ||
                (ProductType::Instance()->GetProductTypeInfo()->sensorType[channel] == SENSOR_SC200AI))
#endif
            {
                const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
                GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                if ((CIntelligent::Instance()->CheckAiSwitchValue(channel) == 0) && (pstCamera[channel].DwdrMode == 0))
                {
                    maxFps_50Hz = 50;
                    maxFps_60Hz = 60;
                }
            }
#endif

#if defined(_SDK_NT98529_) && defined(_SDK_MEM_768M_) 
            if (CIntelligent::Instance()->CheckAiSwitchValue(channel))
            {
                maxFps_50Hz = 25;
                maxFps_60Hz = 25;
            }
#endif

            if (pstMainStreamParam[channel].Fps == maxFps_50Hz)
            {
                pstMainStreamParam[channel].Fps = maxFps_60Hz;

                if (pstMainStreamParam[channel].IFrameInterval == maxFps_50Hz)
                {
                    pstMainStreamParam[channel].IFrameInterval = maxFps_60Hz;
                }
                else
                {
                    pstMainStreamParam[channel].IFrameInterval = maxFps_60Hz * 2;
                }

                for (RS_S32 idx = 0; idx < 8; idx++)
                {
                    if (pstMainStreamParam[channel].RoiParam[idx].ROIBgFrameRate == maxFps_50Hz)
                    {
                        pstMainStreamParam[channel].RoiParam[idx].ROIBgFrameRate = maxFps_60Hz;
                    }
                }
            }

            if (pstSubStreamParam[channel].Fps == maxFps_50Hz)
            {
                pstSubStreamParam[channel].Fps = maxFps_60Hz;

                if (pstSubStreamParam[channel].IFrameInterval == maxFps_50Hz)
                {
                    pstSubStreamParam[channel].IFrameInterval = maxFps_60Hz;
                }
                else
                {
                    pstSubStreamParam[channel].IFrameInterval = maxFps_60Hz * 2;
                }

                for (RS_S32 idx = 0; idx < 8; idx++)
                {
                    if (pstSubStreamParam[channel].RoiParam[idx].ROIBgFrameRate == maxFps_50Hz)
                    {
                        pstSubStreamParam[channel].RoiParam[idx].ROIBgFrameRate = maxFps_60Hz;
                    }
                }
            }

            if (pstMobileStreamParam[channel].Fps == maxFps_50Hz)
            {
                pstMobileStreamParam[channel].Fps = maxFps_60Hz;

                if (pstMobileStreamParam[channel].IFrameInterval == maxFps_50Hz)
                {
                    pstMobileStreamParam[channel].IFrameInterval = maxFps_60Hz;
                }
                else
                {
                    pstMobileStreamParam[channel].IFrameInterval = maxFps_60Hz * 2;
                }

                for (RS_S32 idx = 0; idx < 8; idx++)
                {
                    if (pstMobileStreamParam[channel].RoiParam[idx].ROIBgFrameRate == maxFps_50Hz)
                    {
                        pstMobileStreamParam[channel].RoiParam[idx].ROIBgFrameRate = maxFps_60Hz;
                    }
                }
            }
        }
    }

    void action_OSDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        bool writelog = (type == ACTION_SET) ? true : false;
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, writelog);

        if (!rep.IsValid(user_name))
            return;

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);
        ApiObjectNode ndName("name");
        ApiNode<bool> ndNameShow("show");
        ApiRangeNode<string> ndNameText("text", 1, 31);
        ApiObjectNode ndPos("pos");
        ApiRangeNode<int> ndPosX("x", 0, 704);
        ApiRangeNode<int> ndPosY("y", 0, 576);
        ApiObjectNode ndDateTime("datetime");
        ApiObjectNode ndTime("time");
        ApiRangeNode<int> ndYear("year", 0, 9999);
        ApiRangeNode<int> ndMonth("month", 1, 12);
        ApiRangeNode<int> ndDay("day", 0, 31);
        ApiRangeNode<int> ndHour("hour", 0, 23);
        ApiRangeNode<int> ndMinute("minute", 0, 59);
        ApiRangeNode<int> ndSecond("second", 0, 59);
        ApiNode<bool> ndDateShow("show");
        ApiFixedNode<string, 3> ndDateFormat("date_format", list_of("MM/DD/YYYY")("YYYY-MM-DD")("DD/MM/YYYY"), list_of(0)(1)(2));
        ApiFixedNode<int, 2> ndTimeFormat("time_format", list_of(24)(12), false, 0);
        ApiFixedNode<string, 5> ndHDPRO_RefreshRate("refresh_rate", list_of("Outdoor_50Hz")("Outdoor_60Hz")("Indoor_50Hz")("Indoor_60Hz")("Disable"), list_of(0)(1)(3)(4)(2));
        ApiFixedNode<string, 2> ndRefreshRate("refresh_rate", list_of("50Hz")("60Hz"), list_of(0)(1));
        ApiRangeNode<int> ndtimeout("default_timeout", 0, 65536);

#ifdef _SUPPORT_INT_V3_
        ApiObjectNode ndAlarm("alarm");
        ApiRangeNode<string> ndAlarmText("text", 1, 32);
        ApiNode<bool> ndAlarmSwitch("show");
#endif

        ApiNode<bool> ndOsdInvertShow("osd_invert");
        ApiRangeNode<int> ndPosRight("right", 0, 704);
        ApiRangeNode<int> ndPosBottom("bottom", 0, 576);

        ApiNode<bool> ndCovert("privacy_protection"); 
#if defined(__PLATFORM_NT9856X__)
        ApiNode<bool> ndFlickerlessSwitch("flickerless_switch"); 
#endif

        string Transfer;
        int nValue = 0;
        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
            if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                rep.AddMember(ndtimeout, 60000); // ms
            }
#endif
            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                bool bFind;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));

                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);

                    if (retValue != rep.GetDoc())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

                hl::json::Value &nameItem = rep.AddItemsMemberRange(ndName, &channelItem);
                rep.AddItemsMemberRange(ndNameShow, &nameItem);
                Transfer = "Camera";
                ndNameText.SetDefaultValue(Transfer);
                rep.AddItemsMemberRange(ndNameText, &nameItem, "", "", AutoReply::MODE_R, true, true);

                hl::json::Value &posItem = rep.AddItemsMemberRange(ndPos, &nameItem);
                rep.AddItemsMemberRange(ndPosX, &posItem);
                rep.AddItemsMemberRange(ndPosY, &posItem);

                hl::json::Value &dateItem = rep.AddItemsMemberRange(ndDateTime, &channelItem);
                rep.AddItemsMemberRange(ndDateShow, &dateItem);
                if (!ch)
                {
                    rep.AddItemsMemberRange(ndDateFormat, &dateItem);
                    rep.AddItemsMemberRange(ndTimeFormat, &dateItem, "", "hour");
                }

                hl::json::Value &timeObj = rep.AddItemsMemberRange(ndTime, &dateItem);
                rep.AddItemsMemberRange(ndYear, &timeObj);
                rep.AddItemsMemberRange(ndMonth, &timeObj);
                rep.AddItemsMemberRange(ndDay, &timeObj);
                rep.AddItemsMemberRange(ndHour, &timeObj);
                rep.AddItemsMemberRange(ndMinute, &timeObj);
                rep.AddItemsMemberRange(ndSecond, &timeObj);

                hl::json::Value &posDateItem = rep.AddItemsMemberRange(ndPos, &dateItem);
                rep.AddItemsMemberRange(ndPosX, &posDateItem);
                rep.AddItemsMemberRange(ndPosY, &posDateItem);

#ifdef _SUPPORT_INT_V3_
                hl::json::Value &AlarmItem = rep.AddItemsMemberRange(ndAlarm, &channelItem);
                rep.AddItemsMemberRange(ndAlarmSwitch, &AlarmItem);

                Transfer = "Alarm Pos";
                ndAlarmText.SetDefaultValue(Transfer);
                rep.AddItemsMemberRange(ndAlarmText, &AlarmItem, "", "", AutoReply::MODE_R, true, true);

                hl::json::Value &AlarmPosItem = rep.AddItemsMemberRange(ndPos, &AlarmItem);
                rep.AddItemsMemberRange(ndPosX, &AlarmPosItem);
                rep.AddItemsMemberRange(ndPosY, &AlarmPosItem);
#endif

#if defined(_SUPPORT_THERMAL_)
                if (ch < MAX_OPTICAL_CHN_NUM)
#endif
                {
                    if (cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)
                    {
                        rep.AddItemsMemberRange(ndHDPRO_RefreshRate, &channelItem);
                    }
                    else
                    {
                        rep.AddItemsMemberRange(ndRefreshRate, &channelItem);
                    }
                }

#ifdef _SUPPORT_PIC_PRIVACY_
                if (cpstFuncSwitch->SupportInprivateMode)
                {
#ifdef __PLATFORM_NT9853X__ 
                    if ((RS_FALSE == pIpcJParmManage().getFuncSwitch()->FishEyeEnable) || (ch == 0))
#endif
                    {
                        rep.AddItemsMemberRange(ndCovert, &channelItem);
                    }
                }
#endif

#ifdef __PLATFORM_NT9856X__
                rep.AddItemsMemberRange(ndFlickerlessSwitch, &channelItem);
#endif
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
            GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
            const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
            GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
            const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
            GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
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

                rep.AddMember(ndStatus, 1, &objChannel);

                hl::json::Value objName(hl::json::kObjectType);
                rep.AddMember(ndNameShow, pstOsdParam[ch][OSD_CHN_NAME].OSDSwitch, &objName);
                Transfer = pstOsdParam[ch][OSD_CHN_NAME].Content;
                rep.AddMember(ndNameText, Transfer, &objName);

                hl::json::Value obj1(hl::json::kObjectType);
                rep.AddMember(ndPosX, pstOsdParam[ch][OSD_CHN_NAME].Rect.X, &obj1);
                rep.AddMember(ndPosY, pstOsdParam[ch][OSD_CHN_NAME].Rect.Y, &obj1);
                rep.AddMember(ndPos, obj1, &objName);
                rep.AddMember(ndName, objName, &objChannel);

#ifdef _SUPPORT_INT_V3_
                hl::json::Value objAlarm(hl::json::kObjectType);
#ifdef _SUPPORT_PIC_PRIVACY_
                rep.AddMember(ndAlarmSwitch, (pstOsdParam[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch == 1) ? 0 : pstOsdParam[ch][OSD_CHN_ALARM].OSDSwitch, &objAlarm);
#endif
                Transfer = "Alarm Pos";
                rep.AddMember(ndAlarmText, Transfer, &objAlarm);
                hl::json::Value objAlarmPos(hl::json::kObjectType);
                rep.AddMember(ndPosX, pstOsdParam[ch][OSD_CHN_ALARM].Rect.X, &objAlarmPos);
                rep.AddMember(ndPosY, pstOsdParam[ch][OSD_CHN_ALARM].Rect.Y, &objAlarmPos);
                rep.AddMember(ndPos, objAlarmPos, &objAlarm);
                rep.AddMember(ndAlarm, objAlarm, &objChannel);
#endif

                hl::json::Value objTime(hl::json::kObjectType);
                rep.AddMember(ndDateShow, pstOsdParam[ch][OSD_PREVIEW_TIME].OSDSwitch, &objTime);

                
                
                rep.AddMember(ndDateFormat, pstSysGenParam->DateMode, &objTime);
                rep.AddMember(ndTimeFormat, pstSysGenParam->TimeMode, &objTime);

                DateTime_t stDateTime = SysTimeManage::GetSysTime();

                hl::json::Value objOsTime(hl::json::kObjectType);
                rep.AddMember(ndYear, stDateTime.year, &objOsTime);
                rep.AddMember(ndMonth, stDateTime.month, &objOsTime);
                rep.AddMember(ndDay, stDateTime.day, &objOsTime);
                rep.AddMember(ndHour, stDateTime.hour, &objOsTime);
                rep.AddMember(ndMinute, stDateTime.minute, &objOsTime);
                rep.AddMember(ndSecond, stDateTime.second, &objOsTime);
                rep.AddMember(ndTime, objOsTime, &objTime);

                hl::json::Value obj2(hl::json::kObjectType);
                rep.AddMember(ndPosX, pstOsdParam[ch][OSD_PREVIEW_TIME].Rect.X, &obj2);
                rep.AddMember(ndPosY, pstOsdParam[ch][OSD_PREVIEW_TIME].Rect.Y, &obj2);
                rep.AddMember(ndPos, obj2, &objTime);
                rep.AddMember(ndDateTime, objTime, &objChannel);

#if defined(_SUPPORT_THERMAL_)
                if (ch < MAX_OPTICAL_CHN_NUM)
#endif
                {
                    if (cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)
                    {
                        rep.AddMember(ndHDPRO_RefreshRate, pstCamera[ch].FlickerCtrl, &objChannel);
                    }
                    else
                    {
                        rep.AddMember(ndRefreshRate, pstCamera[ch].FlickerCtrl, &objChannel);
                    }
                }

#ifdef _SUPPORT_PIC_PRIVACY_
                if (cpstFuncSwitch->SupportInprivateMode)
                {
#ifdef __PLATFORM_NT9853X__ 
                    if ((RS_FALSE == pIpcJParmManage().getFuncSwitch()->FishEyeEnable) || (ch == 0))
#endif
                    {
                        rep.AddMember(ndCovert, pstOsdParam[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch, &objChannel);
                    }
                }
#endif

#ifdef __PLATFORM_NT9856X__
                rep.AddMember(ndFlickerlessSwitch, pstSysGenParam->FlickerLessSwitch, &objChannel);
#endif
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::OSDParam_t OsdPram[MAX_CHN_NUM][MAX_OSD_NUM], OsdPramBp[MAX_CHN_NUM][MAX_OSD_NUM];
            IpcSysJsonPara::CameraParam_t cameraParam[MAX_CHN_NUM], cameraParamBp[MAX_CHN_NUM];
            IpcSysJsonPara::CameraParam_t cameraParam_night[MAX_CHN_NUM], cameraParam_night_Bp[MAX_CHN_NUM];
            IpcSysJsonPara::MainStreamParam_t MainStreamParam[MAX_CHN_NUM], MainStreamParamBp[MAX_CHN_NUM];
            IpcSysJsonPara::SubStreamParam_t SubStreamParam[MAX_CHN_NUM], SubStreamParamBp[MAX_CHN_NUM];
            IpcSysJsonPara::MobileStreamParam_t MobileStreamParam[MAX_CHN_NUM], MobileStreamParamBp[MAX_CHN_NUM];
            IpcSysJsonPara::SysGeneralParam_t SysGenParam, SysGenParamBp;
            int hdvalue = -1;
            unsigned int u32ChnParamBit = 0;

            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, SysGenParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraParam_night);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, MainStreamParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, SubStreamParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, MobileStreamParam);

            rs_memcpy_s(&SysGenParamBp, sizeof(SysGenParam), &SysGenParam, sizeof(SysGenParam));
            rs_memcpy_s(OsdPramBp, sizeof(OsdPram), OsdPram, sizeof(OsdPram));
            rs_memcpy_s(cameraParamBp, sizeof(cameraParam), cameraParam, sizeof(cameraParam));
            rs_memcpy_s(cameraParam_night_Bp, sizeof(cameraParam_night), cameraParam_night, sizeof(cameraParam_night));
            rs_memcpy_s(MainStreamParamBp, sizeof(MainStreamParam), MainStreamParam, sizeof(MainStreamParam));
            rs_memcpy_s(SubStreamParamBp, sizeof(SubStreamParam), SubStreamParam, sizeof(SubStreamParam));
            rs_memcpy_s(MobileStreamParamBp, sizeof(MobileStreamParam), MobileStreamParam, sizeof(MobileStreamParam));
            
            auto it = ApiSessionManage::instanc()->m_ManualFlag.find("privatemode");
            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                bool bFind = false;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                httpoptlog::WebEventOptLog optlog(NET_CLT_OSDSET, atoi(user_name.c_str()), remoteip);

                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, ch);
                    }

#if defined(_SUPPORT_THERMAL_)
                    if (ch < MAX_OPTICAL_CHN_NUM)
#endif
                    {
                        if (cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)
                        {
                            if (rep.FindMember(ndHDPRO_RefreshRate, hdvalue, &objChannel))
                            {
                                nValue = hdvalue;
                            }
                        }
                        else
                        {
                            if (rep.FindMember(ndRefreshRate, hdvalue, &objChannel))
                            {
                                nValue = hdvalue;
                            }
                        }

                        if (hdvalue != -1)
                        {
                            if (cameraParam[ch].FlickerCtrl != nValue)
                            {
                                Handle_FlickerCtrl(nValue, MainStreamParam, SubStreamParam, MobileStreamParam, ch);
                            }

                            cameraParam[ch].FlickerCtrl = nValue;

                            if (cpstFuncSwitch->BlackWhiteColorEnable)
                            {
                                cameraParam_night[ch].FlickerCtrl = nValue;
                            }
                        }
                    }

#if defined(_SUPPORT_THERMAL_)
                    if (ch >= MAX_OPTICAL_CHN_NUM)
                    {
                        if (cameraParam[ch].FlickerCtrl != cameraParam[0].FlickerCtrl)
                        {
                            cameraParam[ch].FlickerCtrl = cameraParam[0].FlickerCtrl;
                            Handle_FlickerCtrl(cameraParam[0].FlickerCtrl, MainStreamParam, SubStreamParam, MobileStreamParam, ch);
                        }
                    }
#endif

#ifdef _SUPPORT_PIC_PRIVACY_
                    if (cpstFuncSwitch->SupportInprivateMode && rep.FindMember(ndCovert, nValue, &objChannel))
                    {
                        OsdPram[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch = nValue;

                        
#ifdef __PLATFORM_NT9853X__
                        if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
                        {
                            for (unsigned char u8Chn = 0; u8Chn < MAX_CHN_NUM; u8Chn++)
                            {
                                OsdPram[u8Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch = nValue;
                                SET_BIT_UNINT(&u32ChnParamBit, u8Chn);
                            }
                        }
#endif
                        if(nValue)
                                SET_BIT_BYTE(&it->second, ch);
                            else
                                CLR_BIT_BYTE(&it->second, ch);
                    }
#endif

#ifdef __PLATFORM_NT9856X__
                    if (rep.FindMember(ndFlickerlessSwitch, nValue, &objChannel))
                    {
                        SysGenParam.FlickerLessSwitch = nValue;
                    }
#endif

                    const hl::json::Value &objName = rep.FindMember(ndName, bFind, &objChannel);

                    if (bFind && objName.IsObject())
                    {
                        if (rep.FindMember(ndNameShow, nValue, &objName))
                        {
                            OsdPram[ch][OSD_CHN_NAME].OSDSwitch = nValue;
                        }

                        if (rep.FindMember(ndNameText, Transfer, &objName))
                        {
                            Filter_IllegalText(Transfer, Transfer.size(), OsdPram[ch][OSD_CHN_NAME].Content, sizeof(OsdPram[ch][OSD_CHN_NAME].Content));
                        }

                        const hl::json::Value &obj1 = rep.FindMember(ndPos, bFind, &objName);

                        if (bFind && obj1.IsObject())
                        {
                            if (rep.FindMember(ndPosX, nValue, &obj1))
                            {
                                OsdPram[ch][OSD_CHN_NAME].Rect.X = nValue;
                            }

                            if (rep.FindMember(ndPosY, nValue, &obj1))
                            {
                                OsdPram[ch][OSD_CHN_NAME].Rect.Y = nValue;
                            }

                            unsigned char OSDEdge = 0;
                            if (rep.FindMember(ndPosRight, nValue, &obj1))
                            {
                                if (nValue == 0)
                                {
                                    SET_BIT(&OSDEdge, 2); 
                                }
                            }
                            if (rep.FindMember(ndPosBottom, nValue, &obj1))
                            {
                                if (nValue == 0)
                                {
                                    SET_BIT(&OSDEdge, 3); 
                                }
                            }

                            if (OsdPram[ch][OSD_CHN_NAME].Rect.X != OsdPramBp[ch][OSD_CHN_NAME].Rect.X ||
                                OsdPram[ch][OSD_CHN_NAME].Rect.Y != OsdPramBp[ch][OSD_CHN_NAME].Rect.Y)
                            {
                                OsdPram[ch][OSD_CHN_NAME].OSDEdge = OSDEdge;
                            }
                        }
                    }

#ifdef _SUPPORT_INT_V3_
                    const hl::json::Value &objAlarm = rep.FindMember(ndAlarm, bFind, &objChannel);

                    if (bFind && objAlarm.IsObject())
                    {
                        const hl::json::Value &objAlarmPos = rep.FindMember(ndPos, bFind, &objAlarm);

                        if (bFind && objAlarmPos.IsObject())
                        {
                            if (rep.FindMember(ndPosX, nValue, &objAlarmPos))
                            {
                                OsdPram[ch][OSD_CHN_ALARM].Rect.X = nValue;
                            }

                            if (rep.FindMember(ndPosY, nValue, &objAlarmPos))
                            {
                                OsdPram[ch][OSD_CHN_ALARM].Rect.Y = nValue;
                            }
                        }
                    }

                    OsdPram[ch][OSD_CHN_ALARM].OSDType = OSD_CHN_ALARM;
#endif

                    const hl::json::Value &objTime = rep.FindMember(ndDateTime, bFind, &objChannel);

                    if (bFind && objTime.IsObject())
                    {
                        if (rep.FindMember(ndDateShow, nValue, &objTime))
                        {
                            OsdPram[ch][OSD_PREVIEW_TIME].OSDSwitch = nValue;
                        }

#if defined(_UI_5_0_)
                        if (!ch)
                        {
                            int dateformat, timeformat;

                            if (rep.FindMember(ndDateFormat, dateformat, &objTime) && rep.FindMember(ndTimeFormat, timeformat, &objTime))
                            {
                                SysGenParam.TimeMode = timeformat;
                                SysGenParam.DateMode = dateformat;
                            }
                        }
#endif

                        const hl::json::Value &obj1 = rep.FindMember(ndPos, bFind, &objTime);

                        if (bFind && obj1.IsObject())
                        {
                            if (rep.FindMember(ndPosX, nValue, &obj1))
                            {
                                OsdPram[ch][OSD_PREVIEW_TIME].Rect.X = nValue;
                            }

                            if (rep.FindMember(ndPosY, nValue, &obj1))
                            {
                                OsdPram[ch][OSD_PREVIEW_TIME].Rect.Y = nValue;
                            }

                            unsigned char OSDEdge = 0;
                            if (rep.FindMember(ndPosRight, nValue, &obj1))
                            {
                                if (nValue == 0)
                                {
                                    SET_BIT(&OSDEdge, 2); 
                                }
                            }
                            if (rep.FindMember(ndPosBottom, nValue, &obj1))
                            {
                                if (nValue == 0)
                                {
                                    SET_BIT(&OSDEdge, 3); 
                                }
                            }
                            if (OsdPram[ch][OSD_PREVIEW_TIME].Rect.X != OsdPramBp[ch][OSD_PREVIEW_TIME].Rect.X ||
                                OsdPram[ch][OSD_PREVIEW_TIME].Rect.Y != OsdPramBp[ch][OSD_PREVIEW_TIME].Rect.Y)
                            {
                                OsdPram[ch][OSD_PREVIEW_TIME].OSDEdge = OSDEdge;
                            }
                        }
                    }
                }

                if (rep.HasInValidMember())
                {
                    optlog.SetOpResult(RE_PARA_CHECK_ERROR);
                    return rep.SetRespond(0, "The request data error!");
                }
            }

			bool isSaveFlash = false;
			if(memcmp(&cameraParam, &cameraParamBp, sizeof(cameraParam)) || \
				memcmp(&cameraParam_night, &cameraParam_night_Bp, sizeof(cameraParam_night)) || \
				memcmp(&SysGenParam, &SysGenParamBp, sizeof(SysGenParam)) || \
				memcmp(&MainStreamParam, &MainStreamParamBp, sizeof(MainStreamParam)) || \
				memcmp(&SubStreamParam, &SubStreamParamBp, sizeof(SubStreamParam)) || \
				memcmp(&MobileStreamParam, &MobileStreamParamBp, sizeof(MobileStreamParam)) || \
				memcmp(&OsdPram, &OsdPramBp, sizeof(OsdPram)))
			{
				isSaveFlash = true;
			}
            
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraParam, u32ChnParamBit, false);
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraParam_night, u32ChnParamBit, false);
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, SysGenParam, false);
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, MainStreamParam, u32ChnParamBit, false);
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, SubStreamParam, u32ChnParamBit, false);
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, MobileStreamParam, u32ChnParamBit, false);
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram, u32ChnParamBit, isSaveFlash); 

            if (memcmp(cameraParam, cameraParamBp, sizeof(cameraParam)))
            {
				for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    if (CHK_BIT_UNINT(&u32ChnParamBit, s32Chn))
                    {
						std::vector<std::string> vesubsUrl;
						if (cameraParam[s32Chn].FlickerCtrl != cameraParamBp[s32Chn].FlickerCtrl)
						{
							mini_http::API_SETTING_TYPE_E pgTypeArr[] = {mini_http::AST_MainStreamConfig,
																			mini_http::AST_SubStreamConfig,
																			mini_http::AST_MobileStreamConfig};
							for (int i = 0; i < 3; i++)
							{
								auto iter_supApi = ApiSessionManage::instanc()->m_mSupportSubscribeApi.find(pgTypeArr[i]);
								if (iter_supApi != ApiSessionManage::instanc()->m_mSupportSubscribeApi.end())
								{
									std::string subsUrl = iter_supApi->second + "Get";
									std::string RangeUrl = iter_supApi->second + "Range";
									if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
									{
										vesubsUrl.push_back(subsUrl);
										vesubsUrl.push_back(RangeUrl);
									}
								}
							}

							ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vesubsUrl);
						}
					}
				}

                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraParamBp, cameraParam, u32ChnParamBit);
            }

            if (memcmp(cameraParam_night, cameraParam_night_Bp, sizeof(cameraParam_night)))
            {
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraParam_night_Bp, cameraParam_night, u32ChnParamBit);
            }

#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
            if (pIpcJParmManage().getFuncSwitch()->CGJFlag && cpstFuncSwitch->SupportInprivateMode)
            {
                bool isopen = false;
#ifdef _SUPPORT_PIC_PRIVACY_
                if (OsdPram[0][OSD_CHN_PRIVACY_PIC].OSDSwitch != OsdPramBp[0][OSD_CHN_PRIVACY_PIC].OSDSwitch)
                {
                    isopen = true;
                }
#endif
                pCMainThread()->DillwithCGJCOVER(isopen);
            }
#endif

            if (memcmp(OsdPram, OsdPramBp, sizeof(OsdPram)))
            {
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, OsdPramBp, OsdPram, u32ChnParamBit);
            }

            if (memcmp(&SysGenParam, &SysGenParamBp, sizeof(SysGenParam)))
            {
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_GENERAL, &SysGenParamBp, &SysGenParam);
            }

            if (memcmp(MainStreamParam, MainStreamParamBp, sizeof(MainStreamParam)))
            {
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, MainStreamParamBp, MainStreamParam, u32ChnParamBit);
            }

            if (memcmp(SubStreamParam, SubStreamParamBp, sizeof(SubStreamParam)))
            {
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, SubStreamParamBp, SubStreamParam, u32ChnParamBit);
            }

            if (memcmp(MobileStreamParam, MobileStreamParamBp, sizeof(MobileStreamParam)))
            {
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, MobileStreamParamBp, MobileStreamParam, u32ChnParamBit);
            }
        }
    }

    void action_rangeOSDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_LiveConfig);
    }

    void action_getOSDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_LiveConfig);
    }

    void action_setOSDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_LiveConfig);
    }

    void ConfigExposureParam(int s32Chn, ApiFixedNode<string, 30> &ndTimeExposure, ApiFixedNode<string, 30> &ndTimeExposure_Max,
                             ApiFixedNode<string, 30> &ndTimeExposure_Min, const IpcSysJsonPara::CameraParam_t *pCamera) // setMode: 0:daylight   1:night
    {
        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        SdkCp::HdrType_E eHdrType = SdkCp::NOT_SUPPORT_HDR_E;

        eHdrType = SensorManage::Instance()->GetHdrType(s32Chn);

        std::map<int, std::string> mExposureParam, mExposureParam_MinMax;

        unsigned char u8Flicker = 0;                                                                                                      // 0:50Hz, 1:60Hz, 2:disable
        if (pCamera[s32Chn].FlickerCtrl == 0 || (pCamera[s32Chn].FlickerCtrl == 3 && cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)) // 50HZ
        {
            u8Flicker = 0;
        }
        else if (pCamera[s32Chn].FlickerCtrl == 1 || (pCamera[s32Chn].FlickerCtrl == 4 && cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)) // 60HZ
        {
            u8Flicker = 1;
        }
        else if (pCamera[s32Chn].FlickerCtrl == 2 && cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)
        {
            u8Flicker = 2;

            if ((eHdrType == SdkCp::DWDR_E) || (pCamera[s32Chn].DwdrMode == 0))
            {
                mExposureParam.insert(std::pair<int, std::string>(0, "1/5"));
                mExposureParam.insert(std::pair<int, std::string>(1, "1/8"));
                mExposureParam.insert(std::pair<int, std::string>(2, "1/15"));
            }

            mExposureParam.insert(std::pair<int, std::string>(3, "1/25"));
            mExposureParam.insert(std::pair<int, std::string>(4, "1/30"));
            mExposureParam.insert(std::pair<int, std::string>(5, "1/50"));
            mExposureParam.insert(std::pair<int, std::string>(6, "1/60"));
            mExposureParam.insert(std::pair<int, std::string>(7, "1/100"));
            mExposureParam.insert(std::pair<int, std::string>(8, "1/120"));
            mExposureParam.insert(std::pair<int, std::string>(9, "1/150"));
            mExposureParam.insert(std::pair<int, std::string>(10, "1/180"));
            mExposureParam.insert(std::pair<int, std::string>(11, "1/200"));
            mExposureParam.insert(std::pair<int, std::string>(12, "1/240"));
            mExposureParam.insert(std::pair<int, std::string>(13, "1/250"));
            mExposureParam.insert(std::pair<int, std::string>(14, "1/300"));
            mExposureParam.insert(std::pair<int, std::string>(15, "1/360"));
            mExposureParam.insert(std::pair<int, std::string>(16, "1/480"));
            mExposureParam.insert(std::pair<int, std::string>(17, "1/500"));
            mExposureParam.insert(std::pair<int, std::string>(18, "1/600"));
            mExposureParam.insert(std::pair<int, std::string>(19, "1/700"));
            mExposureParam.insert(std::pair<int, std::string>(20, "1/1000"));
            mExposureParam.insert(std::pair<int, std::string>(21, "1/1500"));
            mExposureParam.insert(std::pair<int, std::string>(22, "1/2500"));
            mExposureParam.insert(std::pair<int, std::string>(23, "1/5000"));
            mExposureParam.insert(std::pair<int, std::string>(24, "1/10000"));
            mExposureParam.insert(std::pair<int, std::string>(25, "1/12000"));
            mExposureParam.insert(std::pair<int, std::string>(26, "1/20000"));
        }

        if (u8Flicker != 2)
        {
            if ((eHdrType == SdkCp::DWDR_E) || !pCamera->DwdrMode)
            {
                mExposureParam_MinMax.insert(std::pair<int, std::string>(0, "1/5"));
                mExposureParam_MinMax.insert(std::pair<int, std::string>(1, "1/8"));
                mExposureParam_MinMax.insert(std::pair<int, std::string>(2, "1/15"));
            }
            if (u8Flicker)
            {
                mExposureParam_MinMax.insert(std::pair<int, std::string>(4, "1/30"));
                mExposureParam_MinMax.insert(std::pair<int, std::string>(6, "1/60"));
                mExposureParam_MinMax.insert(std::pair<int, std::string>(8, "1/120"));
            }
            else
            {
                mExposureParam_MinMax.insert(std::pair<int, std::string>(3, "1/25"));
                mExposureParam_MinMax.insert(std::pair<int, std::string>(5, "1/50"));
                mExposureParam_MinMax.insert(std::pair<int, std::string>(7, "1/100"));
            }

            mExposureParam_MinMax.insert(std::pair<int, std::string>(9, "1/150"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(10, "1/180"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(11, "1/200"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(12, "1/240"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(13, "1/250"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(14, "1/300"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(15, "1/360"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(16, "1/480"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(17, "1/500"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(18, "1/600"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(19, "1/700"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(20, "1/1000"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(21, "1/1500"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(22, "1/2500"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(23, "1/5000"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(24, "1/10000"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(25, "1/12000"));
            mExposureParam_MinMax.insert(std::pair<int, std::string>(26, "1/20000"));

             
            if (cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)
            {
                if ((pCamera[s32Chn].FlickerCtrl == 0) || (pCamera[s32Chn].FlickerCtrl == 3))
                {
                    mExposureParam.insert(std::pair<int, std::string>(3, "1/25"));
                    mExposureParam.insert(std::pair<int, std::string>(5, "1/50"));
                    mExposureParam.insert(std::pair<int, std::string>(7, "1/100"));
                }
                else if (pCamera[s32Chn].FlickerCtrl == 1)
                {
                    mExposureParam.insert(std::pair<int, std::string>(2, "1/15"));
                    mExposureParam.insert(std::pair<int, std::string>(4, "1/30"));
                    mExposureParam.insert(std::pair<int, std::string>(6, "1/60"));
                    mExposureParam.insert(std::pair<int, std::string>(8, "1/120"));
                }
                else if (pCamera[s32Chn].FlickerCtrl == 4)
                {
                    mExposureParam.insert(std::pair<int, std::string>(4, "1/30"));
                    mExposureParam.insert(std::pair<int, std::string>(6, "1/60"));
                    mExposureParam.insert(std::pair<int, std::string>(8, "1/120"));
                }
            }
            else
            {
                if ((eHdrType == SdkCp::DWDR_E) || !pCamera->DwdrMode)
                {
                    mExposureParam.insert(std::pair<int, std::string>(0, "1/5"));
                    mExposureParam.insert(std::pair<int, std::string>(1, "1/8"));
                    mExposureParam.insert(std::pair<int, std::string>(2, "1/15"));
                }
                if (u8Flicker)
                {
                    mExposureParam.insert(std::pair<int, std::string>(4, "1/30"));
                    mExposureParam.insert(std::pair<int, std::string>(6, "1/60"));
                    mExposureParam.insert(std::pair<int, std::string>(8, "1/120"));
                }
                else
                {
                    mExposureParam.insert(std::pair<int, std::string>(3, "1/25"));
                    mExposureParam.insert(std::pair<int, std::string>(5, "1/50"));
                    mExposureParam.insert(std::pair<int, std::string>(7, "1/100"));
                }

                mExposureParam.insert(std::pair<int, std::string>(9, "1/150"));
                mExposureParam.insert(std::pair<int, std::string>(10, "1/180"));
                mExposureParam.insert(std::pair<int, std::string>(11, "1/200"));
                mExposureParam.insert(std::pair<int, std::string>(12, "1/240"));
                mExposureParam.insert(std::pair<int, std::string>(13, "1/250"));
                mExposureParam.insert(std::pair<int, std::string>(14, "1/300"));
                mExposureParam.insert(std::pair<int, std::string>(15, "1/360"));
                mExposureParam.insert(std::pair<int, std::string>(16, "1/480"));
                mExposureParam.insert(std::pair<int, std::string>(17, "1/500"));
                mExposureParam.insert(std::pair<int, std::string>(18, "1/600"));
                mExposureParam.insert(std::pair<int, std::string>(19, "1/700"));
                mExposureParam.insert(std::pair<int, std::string>(20, "1/1000"));
                mExposureParam.insert(std::pair<int, std::string>(21, "1/1500"));
                mExposureParam.insert(std::pair<int, std::string>(22, "1/2500"));
                mExposureParam.insert(std::pair<int, std::string>(23, "1/5000"));
                mExposureParam.insert(std::pair<int, std::string>(24, "1/10000"));
                mExposureParam.insert(std::pair<int, std::string>(25, "1/12000"));
                mExposureParam.insert(std::pair<int, std::string>(26, "1/20000"));
            }
        }

        ndTimeExposure.Clear();
        for (auto iter = mExposureParam.begin(); iter != mExposureParam.end(); iter++)
        {
            ndTimeExposure.AddValue(iter->second, iter->first);
        }

        ndTimeExposure_Min.Clear();
        ndTimeExposure_Max.Clear();
        for (auto iter = mExposureParam_MinMax.begin(); iter != mExposureParam_MinMax.end(); iter++)
        {
            ndTimeExposure_Min.AddValue(iter->second, iter->first);
            ndTimeExposure_Max.AddValue(iter->second, iter->first);
        }
    }

    void ConfigExposureParam(int s32Chn, ApiFixedNode<string, 30> &ndTimeExposure, const IpcSysJsonPara::CameraParam_t *pCamera)
    {
        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        SdkCp::HdrType_E eHdrType = SdkCp::NOT_SUPPORT_HDR_E;

        eHdrType = SensorManage::Instance()->GetHdrType(s32Chn);

        std::map<int, std::string> mExposureParam;

        unsigned char u8Flicker = 0;                                                                                                      // 0:50Hz, 1:60Hz, 2:disable
        if (pCamera[s32Chn].FlickerCtrl == 0 || (pCamera[s32Chn].FlickerCtrl == 3 && cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)) // 50HZ
        {
            u8Flicker = 0;
        }
        else if (pCamera[s32Chn].FlickerCtrl == 1 || (pCamera[s32Chn].FlickerCtrl == 4 && cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)) // 60HZ
        {
            u8Flicker = 1;
        }
        else if (pCamera[s32Chn].FlickerCtrl == 2 && cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)
        {
            u8Flicker = 2;
            if ((eHdrType == SdkCp::DWDR_E) || (pCamera[s32Chn].DwdrMode == 0))
            {
                mExposureParam.insert(std::pair<int, std::string>(0, "1/5"));
                mExposureParam.insert(std::pair<int, std::string>(1, "1/8"));
                mExposureParam.insert(std::pair<int, std::string>(2, "1/15"));
            }

            mExposureParam.insert(std::pair<int, std::string>(3, "1/25"));
            mExposureParam.insert(std::pair<int, std::string>(4, "1/30"));
            mExposureParam.insert(std::pair<int, std::string>(5, "1/50"));
            mExposureParam.insert(std::pair<int, std::string>(6, "1/60"));
            mExposureParam.insert(std::pair<int, std::string>(7, "1/100"));
            mExposureParam.insert(std::pair<int, std::string>(8, "1/120"));
            mExposureParam.insert(std::pair<int, std::string>(9, "1/150"));
            mExposureParam.insert(std::pair<int, std::string>(10, "1/180"));
            mExposureParam.insert(std::pair<int, std::string>(11, "1/200"));
            mExposureParam.insert(std::pair<int, std::string>(12, "1/240"));
            mExposureParam.insert(std::pair<int, std::string>(13, "1/250"));
            mExposureParam.insert(std::pair<int, std::string>(14, "1/300"));
            mExposureParam.insert(std::pair<int, std::string>(15, "1/360"));
            mExposureParam.insert(std::pair<int, std::string>(16, "1/480"));
            mExposureParam.insert(std::pair<int, std::string>(17, "1/500"));
            mExposureParam.insert(std::pair<int, std::string>(18, "1/600"));
            mExposureParam.insert(std::pair<int, std::string>(19, "1/700"));
            mExposureParam.insert(std::pair<int, std::string>(20, "1/1000"));
            mExposureParam.insert(std::pair<int, std::string>(21, "1/1500"));
            mExposureParam.insert(std::pair<int, std::string>(22, "1/2500"));
            mExposureParam.insert(std::pair<int, std::string>(23, "1/5000"));
            mExposureParam.insert(std::pair<int, std::string>(24, "1/10000"));
            mExposureParam.insert(std::pair<int, std::string>(25, "1/12000"));
            mExposureParam.insert(std::pair<int, std::string>(26, "1/20000"));
        }
        if (u8Flicker != 2)
        {
             
            if ((eHdrType == SdkCp::WDR_E) && pCamera[s32Chn].DwdrMode)
            {
                if (u8Flicker)
                {
                    mExposureParam.insert(std::pair<int, std::string>(4, "1/30"));
                    mExposureParam.insert(std::pair<int, std::string>(6, "1/60"));
                    mExposureParam.insert(std::pair<int, std::string>(8, "1/120"));
                }
                else
                {
                    mExposureParam.insert(std::pair<int, std::string>(3, "1/25"));
                    mExposureParam.insert(std::pair<int, std::string>(5, "1/50"));
                    mExposureParam.insert(std::pair<int, std::string>(7, "1/100"));
                }

                mExposureParam.insert(std::pair<int, std::string>(9, "1/150"));
                mExposureParam.insert(std::pair<int, std::string>(10, "1/180"));
                mExposureParam.insert(std::pair<int, std::string>(11, "1/200"));
                mExposureParam.insert(std::pair<int, std::string>(12, "1/240"));
                mExposureParam.insert(std::pair<int, std::string>(13, "1/250"));
                mExposureParam.insert(std::pair<int, std::string>(14, "1/300"));
                mExposureParam.insert(std::pair<int, std::string>(15, "1/360"));
                mExposureParam.insert(std::pair<int, std::string>(16, "1/480"));
                mExposureParam.insert(std::pair<int, std::string>(17, "1/500"));
                mExposureParam.insert(std::pair<int, std::string>(18, "1/600"));
                mExposureParam.insert(std::pair<int, std::string>(19, "1/700"));
                mExposureParam.insert(std::pair<int, std::string>(20, "1/1000"));
                mExposureParam.insert(std::pair<int, std::string>(21, "1/1500"));
                mExposureParam.insert(std::pair<int, std::string>(22, "1/2500"));
                mExposureParam.insert(std::pair<int, std::string>(23, "1/5000"));
                mExposureParam.insert(std::pair<int, std::string>(24, "1/10000"));
                mExposureParam.insert(std::pair<int, std::string>(25, "1/12000"));
                mExposureParam.insert(std::pair<int, std::string>(26, "1/20000"));
                if (pCamera[s32Chn].ShutterMode == 0)
                {
                    mExposureParam.insert(std::pair<int, std::string>(29, "Flickerless"));
                }
            }
            else
            {
                if (cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_TRUE)
                {
                    if ((pCamera[s32Chn].FlickerCtrl == 0) || (pCamera[s32Chn].FlickerCtrl == 3))
                    {
                        mExposureParam.insert(std::pair<int, std::string>(3, "1/25"));
                        mExposureParam.insert(std::pair<int, std::string>(5, "1/50"));
                        mExposureParam.insert(std::pair<int, std::string>(7, "1/100"));
                    }
                    else if (pCamera[s32Chn].FlickerCtrl == 1)
                    {
                        mExposureParam.insert(std::pair<int, std::string>(2, "1/15"));
                        mExposureParam.insert(std::pair<int, std::string>(4, "1/30"));
                        mExposureParam.insert(std::pair<int, std::string>(6, "1/60"));
                        mExposureParam.insert(std::pair<int, std::string>(8, "1/120"));
                    }
                    else if (pCamera[s32Chn].FlickerCtrl == 4)
                    {
                        mExposureParam.insert(std::pair<int, std::string>(4, "1/30"));
                        mExposureParam.insert(std::pair<int, std::string>(6, "1/60"));
                        mExposureParam.insert(std::pair<int, std::string>(8, "1/120"));
                    }
                }
                else
                {
                    mExposureParam.insert(std::pair<int, std::string>(0, "1/5"));
                    mExposureParam.insert(std::pair<int, std::string>(1, "1/8"));
                    mExposureParam.insert(std::pair<int, std::string>(2, "1/15"));

                    if (u8Flicker)
                    {
                        mExposureParam.insert(std::pair<int, std::string>(4, "1/30"));
                        mExposureParam.insert(std::pair<int, std::string>(6, "1/60"));
                        mExposureParam.insert(std::pair<int, std::string>(8, "1/120"));
                    }
                    else
                    {
                        mExposureParam.insert(std::pair<int, std::string>(3, "1/25"));
                        mExposureParam.insert(std::pair<int, std::string>(5, "1/50"));
                        mExposureParam.insert(std::pair<int, std::string>(7, "1/100"));
                    }

                    mExposureParam.insert(std::pair<int, std::string>(9, "1/150"));
                    mExposureParam.insert(std::pair<int, std::string>(10, "1/180"));
                    mExposureParam.insert(std::pair<int, std::string>(11, "1/200"));
                    mExposureParam.insert(std::pair<int, std::string>(12, "1/240"));
                    mExposureParam.insert(std::pair<int, std::string>(13, "1/250"));
                    mExposureParam.insert(std::pair<int, std::string>(14, "1/300"));
                    mExposureParam.insert(std::pair<int, std::string>(15, "1/360"));
                    mExposureParam.insert(std::pair<int, std::string>(16, "1/480"));
                    mExposureParam.insert(std::pair<int, std::string>(17, "1/500"));
                    mExposureParam.insert(std::pair<int, std::string>(18, "1/600"));
                    mExposureParam.insert(std::pair<int, std::string>(19, "1/700"));
                    mExposureParam.insert(std::pair<int, std::string>(20, "1/1000"));
                    mExposureParam.insert(std::pair<int, std::string>(21, "1/1500"));
                    mExposureParam.insert(std::pair<int, std::string>(22, "1/2500"));
                    mExposureParam.insert(std::pair<int, std::string>(23, "1/5000"));
                    mExposureParam.insert(std::pair<int, std::string>(24, "1/10000"));
                    mExposureParam.insert(std::pair<int, std::string>(25, "1/12000"));
                    mExposureParam.insert(std::pair<int, std::string>(26, "1/20000"));
                    if (pCamera[s32Chn].ShutterMode == 0)
                    {
                        mExposureParam.insert(std::pair<int, std::string>(29, "Flickerless"));
                    }
                }
            }
        }

        ndTimeExposure.Clear();
        for (auto iter = mExposureParam.begin(); iter != mExposureParam.end(); iter++)
        {
            ndTimeExposure.AddValue(iter->second, iter->first);
        }
    }

    void action_imageControlConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (((ACTION_SET == type) || (ACTION_DEFAULT == type)) &&
            !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

#ifdef __PLATFORM_NT9853X__
        unsigned char u8MaxChnNum = 1;
#else
        unsigned char u8MaxChnNum = MAX_CHN_NUM;
#endif

        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        bool bFind = false;
        string Transfer;
        int nValue = 0;
        double dValue = 0.0;
        bool blGetAllParam = false;

         
        bool isnvrdev = false, issupportDayNightParamNVR = false;
        auto iter = MainThread::Instance()->m_mapNVRSid.find(sid);
        if (iter != MainThread::Instance()->m_mapNVRSid.end())
        {
            isnvrdev = true;
            NVRSupportAbility_t nvrAbility = iter->second;
            if (nvrAbility.support_camera_day_night_param)
            {
                issupportDayNightParamNVR = true;
            }
        }
        else
        {
            isnvrdev = pSessionManage()->getSessionDevType(sid); 
        }

        ApiNode<bool> ndGetALLParam("get_all_param");
        if (rep.FindMember(ndGetALLParam, nValue)) 
        {
            blGetAllParam = nValue ? true : false;
        }

        SGVector<string> vIRCutName;
        vIRCutName.clear();

        if (cpstFuncSwitch->SupportFullColorMode)
        {
            vIRCutName.push_back("Auto");
            vIRCutName.push_back("Day");
            vIRCutName.push_back("Night");
            vIRCutName.push_back("Image");
            vIRCutName.push_back("");
            vIRCutName.push_back("Schedule");
        }
        else
        {
            vIRCutName.push_back("AutoMode");
            vIRCutName.push_back("ColorMode");
            vIRCutName.push_back("BlackWhiteMode");
            vIRCutName.push_back("ImageMode");
            vIRCutName.push_back("");
            vIRCutName.push_back("TimeSchedule");
        }

        bool isShowAGC = true;
        if (((cpstFuncSwitch->LEDType > 1 && (cpstFuncSwitch->LED1ControlType > 0 || cpstFuncSwitch->LED2ControlType > 0)) ||
             (cpstFuncSwitch->LEDType > 0 && cpstFuncSwitch->LED1ControlType > 0)) ||
            (cpstFuncSwitch->WarmLightEnable > 0 && cpstFuncSwitch->WarmLightControlType > 0))
        {
            isShowAGC = false;
        }

        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
        const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
        GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
        const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
        GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);

        unsigned char u8SupportCorridorChnBit = 0;
        for (int s32Chn = 0; s32Chn < u8MaxChnNum; s32Chn++)
        {
            if (IsSupportCorridorMode(s32Chn))
            {
                if (pstMainStream[s32Chn].Resolution == RES_QVGA || pstSubStream[s32Chn].Resolution == RES_QVGA ||
                    (pstMobileStream[s32Chn].Resolution == RES_QVGA && pstMobileStream[s32Chn].VideoSwtich))
                {
                    CLR_BIT(&u8SupportCorridorChnBit, s32Chn);
                }
                else
                {
                    SET_BIT(&u8SupportCorridorChnBit, s32Chn);
                }
            }
        }

        bool bPwmIRLed = false;
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(ndChannel, 0, u8MaxChnNum);
        initChannelNode(vcNdChannel, 0, u8MaxChnNum);

        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);

 
#if !defined(__PLATFORM_AX620__)
        ApiFixedNode<string, 4> ndImageSetting("image_setting");
        if (cpstFuncSwitch->SupportFullColorMode)
        {
            ndImageSetting.AddValue("FullColorMode", 0);
            ndImageSetting.AddValue("DayNightMode", 1);
            ndImageSetting.AddValue("SmartIllumination", 3);
        }
#else
        ApiFixedNode<string, 1> ndImageSetting("image_setting", list_of("FullColorMode"), false, 0);
#endif

        ApiFixedNode<string, 4> ndWhiteLight("white_light", list_of("Auto")("Manual")("Schedule")("OFF"), false, 0);
        ApiRangeNode<int> ndLightDistance("light_distance", 0, 100);
        ApiObjectNode ndFullColorMode("FullColorMode");
        ApiObjectNode ndDayNightMode("DayNightMode");

        bool isnewsche = pSessionManage()->getSessionScheType(sid);  
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiArrayNode ndScheduleList_ImageSetting("image_setting_schedule_cloud", 0, 8);
        ApiArrayNode ndScheduleList_WhiteLight("whitelight_schedule_cloud", 0, 8);
        ApiArrayNode ndScheduleList_IRCut("ircut_schedule_cloud", 0, 8);

        ApiObjectNode ndScheduleListItems("");
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndScheStartTime("start_time", 0, 24 * 60 - 1);
        ApiRangeNode<int> ndScheEndTime("end_time", 0, 24 * 60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);

        ApiArrayNode ndSchedule_ImageSetting("image_setting_schedule_cloud", 0, 1);
        ApiArrayNode ndSchedule_WhiteLight("whitelight_schedule_cloud", 0, 1);
        ApiArrayNode ndSchedule_IRCut("ircut_schedule_cloud", 0, 1);
        ApiObjectNode ndTimeScheduleItem("");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);
        ApiFixedNode<int, 4> ndImageSensitivity("image_sensitivity", list_of(3)(2)(1)(0), list_of(3)(2)(1)(0));
        ApiRangeNode<int> ndtimeout("default_timeout", 0, 65536);
        ApiNode<bool> ndantioverexp("anti_overexpoure");

         
        ApiFixedNode<string, 5> ndIRCutMode("ir_cut_mode");

        if ((cpstFuncSwitch->LEDType > 1 && (cpstFuncSwitch->LED1ControlType > 0 || cpstFuncSwitch->LED2ControlType > 0)) ||
            (cpstFuncSwitch->LEDType > 0 && cpstFuncSwitch->LED1ControlType > 0)) 
        {
            if (!cpstFuncSwitch->HidenGPIOAuto || cpstFuncSwitch->SupportAdcPhotosensoFlag)
            {
                ndIRCutMode.AddValue(vIRCutName[0], 0);
            }
            ndIRCutMode.AddValue(vIRCutName[1], 1);
            ndIRCutMode.AddValue(vIRCutName[2], 2);
            ndIRCutMode.AddValue(vIRCutName[3], 3);
            ndIRCutMode.AddValue(vIRCutName[5], 5);

            if (!cpstFuncSwitch->IsMcuIRlight)
            {
                bPwmIRLed = true;
            }
        }
        else if (cpstFuncSwitch->WarmLightEnable > 0 && cpstFuncSwitch->WarmLightControlType > 0) 
        {
            unsigned int u32ChnParamBit = 0;
            IpcSysJsonPara::CameraParam_t camera[MAX_CHN_NUM], cameraBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera);
            rs_memcpy_s(cameraBp, sizeof(camera), camera, sizeof(camera));

            
            for (int ch = 0; ch < u8MaxChnNum; ++ch)
            {
                if (camera[ch].IRCutMode != 1 && camera[ch].IRCutMode != 2)
                {
                    camera[ch].IRCutMode = 1;

                    SET_BIT_UNINT(&u32ChnParamBit, ch);
                }
            }
            if (memcmp(camera, cameraBp, sizeof(camera)) != 0)
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera, u32ChnParamBit, true);
            }

            ndIRCutMode.AddValue(vIRCutName[1], 1);
            ndIRCutMode.AddValue(vIRCutName[2], 2);

            if (!cpstFuncSwitch->IsMcuIRlight)
            {
                bPwmIRLed = true;
            }
        }
        else
        {
            if (!cpstFuncSwitch->HidenGPIOAuto || cpstFuncSwitch->SupportAdcPhotosensoFlag)
            {
                ndIRCutMode.AddValue(vIRCutName[0], 0);
            }
            ndIRCutMode.AddValue(vIRCutName[1], 1);
            ndIRCutMode.AddValue(vIRCutName[2], 2);
            ndIRCutMode.AddValue(vIRCutName[3], 3);
            ndIRCutMode.AddValue(vIRCutName[5], 5);

            unsigned int u32ChnParamBit = 0;
            IpcSysJsonPara::CameraParam_t camera[MAX_CHN_NUM], cameraBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera);
            rs_memcpy_s(cameraBp, sizeof(camera), camera, sizeof(camera));

            for (int ch = 0; ch < u8MaxChnNum; ++ch)
            {
                if (camera[ch].LEDEnable == 5) // manual
                {
                    camera[ch].LEDEnable = 2;
                    SET_BIT_UNINT(&u32ChnParamBit, ch);
                }
            }
            if (memcmp(camera, cameraBp, sizeof(camera)) != 0)
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera, u32ChnParamBit, true);
            }
        }

        ApiRangeNode<string> ndStartTime("start_time", 5, 5);
        ApiRangeNode<string> ndEndTime("end_time", 5, 5);
        ApiFixedNode<string, 4> ndIRLED("ir_led");

        if (!cpstFuncSwitch->IsMcuIRlight)
        {
            if (bPwmIRLed)
            {
                ndIRLED.AddValue("Manual", 5);
                ndIRLED.AddValue("SmartIR", 2);

                if (cpstFuncSwitch->SupportFullColorMode)
                {
                    ndIRLED.AddValue("OFF", 4);
                }
            }
            else
            {
                ndIRLED.AddValue("Off", 4);
                ndIRLED.AddValue("On", 0);
                ndIRLED.AddValue("Auto", 2);
            }
        }

         
        ApiRangeNode<int> ndLowBeamLight("low_beam_light", 0, 100); 
        ApiRangeNode<int> ndhighbeamLight("high_beam_light", 0, 100);

         
        ApiRangeNode<int> ndLowBeamWhite("low_beam_whitelight", 0, 100); 
        ApiRangeNode<int> ndhighbeamWhite("high_beam_whitelight", 0, 100);
        ApiRangeNode<int> ndLowBeamIR("low_beam_irled", 0, 100); 
        ApiRangeNode<int> ndhighbeamIR("high_beam_irled", 0, 100);

        ApiNode<bool> ndVerticalMirror("vertical_mirroring");
        ApiNode<bool> ndHorizontalMirror("horizontal_mirroring");
        ApiFixedNode<string, 2> ndAngleRotationMode("angle_rotation", list_of("0")("180"), false, 0); 
        ApiNode<bool> ndCorridorMode("corridor_mode_switch");                                         
        ApiFixedNode<string, 3> ndCameraMode("camera_param_mode", list_of("Daylight")("Night"), false, 0);
        ApiFixedNode<string, 3> ndBackLightLevel("blc_level", list_of("Low")("Middle")("High"), false, 0);
        ApiRangeNode<int> ndNewBackLightLevel("blc_level", 1, 15);
        ApiFixedNode<string, 5> ndBackLightArea("back_light_area", list_of("Top")("Left")("Down")("Right")("Center"), false, 0);
        ApiFixedNode<string, 3> nd3DNoiseReduction("denoising", list_of("Disable")("Auto")("Manual"), false, 0);
        ApiRangeNode<int> nd3DNoiseLevel("denoising_level", 1, 255);
        ApiRangeNode<int> ndWDRLevel("wdr_coefficeient", 1, 255);
        ApiRangeNode<int> ndDWDRLevel("dwdr_coefficeient", 1, 255);
        ApiRangeNode<int> ndHLCLevel("hlc_strength", 1, 255);
        ApiFixedNode<string, 4> ndAGC("gain", list_of("Disable")("Low")("Middle")("High"), false, 0);
        ApiRangeNode<int> ndNewAGC("gain", 1, 128);
        ApiFixedNode<string, 2> ndWhiteBalance("white_balance", list_of("Auto")("Manual"), false, 0);
        ApiRangeNode<int> ndWhiteBalanceRed("red_tuning", 1, 255);
        ApiRangeNode<int> ndWhiteBalanceGreen("green_tuning", 1, 255);
        ApiRangeNode<int> ndWhiteBalanceBlue("blue_tuning", 1, 255);
        ApiFixedNode<string, 4> ndShutter("exposure_mode", list_of("Auto")("Manual"), false, 0);
#ifdef __PLATFORM_NT9852X__
        ApiFixedNode<string, 2> ndDefogMode("defog_mode", list_of("Disable")("Manual"), list_of(0)(2));
#else
        ApiFixedNode<string, 3> ndDefogMode("defog_mode", list_of("Disable")("Auto")("Manual"), false, 0);
#endif
        ApiRangeNode<int> ndDefogLevel("defogging_level", 1, 255);
        ApiNode<bool> ndSupportDefault("support_default");
        ApiFixedNode<string, 30> ndTimeExposure("shutter_limit");
        ApiFixedNode<string, 30> ndTimeExposureNight("shutter_limit_night");

        
        ApiRangeNode<int> ndIrisMax("iris_max", 0, 100);
        ApiRangeNode<int> ndIrisMin("iris_min", 0, 100); 
        
        ApiFixedNode<string, 16> ndIris("iris", list_of("f5.6")("f4.0")("f2.8")("f2.0")("f1.4"), list_of(DOME_IRIS_F_NO_5_6)(DOME_IRIS_F_NO_4_0)(DOME_IRIS_F_NO_2_8)(DOME_IRIS_F_NO_2_0)(DOME_IRIS_F_NO_1_4)); 
        ApiFixedNode<string, 30> ndTimeExposure_Min("shutter_min");
        ApiFixedNode<string, 30> ndTimeExposure_Max("shutter_max");

#if defined(_SUPPORT_THERMAL_)
        ApiRangeNode<int> nd2DNoisePercentLevel("denoising_2dlevel", 0, 100);
        ApiRangeNode<int> nd3DNoisePercentLevel("denoising_3dlevel", 0, 100);
        ApiRangeNode<int> ndDetaileLevel("enhancement_level", 0, 100);
        ApiFixedNode<string, 9> ndEnhanceArea("enhance_regional", list_of("Center-25")("Center-50")("Center-75")("Bottom")("Middle Area")("Top")("Customizations")("Full Screen")("Disable"),
                                              false, 0);
        ApiFixedNode<string, 29> ndPalette("palette", list_of("White Hot")("Black Hot")("Rainbow")("Ice Fire")("Red Hot")("Green Hot")("Fusion 1")("Fusion 2")("Hot Iron 1")("Hot Iron 2")("Puce")("Color 1")("Color 2")("Rain")("Dark Blue"), false, 0);
        ApiFixedNode<string, 2> ndFusion("fusion", list_of("Normal")("Details Overlay"), false, 0);
        ApiRangeNode<int> ndImageFusion("imagefusion_level", 1, 100);
        ApiRangeNode<int> ndEdgeFusion("edgefusion_level", 1, 100);
        ApiRangeNode<int> ndHorizontalTrim("horizontal_trim", -100, 100);
        ApiRangeNode<int> ndVerticaTrim("vertica_trim", -100, 100);
        ApiRangeNode<double> ndFusionDistance("fusion_distance", 1, 200);
        ApiNode<bool> ndSupportBackgroundCorr("support_backgroundcorr");
        ApiNode<bool> ndSupportShutterCorr("support_shuttercorr");
        ApiArrayNode ndZoneInfo("rule_info", 0, 1);
        ApiObjectNode ndZoneInfoItem("");
        ApiObjectNode ndobjrectItem("");
        ApiObjectNode ndRect("rule_rect");
        ApiRangeNode<int> ndZoneNo("rule_no", 1, 1);
        ApiRangeNode<int> ndLeft("left", 0, 704);
        ApiRangeNode<int> ndTop("top", 0, 576);
        ApiRangeNode<int> ndWidth("width", 0, 704);
        ApiRangeNode<int> ndHeight("height", 0, 576);
#endif

        ApiObjectNode ndNightParam("Night");
        ApiObjectNode ndDayParam("Daylight");
        ApiFixedNode<string, 1> ndSupportFlickerlessMode("support_flickerless_mode", list_of("Auto"), false, 0);

        
        ApiNode<bool> ndDigitalImageStabilization("digital_image_stabilization");
        ApiFixedNode<string, 5> ndMaxZoomRatio("max_zoom_ratio");
        if (cpstFuncSwitch->SupportMcuDome)
        {
            int DisplayFactor = 0;
            CIntfDomeManage::Instance()->GetDisplayFactor(DisplayFactor);
            if (DisplayFactor == 25)
            {
                ndMaxZoomRatio.AddValue("25", 0);
                ndMaxZoomRatio.AddValue("50", 1);
                ndMaxZoomRatio.AddValue("100", 2);
                ndMaxZoomRatio.AddValue("200", 3);
                ndMaxZoomRatio.AddValue("400", 4);
            }
            else if (DisplayFactor == 33)
            {
                ndMaxZoomRatio.AddValue("33", 0);
                ndMaxZoomRatio.AddValue("66", 1);
                ndMaxZoomRatio.AddValue("132", 2);
                ndMaxZoomRatio.AddValue("264", 3);
                ndMaxZoomRatio.AddValue("528", 4);
            }
            else if (DisplayFactor == 18)
            {
                ndMaxZoomRatio.AddValue("18", 0);
                ndMaxZoomRatio.AddValue("36", 1);
                ndMaxZoomRatio.AddValue("72", 2);
                ndMaxZoomRatio.AddValue("144", 3);
                ndMaxZoomRatio.AddValue("288", 4);
            }
            else if (DisplayFactor == 37)
            {
                ndMaxZoomRatio.AddValue("37", 0);
                ndMaxZoomRatio.AddValue("74", 1);
                ndMaxZoomRatio.AddValue("148", 2);
                ndMaxZoomRatio.AddValue("296", 3);
                ndMaxZoomRatio.AddValue("592", 4);
            }
            else
            {
                ndMaxZoomRatio.AddValue("25", 0);
                ndMaxZoomRatio.AddValue("50", 1);
                ndMaxZoomRatio.AddValue("100", 2);
                ndMaxZoomRatio.AddValue("200", 3);
                ndMaxZoomRatio.AddValue("400", 4);
            }
        }

        
        ApiNode<bool> ndcgj_enable("fieldangle_enable");
        ApiRangeNode<int> ndcgj_level("fieldangle_level", 0, 5);

        
        bool bLpdEnhanceEnable[MAX_CHN_NUM]{};
        
        bool bfdEnhance[MAX_CHN_NUM]{};
        IpcSysJsonPara::LPDParam_t stLPDParam[MAX_CHN_NUM], stLPDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam);
        rs_memcpy_s(stLPDParamBp, sizeof(stLPDParamBp), stLPDParam, sizeof(stLPDParam));
        #if !defined(__PLATFORM_NT9852X__)
        const IpcSysJsonPara::PDFDCCParam_t *pstFDParam = NULL;
        GetStructPtrM(pstFDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
        #endif

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD))
            {
                bLpdEnhanceEnable[s32Chn] = false;
            }
			else
			{
	            if (stLPDParam[s32Chn].LPDEnhance && stLPDParam[s32Chn].ChnSwitch)
	            {
	                bLpdEnhanceEnable[s32Chn] = true;
	            }
			}
			
			if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLFD))
			{
                bfdEnhance[s32Chn] = false;
			}
			else
			{
				#if !defined(__PLATFORM_NT9852X__)
	            if (pstFDParam[s32Chn].FaceEnhance && pstFDParam[s32Chn].ChnSwitch)
	            {
	                bfdEnhance[s32Chn] = true;
	            }
	            #endif
			}
        }

        if (type == ACTION_RANGE)
        {
            ReadOnlyparam_t stReadOnlyparam;
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
            const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
            GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
            const IpcSysJsonPara::CameraParam_t *pCameraNight = NULL;
            GetStructPtrM(pCameraNight, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);
            rep.AddMember(ndMaxChannel, u8MaxChnNum);

#ifdef _SUPPORT_THERMAL_
            for (int ch = 0; ch < MAX_OPTICAL_CHN_NUM; ch++)
#else
            for (int ch = 0; ch < u8MaxChnNum; ch++)
#endif
            {
                if (cpstFuncSwitch->SupportPIRIS)
                {
                    ndShutter.AddValue("ShutterFirst", 2);
                    ndShutter.AddValue("IrisFirst", 3);
                    ConfigExposureParam(ch, ndTimeExposure, ndTimeExposure_Max, ndTimeExposure_Min, pCamera);
                    if (cpstFuncSwitch->BlackWhiteColorEnable)
                    {
                        ApiFixedNode<string, 30> ndTimeExposureNight_Min("shutter_min");
                        ApiFixedNode<string, 30> ndTimeExposureNight_Max("shutter_max");
                        ConfigExposureParam(ch, ndTimeExposureNight, ndTimeExposureNight_Max, ndTimeExposureNight_Min, pCameraNight);
                    }
                }
                else
                {
                    ConfigExposureParam(ch, ndTimeExposure, pCamera);
                    if (cpstFuncSwitch->BlackWhiteColorEnable)
                    {
                        ConfigExposureParam(ch, ndTimeExposureNight, pCameraNight);
                    }
                }

                SdkCp::HdrType_E eHdrType = SdkCp::NOT_SUPPORT_HDR_E;

                eHdrType = SensorManage::Instance()->GetHdrType(ch);
				bool isWDRorDWDR = (eHdrType == SdkCp::WDR_E) ? true : false;

                ApiFixedNode<string, 4> ndBackLight("back_light");
                ndBackLight.AddValue((eHdrType == SdkCp::WDR_E) ? "WDR" : "DWDR", 0);
                if (cpstFuncSwitch->HLCEnable)
                {
                    ndBackLight.AddValue("HLC", 1);
                }
                ndBackLight.AddValue("BacklightCompensation", 2);
                ndBackLight.AddValue("Close", 3);

#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
                if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
                {
                    rep.AddMember(ndtimeout, 60000); // ms
                }
#endif
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);

                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

                if (cpstFuncSwitch->SupportFullColorMode)
                {
                    rep.AddItemsMemberRange(ndImageSetting, &channelItem);
                    rep.AddItemsMemberRange(ndWhiteLight, &channelItem);

                    if ((cpstFuncSwitch->WarmLightControlType2 >= 1))
                    {
                        if (pCamera[ch].ImageSetting != 3)
                        {
                            rep.AddItemsMemberRange(ndLowBeamLight, &channelItem);
                            rep.AddItemsMemberRange(ndhighbeamLight, &channelItem);
                            rep.AddItemsMemberRange(ndLowBeamWhite, &channelItem);
                            rep.AddItemsMemberRange(ndhighbeamWhite, &channelItem);
                        }
                    }
                    else
                    {
                        if (pCamera[ch].ImageSetting != 3)
                        {
                            rep.AddItemsMemberRange(ndLightDistance, &channelItem);
                        }
                    }

                     
                    const char *KeyStr[] = {"image_setting_schedule_cloud", "whitelight_schedule_cloud", "ircut_schedule_cloud"};

                    for (int i = 0; i < 3; i++)
                    {
                        if (isnewsche)
                        {
                            ApiArrayNode ndScheduleList(std::string(KeyStr[i]), 0, 8);
                            hl::json::Value &jvScheduleList = rep.AddItemsMemberRange(ndScheduleList, &channelItem);
                            hl::json::Value &jvScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &jvScheduleList);
                            rep.AddMemberRange(ndScheduleListItemEnable, &jvScheduleListItems);
                            rep.AddMemberRange(ndScheStartTime, &jvScheduleListItems);
                            rep.AddMemberRange(ndScheEndTime, &jvScheduleListItems);
                            hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &jvScheduleListItems);
                            rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);
                        }
                        else
                        {
                            ApiArrayNode ndScheduleNode(std::string(KeyStr[i]), 0, 1);
                            hl::json::Value &TimeSchedule = rep.AddItemsMemberRange(ndScheduleNode, &channelItem);
                            hl::json::Value &TimeScheduleItem = rep.AddItemsMemberRange(ndTimeScheduleItem, &TimeSchedule);
                            hl::json::Value &week = rep.AddMemberRange(ndWeek, &TimeScheduleItem);
                            hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
                            rep.AddMemberRange(ndDay, &weekItem);
                            hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
                            rep.AddItemsMemberRange(ndTimeItem, &time);
                        }
                    }

                    if (!cpstFuncSwitch->HidenGPIOAuto || cpstFuncSwitch->SupportAdcPhotosensoFlag)
                    {
                        Transfer = "Auto";
                    }
                    else
                    {
                        Transfer = "Image";
                    }
                }
                else
                {
                    if (!cpstFuncSwitch->HidenGPIOAuto || cpstFuncSwitch->SupportAdcPhotosensoFlag)
                    {
                        Transfer = "AutoMode";
                    }
                    else
                    {
                        Transfer = "ImageMode";
                    }
                }

                rep.AddItemsMemberRange(ndIRCutMode, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);
                ndImageSensitivity.SetDefaultValue(1);
                rep.AddItemsMemberRange(ndImageSensitivity, &channelItem, "", "", AutoReply::MODE_RW, true, true, false, "", "", true);
                if (!cpstFuncSwitch->SupportFullColorMode && cpstFuncSwitch->IRlightTime)
                {
                    if (isnewsche)
                    {
                        const char *KeyStr[] = {"nor_ipc_img_schedule"};
                        ApiArrayNode ndScheduleList(std::string(KeyStr[0]), 0, 8);
                        hl::json::Value &jvScheduleList = rep.AddItemsMemberRange(ndScheduleList, &channelItem);
                        hl::json::Value &jvScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &jvScheduleList);
                        rep.AddMemberRange(ndScheduleListItemEnable, &jvScheduleListItems);
                        rep.AddMemberRange(ndScheStartTime, &jvScheduleListItems);
                        rep.AddMemberRange(ndScheEndTime, &jvScheduleListItems);
                        hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &jvScheduleListItems);
                        rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);
                    }
                    else
                    {
                        Transfer = "18:00";
                        rep.AddItemsMemberRange(ndStartTime, &channelItem, "When ir_cut_mode is TimeSchedule has this variable.", "", AutoReply::MODE_RW, true, false, false, "", Transfer);
                        Transfer = "06:00";
                        rep.AddItemsMemberRange(ndEndTime, &channelItem, "When ir_cut_mode is TimeSchedule has this variable.", "", AutoReply::MODE_RW, true, false, false, "", Transfer);
                    }
                }

                if (!cpstFuncSwitch->IsMcuIRlight)
                {
                    Transfer = "Manual";
                    rep.AddItemsMemberRange(ndIRLED, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);

                    if (bPwmIRLed)
                    {
                        if (pIpcJParmManage().getFuncSwitch()->LEDType == 1 || pIpcJParmManage().getFuncSwitch()->LEDType == 2)
                        {
                            ndLowBeamLight.SetDefaultValue(100);
                            rep.AddItemsMemberRange(ndLowBeamLight, &channelItem, "", "", AutoReply::MODE_R, true, true);
                            
                            ndLowBeamIR.SetDefaultValue(100);
                            rep.AddItemsMemberRange(ndLowBeamIR, &channelItem, "", "", AutoReply::MODE_R, true, true);
                        }
                        if (pIpcJParmManage().getFuncSwitch()->LEDType == 2)
                        {
                            ndhighbeamLight.SetDefaultValue(100);
                            rep.AddItemsMemberRange(ndhighbeamLight, &channelItem, "", "", AutoReply::MODE_R, true, true);

                            ndhighbeamIR.SetDefaultValue(100);
                            rep.AddItemsMemberRange(ndhighbeamIR, &channelItem, "", "", AutoReply::MODE_R, true, true);
                        }
                    }
                }
                #if defined(__PLATFORM_AX620__)  
                if (cpstFuncSwitch->SupportPIRIS && !bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                #else
                if (cpstFuncSwitch->SupportPIRIS)
                #endif
                {
                    if (((pCamera[ch].FlickerCtrl == 0) || (pCamera[ch].FlickerCtrl == 1)))
                    {
                        rep.AddItemsMemberRange(ndTimeExposure_Max, &channelItem);
                        rep.AddItemsMemberRange(ndTimeExposure_Min, &channelItem);
                    }

                    ndIrisMax.SetDefaultValue(100);
                    rep.AddItemsMemberRange(ndIrisMax, &channelItem);
                    ndIrisMin.SetDefaultValue(0);
                    rep.AddItemsMemberRange(ndIrisMin, &channelItem);
                    rep.AddItemsMemberRange(ndIris, &channelItem);
                }

                if (cpstFuncSwitch->BlackWhiteColorEnable && (!isnvrdev || (isnvrdev && issupportDayNightParamNVR)) &&
                    ((cpstFuncSwitch->SupportFullColorMode == RS_TRUE && pCamera[ch].ImageSetting != 0) ||
                     (cpstFuncSwitch->SupportFullColorMode == RS_FALSE)))
                {
                    rep.AddItemsMemberRange(ndCameraMode, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", "Daylight");
                }
            #if (defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__) || defined(__PLATFORM_MTK_SSC379G__) || \
                defined(__PLATFORM_MTK_SSC369G__)) && !defined(_SUPPORT_THERMAL_)
                rep.AddItemsMemberRange(ndantioverexp, &channelItem, "", "", AutoReply::MODE_RW);
            #endif
                int s32Rotate = pCamera[ch].Rotate;
                if (CHK_BIT_UNINT(&stReadOnlyparam.u32ParamReadOnlyUseFirst, 1))
                {
                    s32Rotate = (stReadOnlyparam.AngleRotation > 3) ? 0 : stReadOnlyparam.AngleRotation;
                }
                if (s32Rotate == 0 || s32Rotate == 1)
                {
                    Transfer = "0";
                }
                else if (s32Rotate == 2 || s32Rotate == 3)
                {
                    Transfer = "180";
                }

                if (!cpstFuncSwitch->DoorBellFlag)
				{
                    rep.AddItemsMemberRange(ndAngleRotationMode, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);
                    rep.AddItemsMemberRange(ndVerticalMirror, &channelItem, "", "", AutoReply::MODE_RW);
                    rep.AddItemsMemberRange(ndHorizontalMirror, &channelItem, "", "", AutoReply::MODE_RW);
                }

                if (CHK_BIT(&u8SupportCorridorChnBit, ch))
                {
                    Transfer = "Close";
                    rep.AddItemsMemberRange(ndCorridorMode, &channelItem, "", "", AutoReply::MODE_RW);
                }

                if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                {
                    Transfer = "Close";
                    rep.AddItemsMemberRange(ndBackLight, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);

                    if (cpstFuncSwitch->BLCSliderEnable)
                    {
                        ndNewBackLightLevel.SetDefaultValue(2);
                        rep.AddItemsMemberRange(ndNewBackLightLevel, &channelItem, "", "", AutoReply::MODE_R, true, true);
                    }
                    else
                    {
                        rep.AddItemsMemberRange(ndBackLightLevel, &channelItem);
                    }

                    
                    Transfer = "Center";
                    rep.AddItemsMemberRange(ndBackLightArea, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);
                    
                }

                Transfer = "Auto";
                rep.AddItemsMemberRange(nd3DNoiseReduction, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);
                nd3DNoiseLevel.SetDefaultValue(128);
                rep.AddItemsMemberRange(nd3DNoiseLevel, &channelItem, "", "", AutoReply::MODE_R, true, true);
                
				if (isWDRorDWDR)
				{
					ndWDRLevel.SetDefaultValue(0x80);
					rep.AddItemsMemberRange(ndWDRLevel, &channelItem, "", "", AutoReply::MODE_R, true, true);
				}
				else
				{
					ndDWDRLevel.SetDefaultValue(0x80);
					rep.AddItemsMemberRange(ndDWDRLevel, &channelItem, "", "", AutoReply::MODE_R, true, true);
				}
				if (cpstFuncSwitch->HLCEnable)
				{
					ndHLCLevel.SetDefaultValue(128);
					rep.AddItemsMemberRange(ndHLCLevel, &channelItem, "", "", AutoReply::MODE_R, true, true);
				}

                if (isShowAGC)
                {
                    if (cpstFuncSwitch->AGCSliderEnable)
                    {
                        ndNewAGC.SetDefaultValue(64);
                        rep.AddItemsMemberRange(ndNewAGC, &channelItem, "", "", AutoReply::MODE_R, true, true);
                    }
                    else
                    {
                        Transfer = "Middle";
                        ndAGC.SetDefaultValue(Transfer);
                        rep.AddItemsMemberRange(ndAGC, &channelItem, "", "", AutoReply::MODE_R, true, true);
                    }
                }

                Transfer = "Auto";
                ndWhiteBalance.SetDefaultValue(Transfer);
                rep.AddItemsMemberRange(ndWhiteBalance, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);
                ndWhiteBalanceRed.SetDefaultValue(44);
                rep.AddItemsMemberRange(ndWhiteBalanceRed, &channelItem, "", "", AutoReply::MODE_R, true, true);
                ndWhiteBalanceGreen.SetDefaultValue(27);
                rep.AddItemsMemberRange(ndWhiteBalanceGreen, &channelItem, "", "", AutoReply::MODE_R, true, true);
                ndWhiteBalanceBlue.SetDefaultValue(54);
                rep.AddItemsMemberRange(ndWhiteBalanceBlue, &channelItem, "", "", AutoReply::MODE_R, true, true);

                if (!bLpdEnhanceEnable[ch])
                {
                    Transfer = "Auto";
                    rep.AddItemsMemberRange(ndShutter, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);

                    Transfer = "1/8";
                    rep.AddItemsMemberRange(ndTimeExposure, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);
                
					rep.AddItemsMemberRange(ndDefogMode, &channelItem);
					ndDefogLevel.SetDefaultValue(0x80);
					rep.AddItemsMemberRange(ndDefogLevel, &channelItem, "", "", AutoReply::MODE_R, true, true);
                }

                if (cpstFuncSwitch->BlackWhiteColorEnable && (!isnvrdev || (isnvrdev && issupportDayNightParamNVR)))
                {
                    rep.AddItemsMemberRange(ndTimeExposureNight, &channelItem);
                }

                rep.AddItemsMemberRange(ndSupportDefault, &channelItem);
                if (!cpstFuncSwitch->SupportPIRIS)
                {
                    
                    rep.AddItemsMemberRange(ndSupportFlickerlessMode, &channelItem);
                }

                if (cpstFuncSwitch->SupportDigitalAntiShake && cpstFuncSwitch->IsRsDomeProduct &&
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] != SENSOR_SC8238_4K &&
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] != SENSOR_OS08C10)
                {
                    rep.AddItemsMemberRange(ndDigitalImageStabilization, &channelItem);
                }
                if (cpstFuncSwitch->SupportMcuDome)
                {
                    rep.AddItemsMemberRange(ndMaxZoomRatio, &channelItem);
                }
                if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
                {
                    rep.AddItemsMemberRange(ndcgj_enable, &channelItem);
                    rep.AddItemsMemberRange(ndcgj_level, &channelItem);
                }

#if 0 
      
#if (defined(_SDK_SC339G_128M_) || defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC369G_128M_) || defined(__PLATFORM_NT9852X__)) && \
    !defined(NOT_SUPPORT_LPD_ENHANCE)
                if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_LPD))
                {
                    ApiArrayNode ndMulArray("mutex_arry", 0, 128);
                    ApiObjectNode ndMulArrayItem("");
                    ApiArrayNode ndMultype("mutex_type", 0, 3);
                    hl::json::Value objMulArray(hl::json::kArrayType);
                    hl::json::Value objmutex(hl::json::kObjectType);

                    std::vector<std::string> MultypeString;
                    MultypeString.push_back("exposure_mode");
                    MultypeString.push_back("shutter_limit");
                    MultypeString.push_back("back_light");
                    rapidjson::Value arrTypeEnum(rapidjson::kArrayType);
                    for (int i = 0; i < MultypeString.size(); i++)
                    {
                        hl::json::Value tmpstring;
                        tmpstring.SetString(MultypeString[i], rep.GetDoc().GetAllocator());
                        arrTypeEnum.PushBack(tmpstring, rep.GetDoc().GetAllocator());
                    }
                    rep.AddMember(ndMultype, arrTypeEnum, &objmutex);

                    rapidjson::Value arrMulrelation(rapidjson::kArrayType);
                    ApiArrayNode ndMulrelation("mutex_relation", 0, 1);
                    std::vector<std::string> MulrelationString;
                    MulrelationString.push_back("lpd_enhance");

                    const IpcSysJsonPara::LPDParam_t *pstLPDParam = NULL;
                    GetStructPtrM(pstLPDParam, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);
                    if (pstLPDParam[ch].ChnSwitch && pstLPDParam[ch].LPDEnhance)
                    {
                        for (int i = 0; i < MulrelationString.size(); i++)
                        {
                            hl::json::Value tmpstring;
                            tmpstring.SetString(MulrelationString[i], rep.GetDoc().GetAllocator());
                            arrMulrelation.PushBack(tmpstring, rep.GetDoc().GetAllocator());
                        }
                    }
                    rep.AddMember(ndMulrelation, arrMulrelation, &objmutex);
                    rep.AddMember(ndMulArrayItem, objmutex, &objMulArray);
                    rep.AddMember(ndMulArray, objMulArray, &channelItem);
                }
#endif
#endif

#if 0 
#if !defined(__PLATFORM_NT9852X__) 
                if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_DLFD))
                {
                    ApiArrayNode ndMulArray("mutex_arry", 0, 128);
                    ApiObjectNode ndMulArrayItem("");
                    ApiArrayNode ndMultype("mutex_type", 0, 1);
                    hl::json::Value objMulArray(hl::json::kArrayType);
                    hl::json::Value objmutex(hl::json::kObjectType);

                    std::vector<std::string> MultypeString;
                    MultypeString.push_back("back_light");
                    rapidjson::Value arrTypeEnum(rapidjson::kArrayType);
                    for (int i = 0; i < MultypeString.size(); i++)
                    {
                        hl::json::Value tmpstring;
                        tmpstring.SetString(MultypeString[i], rep.GetDoc().GetAllocator());
                        arrTypeEnum.PushBack(tmpstring, rep.GetDoc().GetAllocator());
                    }
                    rep.AddMember(ndMultype, arrTypeEnum, &objmutex);

                    rapidjson::Value arrMulrelation(rapidjson::kArrayType);
                    ApiArrayNode ndMulrelation("mutex_relation", 0, 1);
                    std::vector<std::string> MulrelationString;
                    MulrelationString.push_back("fd_enhance");

                    const IpcSysJsonPara::PDFDCCParam_t *pstFDParam = NULL;
                    GetStructPtrM(pstFDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
                    if (pstFDParam[ch].FaceEnhance && pstFDParam[ch].ChnSwitch)
                    {
                        for (int i = 0; i < MulrelationString.size(); i++)
                        {
                            hl::json::Value tmpstring;
                            tmpstring.SetString(MulrelationString[i], rep.GetDoc().GetAllocator());
                            arrMulrelation.PushBack(tmpstring, rep.GetDoc().GetAllocator());
                        }
                    }
                    rep.AddMember(ndMulrelation, arrMulrelation, &objmutex);
                    rep.AddMember(ndMulArrayItem, objmutex, &objMulArray);
                    rep.AddMember(ndMulArray, objMulArray, &channelItem);
                }
#endif
#endif
            }

#ifdef _SUPPORT_THERMAL_
            for (int ch = MAX_OPTICAL_CHN_NUM; ch < u8MaxChnNum; ch++)
            {
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);

                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

                int s32Rotate = pCamera[ch].Rotate;
                if (CHK_BIT_UNINT(&stReadOnlyparam.u32ParamReadOnlyUseFirst, 1))
                {
                    s32Rotate = (stReadOnlyparam.AngleRotation > 3) ? 0 : stReadOnlyparam.AngleRotation;
                }
                if (s32Rotate == 0 || s32Rotate == 1)
                {
                    Transfer = "0";
                }
                else if (s32Rotate == 2 || s32Rotate == 3)
                {
                    Transfer = "180";
                }
                rep.AddItemsMemberRange(ndAngleRotationMode, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);
                rep.AddItemsMemberRange(ndVerticalMirror, &channelItem, "", "", AutoReply::MODE_RW);
                rep.AddItemsMemberRange(ndHorizontalMirror, &channelItem, "", "", AutoReply::MODE_RW);

                if (CHK_BIT(&u8SupportCorridorChnBit, ch))
                {
                    rep.AddItemsMemberRange(ndCorridorMode, &channelItem, "", "", AutoReply::MODE_RW);
                }

                nd2DNoisePercentLevel.SetDefaultValue(50);
                rep.AddItemsMemberRange(nd2DNoisePercentLevel, &channelItem, "", "", AutoReply::MODE_R, true, true);
                nd3DNoisePercentLevel.SetDefaultValue(50);
                rep.AddItemsMemberRange(nd3DNoisePercentLevel, &channelItem, "", "", AutoReply::MODE_R, true, true);
                ndDetaileLevel.SetDefaultValue(50);
                rep.AddItemsMemberRange(ndDetaileLevel, &channelItem, "", "", AutoReply::MODE_R, true, true);
                ndImageFusion.SetDefaultValue(50);
                rep.AddItemsMemberRange(ndImageFusion, &channelItem, "", "", AutoReply::MODE_R, true, true);
                ndEdgeFusion.SetDefaultValue(50);
                rep.AddItemsMemberRange(ndEdgeFusion, &channelItem, "", "", AutoReply::MODE_R, true, true);
                Transfer = "Normal";
                ndFusion.SetDefaultValue(Transfer);
                rep.AddItemsMemberRange(ndFusion, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);
                ndHorizontalTrim.SetDefaultValue(0);
                rep.AddItemsMemberRange(ndHorizontalTrim, &channelItem, "", "", AutoReply::MODE_R, true, true);
                ndVerticaTrim.SetDefaultValue(0);
                rep.AddItemsMemberRange(ndVerticaTrim, &channelItem, "", "", AutoReply::MODE_R, true, true);
                ndFusionDistance.SetDefaultValue(1);
                rep.AddItemsMemberRange(ndFusionDistance, &channelItem, "", "", AutoReply::MODE_R, true, true);

                Transfer = "White Hot";
                ndPalette.SetDefaultValue(Transfer);
                rep.AddItemsMemberRange(ndPalette, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);

                rep.AddItemsMemberRange(ndSupportBackgroundCorr, &channelItem);
                rep.AddItemsMemberRange(ndSupportShutterCorr, &channelItem);

                Transfer = "Full Screen";
                ndEnhanceArea.SetDefaultValue(Transfer);
                rep.AddItemsMemberRange(ndEnhanceArea, &channelItem, "", "", AutoReply::MODE_RW, true, false, false, "", Transfer);

                rep.AddItemsMemberRange(ndSupportDefault, &channelItem);

                hl::json::Value &zoneInfo = rep.AddItemsMemberRange(ndZoneInfo, &channelItem);
                hl::json::Value &zoneItem = rep.AddItemsMemberRange(ndZoneInfoItem, &zoneInfo);
                rep.AddMember(ndZoneNo, 1, &zoneItem);
                hl::json::Value &rectInfo = rep.AddMemberRange(ndRect, &zoneItem);
                rep.AddItemsMemberRange(ndLeft, &rectInfo);
                rep.AddItemsMemberRange(ndTop, &rectInfo);
                rep.AddItemsMemberRange(ndWidth, &rectInfo);
                rep.AddItemsMemberRange(ndHeight, &rectInfo);
            }
#endif
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
            GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
            const IpcSysJsonPara::CameraParam_t *pCameraNight = NULL;
            GetStructPtrM(pCameraNight, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);

#if defined(_SUPPORT_THERMAL_)
            for (int ch = 0; ch < MAX_OPTICAL_CHN_NUM; ch++)
#else
            for (int ch = 0; ch < u8MaxChnNum; ch++)
#endif
            {
                if (cpstFuncSwitch->SupportPIRIS)
                {
                    ndShutter.AddValue("ShutterFirst", 2);
                    ndShutter.AddValue("IrisFirst", 3);
                    ConfigExposureParam(ch, ndTimeExposure, ndTimeExposure_Max, ndTimeExposure_Min, pCamera);
                    if (cpstFuncSwitch->BlackWhiteColorEnable)
                    {
                        ApiFixedNode<string, 30> ndTimeExposureNight_Min("shutter_min");
                        ApiFixedNode<string, 30> ndTimeExposureNight_Max("shutter_max");
                        ConfigExposureParam(ch, ndTimeExposureNight, ndTimeExposureNight_Max, ndTimeExposureNight_Min, pCameraNight);
                    }
                }
                else
                {
                    ConfigExposureParam(ch, ndTimeExposure, pCamera);
                    if (cpstFuncSwitch->BlackWhiteColorEnable)
                    {
                        ConfigExposureParam(ch, ndTimeExposureNight, pCameraNight);
                    }
                }

                SdkCp::HdrType_E eHdrType = SdkCp::NOT_SUPPORT_HDR_E;

                eHdrType = SensorManage::Instance()->GetHdrType(ch);

                ApiFixedNode<string, 4> ndBackLight("back_light");
                ndBackLight.AddValue((eHdrType == SdkCp::WDR_E) ? "WDR" : "DWDR", 0);
                if (cpstFuncSwitch->HLCEnable)
                {
                    ndBackLight.AddValue("HLC", 1);
                }
                ndBackLight.AddValue("BacklightCompensation", 2);
                ndBackLight.AddValue("Close", 3);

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
                hl::json::Value objDaylightParam(hl::json::kObjectType);
                hl::json::Value objNightParam(hl::json::kObjectType);

                rep.AddMember(ndStatus, 1, &objChannel);

                hl::json::Value objDayNightParam(hl::json::kObjectType);
                hl::json::Value objFullColorParam(hl::json::kObjectType);

                if (cpstFuncSwitch->SupportFullColorMode)
                {
                    rep.AddMember(ndImageSetting, pCamera[ch].ImageSetting, &objChannel);
                    if (!blGetAllParam)
                    {
                        if (pCamera[ch].ImageSetting == 0) 
                        {
                            rep.AddMember(ndWhiteLight, pCamera[ch].WhiteLight, &objFullColorParam);

                            if (pCamera[ch].WhiteLight == 0)
                            {
                                rep.AddMember(ndImageSensitivity, pCamera[ch].WarmLightLevel, &objFullColorParam);
                            }
                            else if (pCamera[ch].WhiteLight == 1) 
                            {
                                const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
                                GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);

                                if (cpstFuncSwitch->WarmLightControlType2 >= 1) 
                                {
                                    rep.AddMember(ndLowBeamLight, pstPreviewCtrl[ch].SupplementLightValue, &objFullColorParam);
                                    rep.AddMember(ndhighbeamLight, pstPreviewCtrl[ch].SupplementLightValue2, &objFullColorParam);

                                    rep.AddMember(ndLowBeamWhite, pstPreviewCtrl[ch].SupplementLightValue, &objFullColorParam);
                                    rep.AddMember(ndhighbeamWhite, pstPreviewCtrl[ch].SupplementLightValue2, &objFullColorParam);
                                }
                                else
                                {
                                    rep.AddMember(ndLightDistance, pstPreviewCtrl[ch].SupplementLightValue, &objFullColorParam);
                                }

                                rep.AddMember(ndImageSensitivity, pCamera[ch].WarmLightLevel, &objFullColorParam);
                            }
                            else if (pCamera[ch].WhiteLight == 2) 
                            {
                                if (isnewsche)
                                {
                                    unsigned int jschtype;
                                    std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                                    u8Schedule.clear();
                                    pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8Schedule, ch);
                                    hl::json::Value jvScheduleListArr(hl::json::kArrayType);

                                    for (std::vector<IpcSysJsonPara::schedule_group_data>::iterator it = u8Schedule.begin(); it != u8Schedule.end(); ++it)
                                    {
                                        hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
                                        rep.AddMember(ndScheduleListItemEnable, it->_enable, &jvScheduleListItemObj);

                                        hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                                        for (int d = 0; d < 7; d++)
                                        {
                                            if (CHK_BIT_UNINT(&it->_weekday, d))
                                            {
                                                rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                                            }
                                        }
                                        rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                                        rep.AddMember(ndScheStartTime, it->_start_time, &jvScheduleListItemObj);
                                        rep.AddMember(ndScheEndTime, it->_end_time, &jvScheduleListItemObj);
                                        rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                                    }
                                    rep.AddMember(ndScheduleList_WhiteLight, jvScheduleListArr, &objFullColorParam);
                                }
                                else
                                {
                                    RS_U8 u8Schedule[8][48] = {0};
                                    pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8Schedule, ch);

                                    hl::json::Value arrMode(hl::json::kArrayType);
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

                                    hl::json::Value objTimeSchedule(hl::json::kObjectType);
                                    rep.AddMember(ndWeek, arrDay, &objTimeSchedule);
                                    rep.AddMember(ndTimeScheduleItem, objTimeSchedule, &arrMode);
                                    rep.AddMember(ndSchedule_WhiteLight, arrMode, &objFullColorParam);
                                }
                            }

                            rep.AddMember(ndFullColorMode, objFullColorParam, &objChannel);
                        }
                        else if (pCamera[ch].ImageSetting == 1) 
                        {
                            rep.AddMember(ndIRCutMode, pCamera[ch].IRCutMode, &objDayNightParam);
                            if (pCamera[ch].IRCutMode == 3)
                            {
                                rep.AddMember(ndImageSensitivity, pCamera[ch].ImageSensitivity, &objDayNightParam);
                            }

                            if (pCamera[ch].IRCutMode != 1)
                            {
                                if (pCamera[ch].IRCutMode == 5) 
                                {
                                    if (isnewsche)
                                    {
                                        unsigned int jschtype;
                                        std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                                        u8Schedule.clear();
                                        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IRCUT_MODE, u8Schedule, ch);
                                        hl::json::Value jvScheduleListArr(hl::json::kArrayType);

                                        for (std::vector<IpcSysJsonPara::schedule_group_data>::iterator it = u8Schedule.begin(); it != u8Schedule.end(); ++it)
                                        {
                                            hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
                                            rep.AddMember(ndScheduleListItemEnable, it->_enable, &jvScheduleListItemObj);

                                            hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                                            for (int d = 0; d < 7; d++)
                                            {
                                                if (CHK_BIT_UNINT(&it->_weekday, d))
                                                {
                                                    rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                                                }
                                            }
                                            rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                                            rep.AddMember(ndScheStartTime, it->_start_time, &jvScheduleListItemObj);
                                            rep.AddMember(ndScheEndTime, it->_end_time, &jvScheduleListItemObj);
                                            rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                                        }
                                        rep.AddMember(ndScheduleList_IRCut, jvScheduleListArr, &objDayNightParam);
                                    }
                                    else
                                    {

                                        RS_U8 u8Schedule[8][48] = {0};
                                        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IRCUT_MODE, u8Schedule, ch);

                                        hl::json::Value arrMode(hl::json::kArrayType);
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

                                        hl::json::Value objTimeSchedule(hl::json::kObjectType);
                                        rep.AddMember(ndWeek, arrDay, &objTimeSchedule);
                                        rep.AddMember(ndTimeScheduleItem, objTimeSchedule, &arrMode);
                                        rep.AddMember(ndSchedule_IRCut, arrMode, &objDayNightParam);
                                    }
                                }

                                if (!cpstFuncSwitch->IsMcuIRlight)
                                {
                                    if ((pCamera[ch].LEDEnable == 0) || (pCamera[ch].LEDEnable == 1) || (pCamera[ch].LEDEnable == 3) || (pCamera[ch].LEDEnable == 5))
                                    {
                                        rep.AddMember(ndIRLED, 5, &objDayNightParam); 
                                    }
                                    else
                                    {
                                        rep.AddMember(ndIRLED, pCamera[ch].LEDEnable, &objDayNightParam);
                                    }

                                    if ((pCamera[ch].LEDEnable != 2) && (pCamera[ch].LEDEnable != 4))
                                    {
                                        if (pIpcJParmManage().getFuncSwitch()->LEDType == 2)
                                        {
                                            rep.AddMember(ndLowBeamLight, pCamera[ch].IRLEDStrength, &objDayNightParam);
                                            rep.AddMember(ndhighbeamLight, pCamera[ch].IRLEDStrengthEx, &objDayNightParam);  
                                        }
                                        else if ((pIpcJParmManage().getFuncSwitch()->LEDType == 1) ||
                                                 (cpstFuncSwitch->WarmLightEnable > 0 && cpstFuncSwitch->WarmLightControlType > 0))
                                        {
                                            rep.AddMember(ndLowBeamLight, pCamera[ch].IRLEDStrength, &objDayNightParam);
                                        }

                                        if (pIpcJParmManage().getFuncSwitch()->LEDType == 2)
                                        {
                                            rep.AddMember(ndLowBeamIR, pCamera[ch].IRLEDStrength, &objDayNightParam);
                                            rep.AddMember(ndhighbeamIR, pCamera[ch].IRLEDStrengthEx, &objDayNightParam);
                                        }
                                        else if (pIpcJParmManage().getFuncSwitch()->LEDType == 1)
                                        {
                                            rep.AddMember(ndLowBeamIR, pCamera[ch].IRLEDStrength, &objDayNightParam);
                                        }
                                    }
                                }
                            }

                            rep.AddMember(ndDayNightMode, objDayNightParam, &objChannel);
                        }
                        else if (pCamera[ch].ImageSetting == 3)
                        {
                            const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
                            GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);
                            rep.AddMember(ndFullColorMode, objFullColorParam, &objChannel);
                        }
                    }
                    else
                    {
                        if (isnewsche)
                        {
                            unsigned int jschtype;
                            std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                            u8Schedule.clear();
                            pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IMAGE_SET, u8Schedule, ch);
                            hl::json::Value jvScheduleListArr(hl::json::kArrayType);
                            {
                                for (std::vector<IpcSysJsonPara::schedule_group_data>::iterator it = u8Schedule.begin(); it != u8Schedule.end(); ++it)
                                {
                                    hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
                                    rep.AddMember(ndScheduleListItemEnable, it->_enable, &jvScheduleListItemObj);

                                    hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                                    for (int d = 0; d < 7; d++)
                                    {
                                        if (CHK_BIT_UNINT(&it->_weekday, d))
                                        {
                                            rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                                        }
                                    }
                                    rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                                    rep.AddMember(ndScheStartTime, it->_start_time, &jvScheduleListItemObj);
                                    rep.AddMember(ndScheEndTime, it->_end_time, &jvScheduleListItemObj);
                                    rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                                }
                                rep.AddMember(ndScheduleList_ImageSetting, jvScheduleListArr, &objChannel);
                            }
                        }
                        else
                        {
                            hl::json::Value arrModeTS(hl::json::kArrayType);
                            hl::json::Value arrDayTS(hl::json::kArrayType);

                            RS_U8 u8ImageSettingScheduleValue[8][48] = {0};
                            pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IMAGE_SET, u8ImageSettingScheduleValue, ch);

                            for (int i = 0; i != 7; i++)
                            {
                                hl::json::Value objDay(hl::json::kObjectType);
                                rep.AddMember(ndDay, i, &objDay);

                                hl::json::Value arrTimeData(hl::json::kArrayType);
                                for (int j = 0; j < 48; j++)
                                {
                                    rep.AddMember(ndTimeItem, u8ImageSettingScheduleValue[i][j], &arrTimeData);
                                }

                                rep.AddMember(ndTime, arrTimeData, &objDay);
                                rep.AddMember(ndWeekItem, objDay, &arrDayTS);
                            }

                            hl::json::Value objTimeScheduleTS(hl::json::kObjectType);
                            rep.AddMember(ndWeek, arrDayTS, &objTimeScheduleTS);
                            rep.AddMember(ndTimeScheduleItem, objTimeScheduleTS, &arrModeTS);
                            rep.AddMember(ndSchedule_ImageSetting, arrModeTS, &objChannel);
                        }
                        hl::json::Value objFullColorParam(hl::json::kObjectType);
                        hl::json::Value arrModeFC(hl::json::kArrayType);
                        hl::json::Value arrDayFC(hl::json::kArrayType);

                        const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
                        GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);

                        if ((cpstFuncSwitch->WarmLightControlType2 >= 1))
                        {
                            if (pCamera[ch].ImageSetting != 3)
                            {
                                rep.AddMember(ndLowBeamLight, pstPreviewCtrl[ch].SupplementLightValue, &objFullColorParam);
                                rep.AddMember(ndhighbeamLight, pstPreviewCtrl[ch].SupplementLightValue2, &objFullColorParam);

                                rep.AddMember(ndLowBeamWhite, pstPreviewCtrl[ch].SupplementLightValue, &objFullColorParam);
                                rep.AddMember(ndhighbeamWhite, pstPreviewCtrl[ch].SupplementLightValue2, &objFullColorParam);
                            }
                        }
                        else
                        {
                            if (pCamera[ch].ImageSetting != 3)
                            {
                                rep.AddMember(ndLightDistance, pstPreviewCtrl[ch].SupplementLightValue, &objFullColorParam);
                            }
                        }

                        rep.AddMember(ndWhiteLight, pCamera[ch].WhiteLight, &objFullColorParam);
                        rep.AddMember(ndImageSensitivity, pCamera[ch].WarmLightLevel, &objFullColorParam);

                        if (isnewsche)
                        {
                            unsigned int jschtype;
                            std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                            u8Schedule.clear();
                            pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8Schedule, ch);
                            hl::json::Value jvScheduleListArr(hl::json::kArrayType);

                            for (std::vector<IpcSysJsonPara::schedule_group_data>::iterator it = u8Schedule.begin(); it != u8Schedule.end(); ++it)
                            {
                                hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
                                rep.AddMember(ndScheduleListItemEnable, it->_enable, &jvScheduleListItemObj);

                                hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                                for (int d = 0; d < 7; d++)
                                {
                                    if (CHK_BIT_UNINT(&it->_weekday, d))
                                    {
                                        rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                                    }
                                }
                                rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                                rep.AddMember(ndScheStartTime, it->_start_time, &jvScheduleListItemObj);
                                rep.AddMember(ndScheEndTime, it->_end_time, &jvScheduleListItemObj);
                                rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                            }
                            rep.AddMember(ndScheduleList_WhiteLight, jvScheduleListArr, &objFullColorParam);
                        }
                        else
                        {
                            RS_U8 u8FLTNormalScheduleValue[8][48] = {0};
                            pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8FLTNormalScheduleValue, ch);

                            for (int i = 0; i != 7; i++)
                            {
                                hl::json::Value objDay(hl::json::kObjectType);
                                rep.AddMember(ndDay, i, &objDay);

                                hl::json::Value arrTimeData(hl::json::kArrayType);
                                for (int j = 0; j < 48; j++)
                                {
                                    rep.AddMember(ndTimeItem, u8FLTNormalScheduleValue[i][j], &arrTimeData);
                                }

                                rep.AddMember(ndTime, arrTimeData, &objDay);
                                rep.AddMember(ndWeekItem, objDay, &arrDayFC);
                            }

                            hl::json::Value objTimeScheduleFC(hl::json::kObjectType);
                            rep.AddMember(ndWeek, arrDayFC, &objTimeScheduleFC);
                            rep.AddMember(ndTimeScheduleItem, objTimeScheduleFC, &arrModeFC);
                            rep.AddMember(ndSchedule_WhiteLight, arrModeFC, &objFullColorParam);
                        }
                        rep.AddMember(ndFullColorMode, objFullColorParam, &objChannel);

                        hl::json::Value objDayNightParam(hl::json::kObjectType);
                        hl::json::Value arrModeDL(hl::json::kArrayType);
                        hl::json::Value arrDayDL(hl::json::kArrayType);

                        rep.AddMember(ndIRCutMode, pCamera[ch].IRCutMode, &objDayNightParam);
                        rep.AddMember(ndImageSensitivity, pCamera[ch].ImageSensitivity, &objDayNightParam);
                        if (isnewsche)
                        {
                            unsigned int jschtype;
                            std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                            u8Schedule.clear();
                            pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8Schedule, ch);
                            hl::json::Value jvScheduleListArr(hl::json::kArrayType);

                            for (std::vector<IpcSysJsonPara::schedule_group_data>::iterator it = u8Schedule.begin(); it != u8Schedule.end(); ++it)
                            {
                                hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
                                rep.AddMember(ndScheduleListItemEnable, it->_enable, &jvScheduleListItemObj);

                                hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                                for (int d = 0; d < 7; d++)
                                {
                                    if (CHK_BIT_UNINT(&it->_weekday, d))
                                    {
                                        rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                                    }
                                }
                                rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                                rep.AddMember(ndScheStartTime, it->_start_time, &jvScheduleListItemObj);
                                rep.AddMember(ndScheEndTime, it->_end_time, &jvScheduleListItemObj);
                                rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                            }
                            rep.AddMember(ndScheduleList_IRCut, jvScheduleListArr, &objDayNightParam);
                        }
                        else
                        {
                            RS_U8 u8IRCutScheduleValue[8][48] = {0};
                            pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IRCUT_MODE, u8IRCutScheduleValue, ch);

                            for (int i = 0; i != 7; i++)
                            {
                                hl::json::Value objDay(hl::json::kObjectType);
                                rep.AddMember(ndDay, i, &objDay);

                                hl::json::Value arrTimeData(hl::json::kArrayType);
                                for (int j = 0; j < 48; j++)
                                {
                                    rep.AddMember(ndTimeItem, u8IRCutScheduleValue[i][j], &arrTimeData);
                                }
                                rep.AddMember(ndTime, arrTimeData, &objDay);
                                rep.AddMember(ndWeekItem, objDay, &arrDayDL);
                            }

                            hl::json::Value objTimeScheduleDL(hl::json::kObjectType);
                            rep.AddMember(ndWeek, arrDayDL, &objTimeScheduleDL);
                            rep.AddMember(ndTimeScheduleItem, objTimeScheduleDL, &arrModeDL);
                            rep.AddMember(ndSchedule_IRCut, arrModeDL, &objDayNightParam);
                        }
                        if (!cpstFuncSwitch->IsMcuIRlight)
                        {
                            if ((pCamera[ch].LEDEnable == 0) || (pCamera[ch].LEDEnable == 1) || (pCamera[ch].LEDEnable == 3) || (pCamera[ch].LEDEnable == 5))
                            {
                                rep.AddMember(ndIRLED, 5, &objDayNightParam); 
                            }
                            else
                            {
                                rep.AddMember(ndIRLED, pCamera[ch].LEDEnable, &objDayNightParam);
                            }

                            if (pIpcJParmManage().getFuncSwitch()->LEDType == 2)
                            {
                                rep.AddMember(ndLowBeamLight, pCamera[ch].IRLEDStrength, &objDayNightParam);
                                rep.AddMember(ndhighbeamLight, pCamera[ch].IRLEDStrengthEx, &objDayNightParam);
                            }
                            else if ((pIpcJParmManage().getFuncSwitch()->LEDType == 1) ||
                                     (cpstFuncSwitch->WarmLightEnable > 0 && cpstFuncSwitch->WarmLightControlType > 0))
                            {
                                rep.AddMember(ndLowBeamLight, pCamera[ch].IRLEDStrength, &objDayNightParam);
                                
                            }

                            if (pIpcJParmManage().getFuncSwitch()->LEDType == 2)
                            {
                                rep.AddMember(ndLowBeamIR, pCamera[ch].IRLEDStrength, &objDayNightParam);
                                rep.AddMember(ndhighbeamIR, pCamera[ch].IRLEDStrengthEx, &objDayNightParam);
                            }
                            else if (pIpcJParmManage().getFuncSwitch()->LEDType == 1) 
                            {
                                rep.AddMember(ndLowBeamIR, pCamera[ch].IRLEDStrength, &objDayNightParam);
                            }
                        }

                        rep.AddMember(ndDayNightMode, objDayNightParam, &objChannel);
                    }
                }
                else
                {
                    rep.AddMember(ndIRCutMode, pCamera[ch].IRCutMode, &objChannel);

                    if (isnewsche)
                    {
                        unsigned int jschtype;
                        std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                        u8Schedule.clear();
                        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IMG_SCH, u8Schedule, ch);
                        hl::json::Value jvScheduleListArr(hl::json::kArrayType);

                        for (std::vector<IpcSysJsonPara::schedule_group_data>::iterator it = u8Schedule.begin(); it != u8Schedule.end(); ++it)
                        {
                            hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
                            rep.AddMember(ndScheduleListItemEnable, it->_enable, &jvScheduleListItemObj);

                            hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                            for (int d = 0; d < 7; d++)
                            {
                                if (CHK_BIT_UNINT(&it->_weekday, d))
                                {
                                    rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                                }
                            }
                            rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                            rep.AddMember(ndScheStartTime, it->_start_time, &jvScheduleListItemObj);
                            rep.AddMember(ndScheEndTime, it->_end_time, &jvScheduleListItemObj);
                            rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                        }
                        rep.AddMember(ndScheduleList, jvScheduleListArr, &objChannel);
                    }
                    else
                    {
                        if (pCamera[ch].IRCutMode == 5 || blGetAllParam) 
                        {
                            if (timeToString(Transfer, pCamera[ch].StartTime.Hour, pCamera[ch].StartTime.Minute, pCamera[ch].StartTime.Second))
                            {
                                Transfer = Transfer.substr(0, 5);
                            }

                            rep.AddMember(ndStartTime, Transfer, &objChannel);

                            if (timeToString(Transfer, pCamera[ch].EndTime.Hour, pCamera[ch].EndTime.Minute, pCamera[ch].EndTime.Second))
                            {
                                Transfer = Transfer.substr(0, 5);
                            }

                            rep.AddMember(ndEndTime, Transfer, &objChannel);
                        }
                    }

                    if (pCamera[ch].IRCutMode == 3 || blGetAllParam)
                    {
                        rep.AddMember(ndImageSensitivity, pCamera[ch].ImageSensitivity, &objChannel);
                    }

                    if (!cpstFuncSwitch->IsMcuIRlight)
                    {
                        if (bPwmIRLed)
                        {
                            if (pCamera[ch].LEDEnable == 2) // Auto
                            {
                                rep.AddMember(ndIRLED, 2, &objChannel);
                            }
                            else
                            {
                                rep.AddMember(ndIRLED, 5, &objChannel); 
                            }

                            if (pCamera[ch].LEDEnable != 2 || blGetAllParam)
                            {
                                if (pIpcJParmManage().getFuncSwitch()->LEDType == 2)
                                {
                                    rep.AddMember(ndLowBeamLight, pCamera[ch].IRLEDStrength, &objChannel);
                                    rep.AddMember(ndhighbeamLight, pCamera[ch].IRLEDStrengthEx, &objChannel);
                                }
                                else if ((pIpcJParmManage().getFuncSwitch()->LEDType == 1) ||
                                         (cpstFuncSwitch->WarmLightEnable > 0 && cpstFuncSwitch->WarmLightControlType > 0))
                                {
                                    rep.AddMember(ndLowBeamLight, pCamera[ch].IRLEDStrength, &objChannel);
                                }

                                if (pIpcJParmManage().getFuncSwitch()->LEDType == 2)
                                {
                                    rep.AddMember(ndLowBeamIR, pCamera[ch].IRLEDStrength, &objChannel);
                                    rep.AddMember(ndhighbeamIR, pCamera[ch].IRLEDStrengthEx, &objChannel);
                                }
                                else if(pIpcJParmManage().getFuncSwitch()->LEDType == 1)
                                {
                                    rep.AddMember(ndLowBeamIR, pCamera[ch].IRLEDStrength, &objChannel);
                                }
                            }
                        }
                        else
                        {
                            if (pCamera[ch].LEDEnable == 2) // Auto
                            {
                                rep.AddMember(ndIRLED, 2, &objChannel);
                            }
                            else if (pCamera[ch].LEDEnable == 4)
                            {
                                rep.AddMember(ndIRLED, 4, &objChannel);
                            }
                            else
                            {
                                rep.AddMember(ndIRLED, 0, &objChannel);
                            }
                        }
                    }
                }
            #if (defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__) || defined(__PLATFORM_MTK_SSC379G__) || \
                defined(__PLATFORM_MTK_SSC369G__)) && !defined(_SUPPORT_THERMAL_)
                rep.AddMember(ndantioverexp, pCamera[ch].AntiOverEXPEnable ? true : false, &objChannel);
            #endif

                if (!pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
				{
                    rep.AddMember(ndVerticalMirror, pCamera[ch].Flip ? true : false, &objChannel);
                    rep.AddMember(ndHorizontalMirror, pCamera[ch].Mirror ? true : false, &objChannel);
                }

                if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
                {
                    rep.AddMember(ndcgj_enable, pCamera[ch].fiewangle_enable, &objChannel);
                    rep.AddMember(ndcgj_level, pCamera[ch].fiewangle_level, &objChannel);
                }

                RS_U8 u8Rotate = pCamera[ch].Rotate;
                if (pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
                {
                    u8Rotate = (pCamera[ch].Rotate + 2) % 4; 
                }

                if (CHK_BIT(&u8SupportCorridorChnBit, ch))
                {
                    if (u8Rotate == 0 || u8Rotate == 2)
                    {
                        rep.AddMember(ndCorridorMode, 0, &objChannel);
                    }
                    else
                    {
                        rep.AddMember(ndCorridorMode, 1, &objChannel);
                    }
                }

                if (!pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
                {
                    if (u8Rotate == 0 || u8Rotate == 1)
                    {
                        rep.AddMember(ndAngleRotationMode, 0, &objChannel);
                    }
                    else
                    {
                        rep.AddMember(ndAngleRotationMode, 1, &objChannel);
                    }
                }

                if (cpstFuncSwitch->SupportDigitalAntiShake && cpstFuncSwitch->IsRsDomeProduct &&
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] != SENSOR_SC8238_4K &&
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] != SENSOR_OS08C10)
                {
                    rep.AddMember(ndDigitalImageStabilization, pCamera[ch].DISEnable, &objChannel);
                }
                if (cpstFuncSwitch->SupportMcuDome)
                {
                    rep.AddMember(ndMaxZoomRatio, pCamera[ch].MaxZoomRatio, &objChannel);
                }

                RS_U8 BackLight_Value = 3;
                if (pCamera[ch].BackLightSwitch == 1 && pCamera[ch].DwdrMode == 0 && pCamera[ch].HLCSwitch == 0)
                {
                    BackLight_Value = 2; 
                }
                else if (pCamera[ch].DwdrMode == 1 && pCamera[ch].HLCSwitch == 0 && pCamera[ch].BackLightSwitch == 0)
                {
                    BackLight_Value = 0; 
                }
                else if (pCamera[ch].HLCSwitch == 1 && pCamera[ch].BackLightSwitch == 0 && pCamera[ch].DwdrMode == 0)
                {
                    BackLight_Value = 1; 
                }
                else
                {
                    BackLight_Value = 3;
                }

                if (!blGetAllParam)
                {
                    if (BackLight_Value == 0)
                    {
                        if (eHdrType == SdkCp::WDR_E)
                        {
                            rep.AddMember(ndWDRLevel, pCamera[ch].DwdrStrength, &objDaylightParam);
                        }
                        else
                        {
                            rep.AddMember(ndDWDRLevel, pCamera[ch].DwdrStrength, &objDaylightParam);
                        }
                    }
                    else if (BackLight_Value == 1)
                    {
                        if (cpstFuncSwitch->HLCEnable)
                        {
                            rep.AddMember(ndHLCLevel, pCamera[ch].HLCStrength, &objDaylightParam);
                        }
                    }
                }
                else
                {
                    if (eHdrType == SdkCp::WDR_E)
                    {
                        rep.AddMember(ndWDRLevel, pCamera[ch].DwdrStrength, &objDaylightParam);
                    }
                    else
                    {
                        rep.AddMember(ndDWDRLevel, pCamera[ch].DwdrStrength, &objDaylightParam);
                    }
                    if (cpstFuncSwitch->HLCEnable)
                    {
                        rep.AddMember(ndHLCLevel, pCamera[ch].HLCStrength, &objDaylightParam);
                    }
                }
                if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                {
                    rep.AddMember(ndBackLight, BackLight_Value, &objDaylightParam);

                    
                    if (pIpcJParmManage().getFuncSwitch()->BLCSliderEnable)
                    {
                        rep.AddMember(ndNewBackLightLevel, pCamera[ch].BackLightLevelBp, &objDaylightParam);
                    }
                    else
                    {
                        rep.AddMember(ndBackLightLevel, pCamera[ch].BackLightLevelBp, &objDaylightParam);
                    }

                    
                    rep.AddMember(ndBackLightArea, pCamera[ch].BackLightZone, &objDaylightParam);
                    
                }
                
                rep.AddMember(nd3DNoiseReduction, pCamera[ch].R3dnrMode, &objDaylightParam);

                if (pCamera[ch].R3dnrMode == 2 || blGetAllParam)
                {
                    rep.AddMember(nd3DNoiseLevel, pCamera[ch].R3dnrThreshTarget, &objDaylightParam);
                }

                if (isShowAGC)
                {
                    if (cpstFuncSwitch->AGCSliderEnable)
                    {
                        rep.AddMember(ndNewAGC, pCamera[ch].GainControlMode, &objDaylightParam);
                    }
                    else
                    {
                        rep.AddMember(ndAGC, pCamera[ch].GainControlMode, &objDaylightParam);
                    }
                }

                rep.AddMember(ndWhiteBalance, pCamera[ch].WBMode, &objDaylightParam);

                if (pCamera[ch].WBMode == 1 || blGetAllParam) // WhiteBalance Manual Mode
                {
                    rep.AddMember(ndWhiteBalanceRed, pCamera[ch].Rgain, &objDaylightParam);
                    rep.AddMember(ndWhiteBalanceGreen, pCamera[ch].Ggain, &objDaylightParam);
                    rep.AddMember(ndWhiteBalanceBlue, pCamera[ch].Bgain, &objDaylightParam);
                }

                if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                {
                    rep.AddMember(ndShutter, pCamera[ch].ShutterMode, &objDaylightParam);
                }

                if (cpstFuncSwitch->SupportPIRIS)
                {
                    if (!blGetAllParam)
                    {
                        if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                        {
                            if (pCamera[ch].ShutterMode == 0 || pCamera[ch].ShutterMode == 2) 
                            {
                                rep.AddMember(ndIrisMax, pCamera[ch].IrisMax, &objDaylightParam);
                                rep.AddMember(ndIrisMin, pCamera[ch].IrisMin, &objDaylightParam);
                            }
                            else if (pCamera[ch].ShutterMode == 1 || pCamera[ch].ShutterMode == 3) 
                            {
                                rep.AddMember(ndIris, pCamera[ch].IrisValue, &objDaylightParam);
                            }

                            if (pCamera[ch].ShutterMode == 0 || pCamera[ch].ShutterMode == 3) 
                            {
                                rep.AddMember(ndTimeExposure_Min, pCamera[ch].ShutterSpeedMin, &objDaylightParam);
                                rep.AddMember(ndTimeExposure_Max, pCamera[ch].ShutterSpeedMax, &objDaylightParam);
                            }
                            else if (pCamera[ch].ShutterMode == 1 || pCamera[ch].ShutterMode == 2) 
                            {
                                rep.AddMember(ndTimeExposure, pCamera[ch].ShutterSpeed, &objDaylightParam);
                            }
                        }
                    }
                    else
                    {
                        if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                        {
                            rep.AddMember(ndIrisMax, pCamera[ch].IrisMax, &objDaylightParam);
                            rep.AddMember(ndIrisMin, pCamera[ch].IrisMin, &objDaylightParam);
                            rep.AddMember(ndIris, pCamera[ch].IrisValue, &objDaylightParam);
                            
                            rep.AddMember(ndTimeExposure_Min, pCamera[ch].ShutterSpeedMin, &objDaylightParam);
                            rep.AddMember(ndTimeExposure_Max, pCamera[ch].ShutterSpeedMax, &objDaylightParam);
						    rep.AddMember(ndTimeExposure, pCamera[ch].ShutterSpeed, &objDaylightParam);
                        }
                    }
                }
                else
                {
                    if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                        rep.AddMember(ndTimeExposure, pCamera[ch].ShutterSpeed, &objDaylightParam);
                }

				if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
				{
					rep.AddMember(ndDefogMode, pCamera[ch].DefogMode, &objDaylightParam);
					if (pCamera[ch].DefogMode == 2)
					{
						rep.AddMember(ndDefogLevel, pCamera[ch].DefogStrength, &objDaylightParam);
					}
				}
                rep.AddMember(ndDayParam, objDaylightParam, &objChannel);

                 
                if (cpstFuncSwitch->BlackWhiteColorEnable && (!isnvrdev || (isnvrdev && issupportDayNightParamNVR)) &&
                    ((cpstFuncSwitch->SupportFullColorMode == RS_TRUE && pCamera[ch].ImageSetting != 0) ||
                     cpstFuncSwitch->SupportFullColorMode == RS_FALSE))
                {
                    if (pCamera[ch].CameraParamMode == 1)
                    {
                        rep.AddMember(ndCameraMode, 0, &objChannel);
                    }
                    else if (pCamera[ch].CameraParamMode == 2)
                    {
                        rep.AddMember(ndCameraMode, 1, &objChannel);
                    }

                    RS_U8 BackLight_Value = 3;
                    if (pCameraNight[ch].BackLightSwitch == 1 && pCameraNight[ch].DwdrMode == 0 && pCameraNight[ch].HLCSwitch == 0)
                    {
                        BackLight_Value = 2; 
                        if (pIpcJParmManage().getFuncSwitch()->BLCSliderEnable)
                        {
                            rep.AddMember(ndNewBackLightLevel, pCameraNight[ch].BackLightLevelBp, &objNightParam);
                            rep.AddMember(ndBackLightArea, pCameraNight[ch].BackLightZone, &objNightParam);
                        }
                    }
                    else if (pCameraNight[ch].DwdrMode == 1 && pCameraNight[ch].HLCSwitch == 0 && pCameraNight[ch].BackLightSwitch == 0)
                    {
                        BackLight_Value = 0; 
                        if (eHdrType == SdkCp::WDR_E)
                        {
                            rep.AddMember(ndWDRLevel, pCameraNight[ch].DwdrStrength, &objNightParam);
                        }
                        else
                        {
                            rep.AddMember(ndDWDRLevel, pCameraNight[ch].DwdrStrength, &objNightParam);
                        }
                    }
                    else if (pCameraNight[ch].HLCSwitch == 1 && pCameraNight[ch].BackLightSwitch == 0 && pCameraNight[ch].DwdrMode == 0)
                    {
                        BackLight_Value = 1; 
                        if (cpstFuncSwitch->HLCEnable)
                        {
                            rep.AddMember(ndHLCLevel, pCameraNight[ch].HLCStrength, &objNightParam);
                        }
						else if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch]) 
                        {
                            rep.AddMember(ndNewBackLightLevel, pCameraNight[ch].BackLightLevelBp, &objNightParam);
                            rep.AddMember(ndBackLightArea, pCameraNight[ch].BackLightZone, &objNightParam);
                        }
                    }

                    if(!bLpdEnhanceEnable[ch]  && !bfdEnhance[ch])
                        rep.AddMember(ndBackLight, BackLight_Value, &objNightParam);

                    rep.AddMember(nd3DNoiseReduction, pCameraNight[ch].R3dnrMode, &objNightParam);
                    if (pCameraNight[ch].R3dnrMode == 2)
                    {
                        rep.AddMember(nd3DNoiseLevel, pCameraNight[ch].R3dnrThreshTarget, &objNightParam);
                    }

                    if (isShowAGC)
                    {
                        if (pIpcJParmManage().getFuncSwitch()->AGCSliderEnable)
                        {
                            rep.AddMember(ndNewAGC, pCameraNight[ch].GainControlMode, &objNightParam);
                        }
                        else
                        {
                            rep.AddMember(ndAGC, pCameraNight[ch].GainControlMode, &objNightParam);
                        }
                    }

                    rep.AddMember(ndWhiteBalance, pCameraNight[ch].WBMode, &objNightParam);

                    if (pCameraNight[ch].WBMode == 1)
                    {
                        rep.AddMember(ndWhiteBalanceRed, pCameraNight[ch].Rgain, &objNightParam);
                        rep.AddMember(ndWhiteBalanceGreen, pCameraNight[ch].Ggain, &objNightParam);
                        rep.AddMember(ndWhiteBalanceBlue, pCameraNight[ch].Bgain, &objNightParam);
                    }

                    if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                	    rep.AddMember(ndShutter, pCameraNight[ch].ShutterMode, &objNightParam);
                    
                    if (cpstFuncSwitch->SupportPIRIS)
                    {
                        if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                        {
                            if (pCameraNight[ch].ShutterMode == 0 || pCameraNight[ch].ShutterMode == 2)
                            {
                                rep.AddMember(ndIrisMax, pCameraNight[ch].IrisMax, &objNightParam);
                                rep.AddMember(ndIrisMin, pCameraNight[ch].IrisMin, &objNightParam);
                            }
                            else if (pCameraNight[ch].ShutterMode == 1 || pCameraNight[ch].ShutterMode == 3)
                            {
                                rep.AddMember(ndIris, pCameraNight[ch].IrisValue, &objNightParam);
                            }

                            if (pCameraNight[ch].ShutterMode == 0 || pCameraNight[ch].ShutterMode == 3)
                            {
                                rep.AddMember(ndTimeExposure_Max, pCameraNight[ch].ShutterSpeedMax, &objNightParam);
                                rep.AddMember(ndTimeExposure_Min, pCameraNight[ch].ShutterSpeedMin, &objNightParam);
                            }
                            else if (pCameraNight[ch].ShutterMode == 1 || pCameraNight[ch].ShutterMode == 2)
                            {
                                rep.AddMember(ndTimeExposureNight, pCameraNight[ch].ShutterSpeed, &objNightParam);
                            }
                        }
                    }
                    else
                    {
                        if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                            rep.AddMember(ndTimeExposureNight, pCameraNight[ch].ShutterSpeed, &objNightParam);
                    }

					if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
					{
						rep.AddMember(ndDefogMode, pCameraNight[ch].DefogMode, &objNightParam);
						if (pCameraNight[ch].DefogMode == 2)
						{
							rep.AddMember(ndDefogLevel, pCameraNight[ch].DefogStrength, &objNightParam);
						}
					}

                    rep.AddMember(ndNightParam, objNightParam, &objChannel);
                }

                rep.AddMember(ndSupportDefault, true, &objChannel);
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }

#if defined(_SUPPORT_THERMAL_)
            const IpcSysJsonPara::ColorParam_t *pColorParam = NULL;
            GetStructPtrM(pColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);

            const IpcSysJsonPara::ThermalCameraParam_t *pTempCamera = NULL;
            GetStructPtrM(pTempCamera, IpcSysJsonPara::ThermalCameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA);

            for (int ch = MAX_OPTICAL_CHN_NUM; ch < u8MaxChnNum; ch++)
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
                rep.AddMember(ndVerticalMirror, pCamera[ch].Flip ? true : false, &objChannel);
                rep.AddMember(ndHorizontalMirror, pCamera[ch].Mirror ? true : false, &objChannel);

                RS_U8 u8Rotate = pCamera[ch].Rotate;
                if (cpstFuncSwitch->IsNeedFlip == RS_TRUE)
                {
                    u8Rotate = (pCamera[ch].Rotate + 2) % 4; 
                }

                if (u8Rotate == 0 || u8Rotate == 1)
                {
                    rep.AddMember(ndAngleRotationMode, 0, &objChannel);
                }
                else
                {
                    rep.AddMember(ndAngleRotationMode, 1, &objChannel);
                }

                if (CHK_BIT(&u8SupportCorridorChnBit, ch))
                {
                    if (u8Rotate == 0 || u8Rotate == 2)
                    {
                        rep.AddMember(ndCorridorMode, 0, &objChannel);
                    }
                    else
                    {
                        rep.AddMember(ndCorridorMode, 1, &objChannel);
                    }
                }

                rep.AddMember(nd2DNoisePercentLevel, pTempCamera->R2dNoiseReduction, &objChannel);
                rep.AddMember(nd3DNoisePercentLevel, pTempCamera->R3dNoiseReduction, &objChannel);
                rep.AddMember(ndDetaileLevel, pTempCamera->DetailEnhancement, &objChannel);
                rep.AddMember(ndEnhanceArea, pTempCamera->EnhanceRegional, &objChannel);

                Rect_t stRect{};
                ExchangleRect(ch, pTempCamera->CustomEnhanceRect, stRect, RS_FALSE);
                hl::json::Value objZoneItem(hl::json::kObjectType);
                rep.AddMember(ndZoneNo, 1, &objZoneItem);
                hl::json::Value objRectInfo(hl::json::kObjectType);
                rep.AddMember(ndLeft, stRect.X, &objRectInfo);
                rep.AddMember(ndTop, stRect.Y, &objRectInfo);
                rep.AddMember(ndWidth, stRect.Width, &objRectInfo);
                rep.AddMember(ndHeight, stRect.Height, &objRectInfo);
                rep.AddMember(ndRect, objRectInfo, &objZoneItem);
                rep.AddMember(ndZoneInfo, ndZoneInfoItem, objZoneItem, &objChannel);

                rep.AddMember(ndPalette, pColorParam[ch].Palette, &objChannel);
                rep.AddMember(ndFusion, pTempCamera->Fusiontype, &objChannel);
                rep.AddMember(ndImageFusion, pTempCamera->ImageFusionRatio, &objChannel);
                rep.AddMember(ndEdgeFusion, pTempCamera->EdgeFusionRatio, &objChannel);
                rep.AddMember(ndHorizontalTrim, pTempCamera->HorizontalTrim, &objChannel);
                rep.AddMember(ndVerticaTrim, pTempCamera->VerticalTrim, &objChannel);
                rep.AddMember(ndFusionDistance, (double)pTempCamera->FusionDistance / 100, &objChannel);
                rep.AddMember(ndSupportBackgroundCorr, true, &objChannel);
                rep.AddMember(ndSupportShutterCorr, true, &objChannel);
                rep.AddMember(ndSupportDefault, true, &objChannel);
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
#endif
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::PreviewCtrl_t PreviewCtrl[MAX_CHN_NUM], PreviewCtrlBp[MAX_CHN_NUM];
            IpcSysJsonPara::CameraParam_t Camera[MAX_CHN_NUM], CameraBp[MAX_CHN_NUM];
            IpcSysJsonPara::CameraParam_t CameraNight[MAX_CHN_NUM], CameraNightBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrl);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Camera);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, CameraNight);
            rs_memcpy_s(PreviewCtrlBp, sizeof(PreviewCtrl), PreviewCtrl, sizeof(PreviewCtrl));
            rs_memcpy_s(CameraBp, sizeof(Camera), Camera, sizeof(Camera));
            rs_memcpy_s(CameraNightBp, sizeof(CameraNight), CameraNight, sizeof(CameraNight));

            IpcSysJsonPara::FloodLightParam_t stFloodLightParam[MAX_CHN_NUM], stFloodLightParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);
            rs_memcpy_s(stFloodLightParamBp, sizeof(stFloodLightParam), stFloodLightParam, sizeof(stFloodLightParam));

            std::map<int, int> mapMutualParam;
            unsigned int u32ChnParamBit = 0;

#if defined(_SUPPORT_THERMAL_)
            for (int ch = 0; ch < MAX_OPTICAL_CHN_NUM; ch++)
#else
            for (int ch = 0; ch < u8MaxChnNum; ch++)
#endif
            {
				std::vector<std::string> vesubsUrl; 
                if (cpstFuncSwitch->SupportPIRIS)
                {
                    ndShutter.AddValue("ShutterFirst", 2);
                    ndShutter.AddValue("IrisFirst", 3);
                    const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
                    GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                    ConfigExposureParam(ch, ndTimeExposure, ndTimeExposure_Max, ndTimeExposure_Min, pCamera);
                    if (cpstFuncSwitch->BlackWhiteColorEnable)
                    {
                        ApiFixedNode<string, 30> ndTimeExposureNight_Min("shutter_min");
                        ApiFixedNode<string, 30> ndTimeExposureNight_Max("shutter_max");
                        const IpcSysJsonPara::CameraParam_t *pCameraNight = NULL;
                        GetStructPtrM(pCameraNight, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);
                        ConfigExposureParam(ch, ndTimeExposureNight, ndTimeExposureNight_Max, ndTimeExposureNight_Min, pCameraNight);
                    }
                }
                else
                {
                    const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
                    GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                    ConfigExposureParam(ch, ndTimeExposure, pCamera);
                    if (cpstFuncSwitch->BlackWhiteColorEnable)
                    {
                        const IpcSysJsonPara::CameraParam_t *pCameraNight = NULL;
                        GetStructPtrM(pCameraNight, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);
                        ConfigExposureParam(ch, ndTimeExposureNight, pCameraNight);
                    }
                }

                SdkCp::HdrType_E eHdrType = SdkCp::NOT_SUPPORT_HDR_E;

                eHdrType = SensorManage::Instance()->GetHdrType(ch);

                ApiFixedNode<string, 4> ndBackLight("back_light");
                ndBackLight.AddValue((eHdrType == SdkCp::WDR_E) ? "WDR" : "DWDR", 0);
                if (cpstFuncSwitch->HLCEnable)
                {
                    ndBackLight.AddValue("HLC", 1);
                }
                ndBackLight.AddValue("BacklightCompensation", 2);
                ndBackLight.AddValue("Close", 3);

                httpoptlog::WebEventOptLog optlog(NET_CLT_CAMERASET, atoi(user_name.c_str()), remoteip);
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);

                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);

                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, ch);

                        if (rep.FindMember(ndImageSetting, nValue, &objChannel))
                        {
                            Camera[ch].ImageSetting = (RS_U8)nValue;
                        }

                        if (cpstFuncSwitch->SupportFullColorMode)
                        {
                            if (Camera[ch].ImageSetting == 0) 
                            {
                                const hl::json::Value &FullColorParamobj = rep.FindMember(ndFullColorMode, bFind, &objChannel);

                                if (rep.FindMember(ndWhiteLight, nValue, &FullColorParamobj))
                                {
                                    Camera[ch].WhiteLight = (RS_U8)nValue;

                                    if (Camera[ch].WhiteLight == 1)
                                    {
                                        if (cpstFuncSwitch->SupportFullColorMode)
                                        {
                                            if ((cpstFuncSwitch->WarmLightControlType2 >= 1))
                                            {
                                                if (rep.FindMember(ndLowBeamLight, nValue, &FullColorParamobj))
                                                {
                                                    PreviewCtrl[ch].SupplementLightValue = (RS_U8)nValue;
                                                }

                                                if (rep.FindMember(ndhighbeamLight, nValue, &FullColorParamobj))
                                                {
                                                    PreviewCtrl[ch].SupplementLightValue2 = (RS_U8)nValue;
                                                }
                                                
                                                if (rep.FindMember(ndLowBeamWhite, nValue, &FullColorParamobj))
                                                {
                                                    PreviewCtrl[ch].SupplementLightValue = (RS_U8)nValue;
                                                }

                                                if (rep.FindMember(ndhighbeamWhite, nValue, &FullColorParamobj))
                                                {
                                                    PreviewCtrl[ch].SupplementLightValue2 = (RS_U8)nValue;
                                                }
                                            }
                                            else
                                            {
                                                if (rep.FindMember(ndLightDistance, nValue, &FullColorParamobj))
                                                {
                                                    PreviewCtrl[ch].SupplementLightValue = (RS_U8)nValue;
                                                }
                                            }
                                        }
                                    }

                                    if (Camera[ch].WhiteLight == 2) 
                                    {
                                        if (isnewsche)
                                        {
                                            const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList_WhiteLight, bFind, &FullColorParamobj);
                                            unsigned int as32Type;
                                            std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule, u8ScheduleBp;
                                            IpcSysJsonPara::schedule_group_data tmp_data(0, 0, 0, 0);
                                            u8Schedule.clear();
                                            if (bFind && jvScheduleListArr.IsArray())
                                            {
                                                for (unsigned int i = 0; i < jvScheduleListArr.Size(); i++)
                                                {
                                                    const hl::json::Value &jvScheduleListItemObj = jvScheduleListArr[i];
                                                    if (rep.FindMember(ndScheduleListItemEnable, nValue, &jvScheduleListItemObj))
                                                    {
                                                        tmp_data._enable = nValue;
                                                    }

                                                    std::list<int> lstWeekday;
                                                    lstWeekday.clear();
                                                    if (rep.FindMember(ndWeekday, ndWeekdayItems, lstWeekday, &jvScheduleListItemObj))
                                                    {
                                                        tmp_data._weekday = 0;
                                                        for (std::list<int>::iterator it = lstWeekday.begin(); it != lstWeekday.end(); ++it)
                                                        {
                                                            SET_BIT_UNINT(&tmp_data._weekday, *it);
                                                        }
                                                    }

                                                    if (rep.FindMember(ndScheStartTime, nValue, &jvScheduleListItemObj))
                                                    {
                                                        tmp_data._start_time = nValue;
                                                    }

                                                    if (rep.FindMember(ndScheEndTime, nValue, &jvScheduleListItemObj))
                                                    {
                                                        tmp_data._end_time = nValue;
                                                    }
                                                    u8Schedule.push_back(tmp_data);
                                                }

                                                pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8ScheduleBp, ch);
                                                if (!(u8Schedule == u8ScheduleBp))
                                                {
                                                    pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8Schedule, ch, true);
                                                }
                                            }
                                        }
                                        else
                                        {
                                            const hl::json::Value &TimeScheduleArray = rep.FindMember(ndSchedule_WhiteLight, bFind, &FullColorParamobj);

                                            if (bFind && TimeScheduleArray.IsArray())
                                            {
                                                for (unsigned int k = 0; k < TimeScheduleArray.Size(); k++)
                                                {
                                                    const hl::json::Value &objTimeSchedule = TimeScheduleArray[k];

                                                    if (bFind && objTimeSchedule.IsObject())
                                                    {
                                                        RS_U8 u8FLTNormalScheduleValue[8][48] = {0};
                                                        RS_U8 u8FLTNormalScheduleValueBp[8][48] = {0};
                                                        const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objTimeSchedule);

                                                        if (bFind && weekArray.IsArray() && (weekArray.Size() == 7))
                                                        {
                                                            for (unsigned int w = 0; w < weekArray.Size(); w++)
                                                            {
                                                                int as32DayIndex = 0, as32TimeIndex = 0;
                                                                list<int> lstTime;
                                                                const hl::json::Value &objDay = weekArray[w];

                                                                if (rep.FindMember(ndDay, nValue, &objDay))
                                                                {
                                                                    as32DayIndex = nValue;
                                                                }

                                                                if (rep.FindMember(ndTime, ndTimeItem, lstTime, &objDay))
                                                                {
                                                                    for (BOOST_AUTO(ptr, lstTime.begin()); ptr != lstTime.end(); ptr++)
                                                                    {
                                                                        u8FLTNormalScheduleValue[as32DayIndex][as32TimeIndex] = *ptr;
                                                                        as32TimeIndex++;
                                                                    }
                                                                }
                                                            }
                                                        }

                                                        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8FLTNormalScheduleValueBp, ch);
                                                        if (memcmp(u8FLTNormalScheduleValue, u8FLTNormalScheduleValueBp, sizeof(u8FLTNormalScheduleValue)))
                                                        {
                                                            pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8FLTNormalScheduleValue, ch, true);
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }

                                if (rep.FindMember(ndImageSensitivity, nValue, &FullColorParamobj))
                                {
                                    Camera[ch].WarmLightLevel = (RS_U8)nValue;
                                }
                            }
                            else if (Camera[ch].ImageSetting == 1) 
                            {
                                const hl::json::Value &DayNightParamobj = rep.FindMember(ndDayNightMode, bFind, &objChannel);

                                if (rep.FindMember(ndIRCutMode, nValue, &DayNightParamobj))
                                {
                                    Camera[ch].IRCutMode = (RS_U8)nValue;

                                    if (Camera[ch].IRCutMode != 1)
                                    {
                                        if (!cpstFuncSwitch->IsMcuIRlight)
                                        {
                                            if (rep.FindMember(ndIRLED, nValue, &DayNightParamobj))
                                            {
                                                Camera[ch].LEDEnable = nValue;
                                            }

                                            if (bPwmIRLed && (Camera[ch].LEDEnable == 5))
                                            {
                                                if (rep.FindMember(ndLowBeamLight, nValue, &DayNightParamobj))
                                                {
                                                    Camera[ch].IRLEDStrength = (RS_U8)nValue;
                                                }

                                                if (rep.FindMember(ndhighbeamLight, nValue, &DayNightParamobj))
                                                {
                                                    Camera[ch].IRLEDStrengthEx = (RS_U8)nValue;
                                                }
                                                
                                                if (rep.FindMember(ndLowBeamIR, nValue, &DayNightParamobj))
                                                {
                                                    Camera[ch].IRLEDStrength = (RS_U8)nValue;
                                                }

                                                if (rep.FindMember(ndhighbeamIR, nValue, &DayNightParamobj))
                                                {
                                                    Camera[ch].IRLEDStrengthEx = (RS_U8)nValue;
                                                }
                                            }
                                        }

                                        if (Camera[ch].IRCutMode == 5) 
                                        {
                                            if (isnewsche)
                                            {
                                                const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList_IRCut, bFind, &DayNightParamobj);
                                                unsigned int as32Type;
                                                std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule, u8ScheduleBp;
                                                IpcSysJsonPara::schedule_group_data tmp_data(0, 0, 0, 0);
                                                u8Schedule.clear();
                                                if (bFind && jvScheduleListArr.IsArray())
                                                {
                                                    for (unsigned int i = 0; i < jvScheduleListArr.Size(); i++)
                                                    {
                                                        const hl::json::Value &jvScheduleListItemObj = jvScheduleListArr[i];
                                                        if (rep.FindMember(ndScheduleListItemEnable, nValue, &jvScheduleListItemObj))
                                                        {
                                                            tmp_data._enable = nValue;
                                                        }

                                                        std::list<int> lstWeekday;
                                                        lstWeekday.clear();
                                                        if (rep.FindMember(ndWeekday, ndWeekdayItems, lstWeekday, &jvScheduleListItemObj))
                                                        {
                                                            tmp_data._weekday = 0;
                                                            for (std::list<int>::iterator it = lstWeekday.begin(); it != lstWeekday.end(); ++it)
                                                            {
                                                                SET_BIT_UNINT(&tmp_data._weekday, *it);
                                                            }
                                                        }

                                                        if (rep.FindMember(ndScheStartTime, nValue, &jvScheduleListItemObj))
                                                        {
                                                            tmp_data._start_time = nValue;
                                                        }

                                                        if (rep.FindMember(ndScheEndTime, nValue, &jvScheduleListItemObj))
                                                        {
                                                            tmp_data._end_time = nValue;
                                                        }
                                                        u8Schedule.push_back(tmp_data);
                                                    }

                                                    pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IRCUT_MODE, u8ScheduleBp, ch);
                                                    if (!(u8Schedule == u8ScheduleBp))
                                                    {
                                                        pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_IRCUT_MODE, u8Schedule, ch, true);
                                                    }
                                                }
                                            }
                                            else
                                            {
                                                const hl::json::Value &TimeScheduleArray = rep.FindMember(ndSchedule_IRCut, bFind, &DayNightParamobj);

                                                if (bFind && TimeScheduleArray.IsArray())
                                                {
                                                    for (unsigned int k = 0; k < TimeScheduleArray.Size(); k++)
                                                    {
                                                        const hl::json::Value &objTimeSchedule = TimeScheduleArray[k];

                                                        if (bFind && objTimeSchedule.IsObject())
                                                        {
                                                            RS_U8 u8IRCutScheduleValue[8][48] = {0};
                                                            RS_U8 u8IRCutScheduleValueBp[8][48] = {0};
                                                            const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objTimeSchedule);

                                                            if (bFind && weekArray.IsArray() && (weekArray.Size() == 7))
                                                            {
                                                                for (unsigned int w = 0; w < weekArray.Size(); w++)
                                                                {
                                                                    int as32DayIndex = 0, as32TimeIndex = 0;
                                                                    list<int> lstTime;
                                                                    const hl::json::Value &objDay = weekArray[w];

                                                                    if (rep.FindMember(ndDay, nValue, &objDay))
                                                                    {
                                                                        as32DayIndex = nValue;
                                                                    }

                                                                    if (rep.FindMember(ndTime, ndTimeItem, lstTime, &objDay))
                                                                    {
                                                                        for (BOOST_AUTO(ptr, lstTime.begin()); ptr != lstTime.end(); ptr++)
                                                                        {
                                                                            u8IRCutScheduleValue[as32DayIndex][as32TimeIndex] = *ptr;
                                                                            as32TimeIndex++;
                                                                        }
                                                                    }
                                                                }
                                                            }

                                                            pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IRCUT_MODE, u8IRCutScheduleValueBp, ch);
                                                            if (memcmp(u8IRCutScheduleValue, u8IRCutScheduleValueBp, sizeof(u8IRCutScheduleValue)))
                                                            {
                                                                pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_IRCUT_MODE, u8IRCutScheduleValue, ch, true);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }

                                        if (Camera[ch].IRCutMode == 3)
                                        {
                                            if (rep.FindMember(ndImageSensitivity, nValue, &DayNightParamobj))
                                            {
                                                Camera[ch].ImageSensitivity = (RS_U8)nValue;
                                            }
                                        }
                                    }
                                }
                            }
                            else if (Camera[ch].ImageSetting == 3)
                            {
                                stFloodLightParam[ch].FloodLightMode = 0;
                            }
                        }
                        else
                        {
                            if (rep.FindMember(ndIRCutMode, nValue, &objChannel))
                            {
                                Camera[ch].IRCutMode = (RS_U8)nValue;
                            }

                            if (Camera[ch].IRCutMode == 3)
                            {
                                if (rep.FindMember(ndImageSensitivity, nValue, &objChannel))
                                {
                                    Camera[ch].ImageSensitivity = (RS_U8)nValue;
                                }
                            }

                            if (Camera[ch].IRCutMode == 5)
                            {
                                if (isnewsche)
                                {
                                    const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind, &objChannel);
                                    unsigned int as32Type;
                                    std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule, u8ScheduleBp;
                                    IpcSysJsonPara::schedule_group_data tmp_data(0, 0, 0, 0);
                                    u8Schedule.clear();
                                    if (bFind && jvScheduleListArr.IsArray())
                                    {
                                        for (unsigned int i = 0; i < jvScheduleListArr.Size(); i++)
                                        {
                                            const hl::json::Value &jvScheduleListItemObj = jvScheduleListArr[i];
                                            if (rep.FindMember(ndScheduleListItemEnable, nValue, &jvScheduleListItemObj))
                                            {
                                                tmp_data._enable = nValue;
                                            }

                                            std::list<int> lstWeekday;
                                            lstWeekday.clear();
                                            if (rep.FindMember(ndWeekday, ndWeekdayItems, lstWeekday, &jvScheduleListItemObj))
                                            {
                                                tmp_data._weekday = 0;
                                                for (std::list<int>::iterator it = lstWeekday.begin(); it != lstWeekday.end(); ++it)
                                                {
                                                    SET_BIT_UNINT(&tmp_data._weekday, *it);
                                                }
                                            }

                                            if (rep.FindMember(ndScheStartTime, nValue, &jvScheduleListItemObj))
                                            {
                                                tmp_data._start_time = nValue;
                                            }

                                            if (rep.FindMember(ndScheEndTime, nValue, &jvScheduleListItemObj))
                                            {
                                                tmp_data._end_time = nValue;
                                            }
                                            u8Schedule.push_back(tmp_data);
                                        }

                                        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IMG_SCH, u8ScheduleBp, ch);
                                        if (!(u8Schedule == u8ScheduleBp))
                                        {
                                            pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_IMG_SCH, u8Schedule, ch, true);
                                        }
                                    }
                                }
                                else
                                {
                                    RS_U32 hour = 0, minute = 0;
                                    string hourbuf, minutebuf;
                                    stringstream tmp;

                                    if (rep.FindMember(ndStartTime, Transfer, &objChannel))
                                    {
                                        hourbuf = Transfer.substr(0, 2);
                                        minutebuf = Transfer.substr(3, 2);
                                        tmp << hourbuf;
                                        tmp >> hour;
                                        tmp.clear();
                                        tmp << minutebuf;
                                        tmp >> minute;
                                        tmp.clear();

                                        if (hour > 23 || minute > 59)
                                        {
                                            return rep.SetRespond(0, "The request data for error!-->StartTime_hour or StartTime_minute which input is  error!!!");
                                        }

                                        Transfer += ":00";
                                        stringToTime(Transfer, Camera[ch].StartTime.Hour, Camera[ch].StartTime.Minute, Camera[ch].StartTime.Second);
                                    }

                                    if (rep.FindMember(ndEndTime, Transfer, &objChannel))
                                    {
                                        hourbuf = Transfer.substr(0, 2);
                                        minutebuf = Transfer.substr(3, 2);
                                        tmp << hourbuf;
                                        tmp >> hour;
                                        tmp.clear();
                                        tmp << minutebuf;
                                        tmp >> minute;
                                        tmp.clear();

                                        if (hour > 23 || minute > 59)
                                        {
                                            return rep.SetRespond(0, "The request data error!-->EndTime_hour or EndTime_minute which input is  error!!!");
                                        }

                                        Transfer += ":00";
                                        stringToTime(Transfer, Camera[ch].EndTime.Hour, Camera[ch].EndTime.Minute, Camera[ch].EndTime.Second);
                                    }

                                    if ((Camera[ch].StartTime.Hour == Camera[ch].EndTime.Hour) && (Camera[ch].StartTime.Minute == Camera[ch].EndTime.Minute))
                                    {
                                        return rep.SetRespond(0, "The request data error!--> StartTime and EndTime can't same!!!");
                                    }
                                }
                            }

                            if (!cpstFuncSwitch->IsMcuIRlight)
                            {
                                if (rep.FindMember(ndIRLED, nValue, &objChannel))
                                {
                                    Camera[ch].LEDEnable = nValue;
                                }

                                if (bPwmIRLed && (Camera[ch].LEDEnable == 5))
                                {
                                    if (rep.FindMember(ndLowBeamLight, nValue, &objChannel))
                                    {
                                        Camera[ch].IRLEDStrength = (RS_U8)nValue;
                                    }

                                    if (rep.FindMember(ndhighbeamLight, nValue, &objChannel))
                                    {
                                        Camera[ch].IRLEDStrengthEx = (RS_U8)nValue;
                                    }
									
									if (rep.FindMember(ndLowBeamIR, nValue, &objChannel))
                                    {
                                        Camera[ch].IRLEDStrength = (RS_U8)nValue;
                                    }

                                    if (rep.FindMember(ndhighbeamIR, nValue, &objChannel))
                                    {
                                        Camera[ch].IRLEDStrengthEx = (RS_U8)nValue;
                                    }
                                }
                            }
                        }

                    #if (defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__) || defined(__PLATFORM_MTK_SSC379G__) || \
                        defined(__PLATFORM_MTK_SSC369G__)) && !defined(_SUPPORT_THERMAL_)
                        if(rep.FindMember(ndantioverexp, nValue, &objChannel))
                        {
                            Camera[ch].AntiOverEXPEnable = nValue;
                        }
                    #endif

						if (!pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
						{
                            if (rep.FindMember(ndVerticalMirror, nValue, &objChannel))
                            {
                                Camera[ch].Flip = nValue;
                            }

                            if (rep.FindMember(ndHorizontalMirror, nValue, &objChannel))
                            {
                                Camera[ch].Mirror = nValue;
                            }
                        }

                        if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
                        {
                            if (rep.FindMember(ndcgj_enable, nValue, &objChannel))
                            {
                                Camera[ch].fiewangle_enable = (RS_U8)nValue;
                            }
                            if (rep.FindMember(ndcgj_level, nValue, &objChannel))
                            {
                                Camera[ch].fiewangle_level = (RS_U8)nValue;
                            }
                            DEBUG("ndcgj_ fiewangle_enable:[%d] fiewangle_level:[%d]!!", Camera[ch].fiewangle_enable, Camera[ch].fiewangle_level);
                        }

                        if (cpstFuncSwitch->SupportDigitalAntiShake && cpstFuncSwitch->IsRsDomeProduct &&
                            ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] != SENSOR_SC8238_4K)
                        {
                            if (rep.FindMember(ndDigitalImageStabilization, nValue, &objChannel))
                            {
                                Camera[ch].DISEnable = nValue;
                            }
                        }
                        if (cpstFuncSwitch->SupportMcuDome)
                        {
                            if (rep.FindMember(ndMaxZoomRatio, nValue, &objChannel))
                            {
                                Camera[ch].MaxZoomRatio = nValue;
                            }
                        }

                        RS_U8 CorridorMode = 0, AngleRotationMode = 0;

                        if (CHK_BIT(&u8SupportCorridorChnBit, ch) && (rep.FindMember(ndCorridorMode, nValue, &objChannel)))
                        {
                            CorridorMode = nValue;
                        }

                        if (rep.FindMember(ndAngleRotationMode, nValue, &objChannel))
                        {
                            AngleRotationMode = nValue;
                        }

                        if (CorridorMode == 1 && AngleRotationMode == 0)
                        {
                            Camera[ch].Rotate = 1;
                        }
                        else if (CorridorMode == 1 && AngleRotationMode == 1)
                        {
                            Camera[ch].Rotate = 3;
                        }
                        else if (CorridorMode == 0 && AngleRotationMode == 1)
                        {
                            Camera[ch].Rotate = 2;
                        }
                        else
                        {
                            Camera[ch].Rotate = 0;
                        }

                        if (pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
                        {
                            Camera[ch].Rotate = (Camera[ch].Rotate + 2) % 4; 
                        }

                        const hl::json::Value &DaylightParamobj = rep.FindMember(ndDayParam, bFind, &objChannel);

                         
                        if (bFind && DaylightParamobj.IsObject())
                        {
                            if (!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                            {
                                rep.FindMember(ndBackLight, nValue, &DaylightParamobj);
                                if (nValue == 0 && DaylightParamobj.HasMember("back_light")) 
                                {
                                    Camera[ch].DwdrMode = 1;
                                    Camera[ch].HLCSwitch = 0;
                                    Camera[ch].BackLightSwitch = 0;
                                    if ((eHdrType == SdkCp::WDR_E) && (rep.FindMember(ndWDRLevel, nValue, &DaylightParamobj)))
                                    {
                                        Camera[ch].DwdrStrength = nValue;
                                    }
                                    else if (rep.FindMember(ndDWDRLevel, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].DwdrStrength = nValue;
                                    }
                                }
                                else if (cpstFuncSwitch->HLCEnable && nValue == 1) 
                                {
                                    Camera[ch].HLCSwitch = 1;
                                    Camera[ch].DwdrMode = 0;
                                    Camera[ch].BackLightSwitch = 0;
                                    if (rep.FindMember(ndHLCLevel, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].HLCStrength = nValue;
                                    }
                                }
                                else if (nValue == 2) 
                                {
                                    Camera[ch].BackLightSwitch = 1;
                                    Camera[ch].DwdrMode = 0;
                                    Camera[ch].HLCSwitch = 0;
                                    if ((cpstFuncSwitch->BLCSliderEnable) && (rep.FindMember(ndNewBackLightLevel, nValue, &DaylightParamobj)))
                                    {
                                        Camera[ch].BackLightLevel = nValue;
                                        Camera[ch].BackLightLevelBp = nValue;
                                    }
                                    else if (rep.FindMember(ndBackLightLevel, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].BackLightLevel = nValue;
                                        Camera[ch].BackLightLevelBp = nValue;
                                    }
                                    
                                    if (rep.FindMember(ndBackLightArea, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].BackLightZone = nValue;
                                        switch (Camera[ch].BackLightZone)
                                        {
                                        case 0:
                                            Camera[ch].BackLightMode = 2;
                                            break;
                                        case 1:
                                            Camera[ch].BackLightMode = 4;
                                            break;
                                        case 2:
                                            Camera[ch].BackLightMode = 3;
                                            break;
                                        case 3:
                                            Camera[ch].BackLightMode = 5;
                                            break;
                                        case 4:
                                        default:
                                            Camera[ch].BackLightMode = 6;
                                            break;
                                        }
                                    }
                                }
                                else 
                                {
                                    Camera[ch].BackLightSwitch = 0;
                                    Camera[ch].DwdrMode = 0;
                                    Camera[ch].HLCSwitch = 0;
                                    Camera[ch].BackLightMode = 0;
                                }
                            }

                            if (rep.FindMember(nd3DNoiseReduction, nValue, &DaylightParamobj))
                            {
                                Camera[ch].R3dnrMode = nValue;

                                if (Camera[ch].R3dnrMode == 2)
                                {
                                    if (rep.FindMember(nd3DNoiseLevel, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].R3dnrThreshTarget = nValue;
                                    }
                                }
                            }

                            if (isShowAGC)
                            {
                                if ((cpstFuncSwitch->AGCSliderEnable) && (rep.FindMember(ndNewAGC, nValue, &DaylightParamobj)))
                                {
                                    Camera[ch].GainControlMode = nValue;
                                    SET_BIT(&Camera[ch].NewParamUsedCheck, 1);
                                }
                                else if (rep.FindMember(ndAGC, nValue, &DaylightParamobj))
                                {
                                    Camera[ch].GainControlMode = nValue;
                                    CLR_BIT(&Camera[ch].NewParamUsedCheck, 1);
                                }
                            }

                            if (rep.FindMember(ndWhiteBalance, nValue, &DaylightParamobj))
                            {
                                Camera[ch].WBMode = nValue;

                                if (Camera[ch].WBMode == 1)
                                {
                                    if (rep.FindMember(ndWhiteBalanceRed, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].Rgain = nValue;
                                    }

                                    if (rep.FindMember(ndWhiteBalanceGreen, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].Ggain = nValue;
                                    }

                                    if (rep.FindMember(ndWhiteBalanceBlue, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].Bgain = nValue;
                                    }
                                }
                            }

                            if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                            {
                                if (rep.FindMember(ndShutter, nValue, &DaylightParamobj))
                                {
                                    Camera[ch].ShutterMode = nValue;
                                }
                            }

                            if (!cpstFuncSwitch->SupportPIRIS)
                            {
                                
                                const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
                                GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                                if (Camera[ch].ShutterMode == 1 && pCamera->ShutterSpeed == 29)
                                {
                                    if (Camera[ch].FlickerCtrl == 0) // 50hz 1/100
                                        Camera[ch].ShutterSpeed = 7;
                                    else if (Camera[ch].FlickerCtrl == 1) // 60hz 1/120
                                        Camera[ch].ShutterSpeed = 8;
                                    MainThread::Instance()->SetExShutterSpeed(Camera[ch].ShutterSpeed);
                                }
                                else
                                {
                                    if (!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                                    {
                                        if (rep.FindMember(ndTimeExposure, nValue, &DaylightParamobj))
                                        {
                                            Camera[ch].ShutterSpeed = nValue;
                                        }
                                        MainThread::Instance()->SetExShutterSpeed(Camera[ch].ShutterSpeed);
                                    }
                                }
                            }
                            else
                            {
                                if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                                {
                                    if (rep.FindMember(ndIrisMax, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].IrisMax = nValue;
                                    }

                                    if (rep.FindMember(ndIrisMin, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].IrisMin = nValue;
                                    }

                                    if (rep.FindMember(ndIris, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].IrisValue = nValue;
                                    }

                                    if (Camera[ch].IrisMax <= Camera[ch].IrisMin)
                                    {
                                        return rep.SetRespond(0, "The request data error!");
                                    }

                                    if (rep.FindMember(ndTimeExposure_Max, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].ShutterSpeedMax = nValue;
                                    }

                                    if (rep.FindMember(ndTimeExposure_Min, nValue, &DaylightParamobj))
                                    {
                                        Camera[ch].ShutterSpeedMin = nValue;
                                    }

                                    if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                                    {
                                        if (rep.FindMember(ndTimeExposure, nValue, &DaylightParamobj))
                                        {
                                            Camera[ch].ShutterSpeed = nValue;
                                            MainThread::Instance()->SetExShutterSpeed(Camera[ch].ShutterSpeed);
                                        }
                                    }

                                    if (Camera[ch].ShutterSpeedMax >= Camera[ch].ShutterSpeedMin)
                                    {
                                        if (CameraBp[ch].FlickerCtrl == 0)
                                        {
                                            Camera[ch].ShutterSpeedMax = CameraBp[ch].ShutterSpeedMax;
                                            Camera[ch].ShutterSpeedMin = CameraBp[ch].ShutterSpeedMin;
                                        }
                                        else if (CameraBp[ch].FlickerCtrl == 1)
                                        {
                                            return rep.SetRespond(0, "The request data error!");
                                        }
                                    }
                                }
                            }

							if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
							{
								if (rep.FindMember(ndDefogMode, nValue, &DaylightParamobj))
								{
									Camera[ch].DefogMode = nValue;

									if (Camera[ch].DefogMode == 2)
									{
										if (rep.FindMember(ndDefogLevel, nValue, &DaylightParamobj))
										{
											Camera[ch].DefogStrength = nValue;
										}
									}
								}
							}
                        }

                        if ((eHdrType == SdkCp::WDR_E) && (Camera[ch].DwdrMode == 1) &&
                            ((Camera[ch].ShutterSpeed == 0 || Camera[ch].ShutterSpeed == 1 || Camera[ch].ShutterSpeed == 2)))
                        {
                            Camera[ch].ShutterSpeed = CameraBp[ch].FlickerCtrl ? 4 : 3;
                            MainThread::Instance()->SetExShutterSpeed(Camera[ch].ShutterSpeed);
                        }

                        if ((eHdrType == SdkCp::WDR_E) && (Camera[ch].DwdrMode == 1) &&
                            ((Camera[ch].ShutterSpeedMax == 0 || Camera[ch].ShutterSpeedMax == 1 || Camera[ch].ShutterSpeedMax == 2)))
                        {
                            Camera[ch].ShutterSpeedMax = CameraBp[ch].FlickerCtrl ? 4 : 3;
                        }

                         
                        if (cpstFuncSwitch->BlackWhiteColorEnable &&
                            ((cpstFuncSwitch->SupportFullColorMode == RS_TRUE && Camera[ch].ImageSetting != 0) ||
                             cpstFuncSwitch->SupportFullColorMode == RS_FALSE))
                        {
                             
                            if (!isnvrdev || (isnvrdev && issupportDayNightParamNVR))
                            {
                                const hl::json::Value &NightParamobj = rep.FindMember(ndNightParam, bFind, &objChannel);
                                if (bFind && NightParamobj.IsObject())
                                {
                                    if (rep.FindMember(ndCameraMode, nValue, &objChannel))
                                    {
                                        if (nValue == 0)
                                        {
                                            Camera[ch].CameraParamMode = 1;
                                            CameraNight[ch].CameraParamMode = 1;
                                        }
                                        else if (nValue == 1)
                                        {
                                            Camera[ch].CameraParamMode = 2;
                                            CameraNight[ch].CameraParamMode = 2;
                                        }
                                    }

                                    if(!bLpdEnhanceEnable[ch]  && !bfdEnhance[ch])
                                    {
                                        rep.FindMember(ndBackLight, nValue, &NightParamobj);

                                        if (nValue == 0)
                                        {
                                            CameraNight[ch].DwdrMode = 1;
                                            CameraNight[ch].HLCSwitch = 0;
                                            CameraNight[ch].BackLightSwitch = 0;

                                            if ((eHdrType == SdkCp::WDR_E) && (rep.FindMember(ndWDRLevel, nValue, &NightParamobj)))
                                            {
                                                CameraNight[ch].DwdrStrength = nValue;
                                            }
                                            else if (rep.FindMember(ndDWDRLevel, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].DwdrStrength = nValue;
                                            }
                                        }
                                        else if (cpstFuncSwitch->HLCEnable && nValue == 1)
                                        {
                                            CameraNight[ch].HLCSwitch = 1;
                                            CameraNight[ch].DwdrMode = 0;
                                            CameraNight[ch].BackLightSwitch = 0;

                                            if (rep.FindMember(ndHLCLevel, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].HLCStrength = nValue;
                                            }
                                        }
                                        else if (nValue == 2)
                                        {
                                            CameraNight[ch].BackLightSwitch = 1;
                                            CameraNight[ch].DwdrMode = 0;
                                            CameraNight[ch].HLCSwitch = 0;

                                            if (rep.FindMember(ndNewBackLightLevel, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].BackLightLevel = nValue;
                                                CameraNight[ch].BackLightLevelBp = nValue;
                                            }

                                            if (rep.FindMember(ndBackLightArea, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].BackLightZone = nValue;

                                                switch (CameraNight[ch].BackLightZone)
                                                {
                                                case 0: // TOP
                                                {
                                                    CameraNight[ch].BackLightMode = 2;
                                                    break;
                                                }
                                                case 1: // LEFT
                                                {
                                                    CameraNight[ch].BackLightMode = 4;
                                                    break;
                                                }
                                                case 2: // BUTTON
                                                {
                                                    CameraNight[ch].BackLightMode = 3;
                                                    break;
                                                }
                                                case 3: // RIGHT
                                                {
                                                    CameraNight[ch].BackLightMode = 5;
                                                    break;
                                                }
                                                case 4: // CENTRE AREA
                                                default:
                                                {
                                                    CameraNight[ch].BackLightMode = 6;
                                                    break;
                                                }
                                                }
                                            }
                                        }
                                        else
                                        {
                                            CameraNight[ch].BackLightSwitch = 0;
                                            CameraNight[ch].DwdrMode = 0;
                                            CameraNight[ch].HLCSwitch = 0;
                                        }
                                    }
                                    if (rep.FindMember(nd3DNoiseReduction, nValue, &NightParamobj))
                                    {
                                        CameraNight[ch].R3dnrMode = nValue;

                                        if (CameraNight[ch].R3dnrMode == 2)
                                        {
                                            if (rep.FindMember(nd3DNoiseLevel, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].R3dnrThreshTarget = nValue;
                                            }
                                        }
                                    }

                                    if (isShowAGC)
                                    {
                                        if (cpstFuncSwitch->AGCSliderEnable && (rep.FindMember(ndNewAGC, nValue, &NightParamobj)))
                                        {
                                            CameraNight[ch].GainControlMode = nValue;
                                            SET_BIT(&CameraNight[ch].NewParamUsedCheck, 1);
                                        }
                                        else if (rep.FindMember(ndAGC, nValue, &NightParamobj))
                                        {
                                            CameraNight[ch].GainControlMode = nValue;
                                            CLR_BIT(&CameraNight[ch].NewParamUsedCheck, 1);
                                        }
                                    }

                                    if (rep.FindMember(ndWhiteBalance, nValue, &NightParamobj))
                                    {
                                        CameraNight[ch].WBMode = nValue;

                                        if (CameraNight[ch].WBMode == 1)
                                        {
                                            if (rep.FindMember(ndWhiteBalanceRed, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].Rgain = nValue;
                                            }

                                            if (rep.FindMember(ndWhiteBalanceGreen, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].Ggain = nValue;
                                            }

                                            if (rep.FindMember(ndWhiteBalanceBlue, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].Bgain = nValue;
                                            }
                                        }
                                    }

                                    if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                                    {
                                        if (rep.FindMember(ndShutter, nValue, &NightParamobj))
                                        {
                                            CameraNight[ch].ShutterMode = nValue;
                                        }
                                    }

                                    if (!cpstFuncSwitch->SupportPIRIS)
                                    {
                                        if (rep.FindMember(ndTimeExposureNight, nValue, &NightParamobj))
                                        {
                                            if (CameraNight[ch].ShutterMode == 1 && nValue == 29)
                                            {
                                                if (CameraNight[ch].FlickerCtrl == 0) // 50hz 1/100
                                                    CameraNight[ch].ShutterSpeed = 7;
                                                else if (CameraNight[ch].FlickerCtrl == 1) // 60hz 1/120
                                                    CameraNight[ch].ShutterSpeed = 8;
                                                MainThread::Instance()->SetExNightShutterSpeed(CameraNight[ch].ShutterSpeed);
                                            }
                                            else
                                            {
                                                CameraNight[ch].ShutterSpeed = nValue;
                                                MainThread::Instance()->SetExNightShutterSpeed(CameraNight[ch].ShutterSpeed);
                                            }
                                        }
                                    }
                                    else
                                    {
                                        if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
                                        {
                                            if (cpstFuncSwitch->SupportPIRIS)
                                            {
                                                if (rep.FindMember(ndIrisMax, nValue, &NightParamobj))
                                                {
                                                    CameraNight[ch].IrisMax = nValue;
                                                }

                                                if (rep.FindMember(ndIrisMin, nValue, &NightParamobj))
                                                {
                                                    CameraNight[ch].IrisMin = nValue;
                                                }

                                                if (rep.FindMember(ndIris, nValue, &NightParamobj))
                                                {
                                                    CameraNight[ch].IrisValue = nValue;
                                                }

                                                if (CameraNight[ch].IrisMax <= CameraNight[ch].IrisMin)
                                                {
                                                    return rep.SetRespond(0, "The request data error!");
                                                }
                                            }

                                            if (rep.FindMember(ndTimeExposure_Max, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].ShutterSpeedMax = nValue;
                                            }

                                            if (rep.FindMember(ndTimeExposure_Min, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].ShutterSpeedMin = nValue;
                                            }

                                            if (rep.FindMember(ndTimeExposureNight, nValue, &NightParamobj))
                                            {
                                                CameraNight[ch].ShutterSpeed = nValue;
                                            }

                                            if (CameraNight[ch].ShutterSpeedMax >= CameraNight[ch].ShutterSpeedMin)
                                            {
                                                if (CameraNightBp[ch].FlickerCtrl == 0)
                                                {
                                                    return rep.SetRespond(0, "The request data error!");
                                                }
                                                else if (CameraNightBp[ch].FlickerCtrl == 1)
                                                {
                                                    CameraNight[ch].ShutterSpeedMax = CameraNightBp[ch].ShutterSpeedMax;
                                                    CameraNight[ch].ShutterSpeedMin = CameraNightBp[ch].ShutterSpeedMin;
                                                }
                                            }
                                        }
                                    }

									if(!bLpdEnhanceEnable[ch] && !bfdEnhance[ch])
									{
										if (rep.FindMember(ndDefogMode, nValue, &NightParamobj))
										{
											CameraNight[ch].DefogMode = nValue;

											if (CameraNight[ch].DefogMode == 2)
											{
												if (rep.FindMember(ndDefogLevel, nValue, &NightParamobj))
												{
													CameraNight[ch].DefogStrength = nValue;
												}
											}
										}
									}

                                     
                                    if ((eHdrType == SdkCp::WDR_E) && (CameraNight[ch].DwdrMode == 1) &&
                                        ((CameraNight[ch].ShutterSpeed == 0 || CameraNight[ch].ShutterSpeed == 1 || CameraNight[ch].ShutterSpeed == 2)))
                                    {
                                        CameraNight[ch].ShutterSpeed = CameraNightBp[ch].FlickerCtrl ? 4 : 3;
                                        MainThread::Instance()->SetExNightShutterSpeed(CameraNight[ch].ShutterSpeed);
                                    }

                                    if ((eHdrType == SdkCp::WDR_E) && (CameraNight[ch].DwdrMode == 1) &&
                                        ((CameraNight[ch].ShutterSpeedMax == 0 || CameraNight[ch].ShutterSpeedMax == 1 || CameraNight[ch].ShutterSpeedMax == 2)))
                                    {
                                        CameraNight[ch].ShutterSpeedMax = CameraNightBp[ch].FlickerCtrl ? 4 : 3;
                                    }
                                }
                            }
                            else
                            {
                                rs_memcpy_s(CameraNight, sizeof(CameraNight), Camera, sizeof(Camera));
                            }
                        }
                    }

                    if (rep.HasInValidMember())
                    {
                        optlog.SetOpResult(RE_PARA_CHECK_ERROR);
                        return rep.SetRespond(0, "The request data error!");
                    }

                    if (cpstFuncSwitch->SupportFullColorMode)
                    {
                        if ((Camera[ch].ImageSetting == 0 || Camera[ch].ImageSetting == 1 || Camera[ch].ImageSetting == 3) &&
                            (Camera[ch].DwdrMode == 1) &&
                            ((Camera[ch].WhiteLight == 1) || (Camera[ch].WhiteLight == 2)))
                        {
                            RS_BOOL Changeflag = RS_FALSE;
                             
                            if (Camera[ch].WhiteLight != CameraBp[ch].WhiteLight)
                            {
                                Camera[ch].BackLightSwitch = 0;
                                Camera[ch].DwdrMode = 0;
                                Camera[ch].HLCSwitch = 0;
                                Camera[ch].BackLightMode = 0;
                                Changeflag = RS_TRUE;
                            }

                             
                            if ((Camera[ch].DwdrMode != CameraBp[ch].DwdrMode) && Changeflag != RS_TRUE)
                            {
                                Camera[ch].WhiteLight = 0;
                            }
                        }
                    }

#if (defined(_SDK_SC339G_128M_) || defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC369G_128M_) || defined(__PLATFORM_NT9852X__)) && \
    !defined(NOT_SUPPORT_LPD_ENHANCE) 
                    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_LPD))
                    {
                        IpcSysJsonPara::LPDParam_t pstLPDParam[MAX_CHN_NUM], pstLPDParamBp[MAX_CHN_NUM];
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, pstLPDParam);
                        rs_memcpy_s(pstLPDParamBp, sizeof(pstLPDParamBp), pstLPDParam, sizeof(pstLPDParam));

                        if (((Camera[ch].ShutterMode != CameraBp[ch].ShutterMode) ||
                             (Camera[ch].ShutterSpeed != CameraBp[ch].ShutterSpeed) ||
                             (CameraNight[ch].ShutterMode != CameraNightBp[ch].ShutterMode) ||
                             (CameraNight[ch].ShutterSpeed != CameraNightBp[ch].ShutterSpeed) ||
                             (Camera[ch].DwdrMode || Camera[ch].HLCSwitch || Camera[ch].BackLightSwitch) ||
                             (CameraNight[ch].DwdrMode || CameraNight[ch].HLCSwitch || CameraNight[ch].BackLightSwitch)) &&
                            pstLPDParam[ch].ChnSwitch && bLpdEnhanceEnable[ch])
                        {
                            mapMutualParam[ch] |= 1 << 25;
                        }

                        
                        if (mapMutualParam.size())
                        {
                            pstLPDParam[ch].LPDEnhance = false;
                            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, pstLPDParam, u32ChnParamBit, false);
							std::string tmp = "Event/SettingConfig/Get&&LicensePlate";
				 			vesubsUrl.push_back(tmp);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, pstLPDParamBp, pstLPDParam, u32ChnParamBit);
                        }
                    }
#endif

                #if !defined(__PLATFORM_NT9852X__)
                    IpcSysJsonPara::PDFDCCParam_t pstFDParam[MAX_CHN_NUM], pstFDParamBp[MAX_CHN_NUM];
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, pstFDParam);
                    rs_memcpy_s(pstFDParamBp, sizeof(pstFDParamBp), pstFDParam, sizeof(pstFDParam));
                    if ((Camera[ch].DwdrMode || CameraNight[ch].DwdrMode) && (pstFDParam[ch].ChnSwitch && pstFDParam[ch].FaceEnhance))
                    {
                        pstFDParam[ch].FaceEnhance = false;
                        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, pstFDParam, u32ChnParamBit, false);
						std::vector<std::string> vesubsUrl;	
						vesubsUrl.push_back("Event/SettingConfig/Get&&FaceDetection");
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, pstFDParamBp, pstFDParam, u32ChnParamBit);
                    }
                #endif
					ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vesubsUrl);

					
					if( (Camera[ch].DwdrMode != CameraBp[ch].DwdrMode) && (Camera[ch].DwdrMode == RS_TRUE && Camera[ch].DefogMode != 0))
					{
						mapMutualParam[ch] |= (1 << 20);
					}
					else if((Camera[ch].DefogMode != CameraBp[ch].DefogMode) && (Camera[ch].DwdrMode == RS_TRUE && Camera[ch].DefogMode != 0))
					{
						mapMutualParam[ch] |= (1 << 21);
					}
	
					if (mapMutualParam.size())
					{
						return rep.SetRespondForMutualFunc(ndChannel, 0, "Illegal Operation, aganist the intelligent mutual exclusion !", "part_failed", "illegal_operation", mapMutualParam, false, 400);
					}
                }
                else
                {
                    return rep.SetRespond(0, "The request data error!");
                }
            }

#ifdef _SUPPORT_THERMAL_
            IpcSysJsonPara::ThermalCameraParam_t stTempCamera{}, stTempCameraBp{};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, stTempCamera);
            rs_memcpy_s(&stTempCameraBp, sizeof(stTempCameraBp), &stTempCamera, sizeof(stTempCamera));

            IpcSysJsonPara::ColorParam_t ColorParam[MAX_CHN_NUM], ColorParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam);
            rs_memcpy_s(ColorParamBp, sizeof(ColorParamBp), ColorParam, sizeof(ColorParam));

            unsigned int u32ThermalChnBit = 0;

            for (int ch = MAX_OPTICAL_CHN_NUM; ch < u8MaxChnNum; ch++)
            {
                httpoptlog::WebEventOptLog optlog(NET_CLT_CAMERASET, atoi(user_name.c_str()), remoteip);
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, ch);
                        SET_BIT_UNINT(&u32ThermalChnBit, ch);

                        if (rep.FindMember(ndVerticalMirror, nValue, &objChannel))
                        {
                            Camera[ch].Flip = nValue;
                        }
                        if (rep.FindMember(ndHorizontalMirror, nValue, &objChannel))
                        {
                            Camera[ch].Mirror = nValue;
                        }

                        RS_U8 CorridorMode = 0, AngleRotationMode = 0;

                        if (CHK_BIT(&u8SupportCorridorChnBit, ch) && (rep.FindMember(ndCorridorMode, nValue, &objChannel)))
                        {
                            CorridorMode = nValue;
                        }

                        if (rep.FindMember(ndAngleRotationMode, nValue, &objChannel))
                        {
                            AngleRotationMode = nValue;
                        }

                        if (CorridorMode == 1 && AngleRotationMode == 0)
                        {
                            Camera[ch].Rotate = 1;
                        }
                        else if (CorridorMode == 1 && AngleRotationMode == 1)
                        {
                            Camera[ch].Rotate = 3;
                        }
                        else if (CorridorMode == 0 && AngleRotationMode == 1)
                        {
                            Camera[ch].Rotate = 2;
                        }
                        else
                        {
                            Camera[ch].Rotate = 0;
                        }

                        if (rep.FindMember(nd2DNoisePercentLevel, nValue, &objChannel))
                        {
                            stTempCamera.R2dNoiseReduction = (RS_U8)nValue;
                        }
                        if (rep.FindMember(nd3DNoisePercentLevel, nValue, &objChannel))
                        {
                            stTempCamera.R3dNoiseReduction = (RS_U8)nValue;
                        }
                        if (rep.FindMember(ndDetaileLevel, nValue, &objChannel))
                        {
                            stTempCamera.DetailEnhancement = (RS_U8)nValue;
                        }
                        if (rep.FindMember(ndEnhanceArea, nValue, &objChannel))
                        {
                            stTempCamera.EnhanceRegional = (RS_U8)nValue;
                        }

                        const hl::json::Value &zoneInfo = rep.FindMember(ndZoneInfo, bFind, &objChannel);
                        if (bFind && zoneInfo.IsArray())
                        {
                            const hl::json::Value &zoneItem = zoneInfo[0];
                            if (rep.FindMember(ndZoneNo, nValue, &zoneItem))
                            {
                                const hl::json::Value &rectInfo = rep.FindMember(ndRect, bFind, &zoneItem);
                                if (bFind && rectInfo.IsObject())
                                {
                                    Rect_t stRect = {0};
                                    if (rep.FindMember(ndLeft, nValue, &rectInfo))
                                        stRect.X = nValue;
                                    if (rep.FindMember(ndTop, nValue, &rectInfo))
                                        stRect.Y = nValue;
                                    if (rep.FindMember(ndWidth, nValue, &rectInfo))
                                        stRect.Width = nValue;
                                    if (rep.FindMember(ndHeight, nValue, &rectInfo))
                                        stRect.Height = nValue;
                                    if ((stRect.X + stRect.Width > 704) || (stRect.Y + stRect.Height > 576))
                                        return rep.SetRespond(0, "The request rectangle data error!");

                                    ExchangleRect(ch, stRect, stTempCamera.CustomEnhanceRect, RS_FALSE, RS_TRUE);
                                }
                            }
                        }

                        if (rep.FindMember(ndPalette, nValue, &objChannel))
                        {
                            ColorParam[ch].Palette = (RS_U8)nValue;
                        }

                        if (rep.FindMember(ndFusion, nValue, &objChannel))
                        {
                            stTempCamera.Fusiontype = (RS_U8)nValue;
                            if (rep.FindMember(ndImageFusion, nValue, &objChannel))
                            {
                                stTempCamera.ImageFusionRatio = (RS_U8)nValue;
                            }
                            if (rep.FindMember(ndEdgeFusion, nValue, &objChannel))
                            {
                                stTempCamera.EdgeFusionRatio = (RS_U8)nValue;
                            }
                            if (rep.FindMember(ndHorizontalTrim, nValue, &objChannel))
                            {
                                stTempCamera.HorizontalTrim = nValue;
                            }
                            if (rep.FindMember(ndVerticaTrim, nValue, &objChannel))
                            {
                                stTempCamera.VerticalTrim = nValue;
                            }
                            if (rep.FindMember(ndFusionDistance, dValue, &objChannel))
                            {
                                stTempCamera.FusionDistance = (int)(dValue * 100);
                            }
                        }
                    }

                    if (rep.HasInValidMember())
                    {
                        optlog.SetOpResult(RE_PARA_CHECK_ERROR);
                        return rep.SetRespond(0, "The request data error!");
                    }

                    rep.SetRespond(1);
                }
                else
                {
                    return rep.SetRespond(0, "The request data error!");
                }
            }

            if (memcmp(ColorParam, ColorParamBp, sizeof(ColorParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, u32ThermalChnBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp, ColorParam, u32ThermalChnBit);
            }

            if (memcmp(&stTempCamera, &stTempCameraBp, sizeof(stTempCamera)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, stTempCamera, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, &stTempCameraBp, &stTempCamera);
            }
#endif

            if (memcmp(PreviewCtrl, PreviewCtrlBp, sizeof(PreviewCtrl)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrl, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrlBp, PreviewCtrl, u32ChnParamBit);
            }

            if (memcmp(stFloodLightParam, stFloodLightParamBp, sizeof(stFloodLightParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParamBp, stFloodLightParam, u32ChnParamBit);
                
                if ((pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ||
                    (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ||
                    (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag))
                {
                    LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_MAX); 
                }
            }

            
            
#ifdef _SUPPORT_THERMAL_
            int s32ChangeChn = 0;
            for (int s32Chn = 0; s32Chn < u8MaxChnNum; s32Chn++)
            {
                if ((Camera[s32Chn].Mirror != CameraBp[s32Chn].Mirror) ||
                    (Camera[s32Chn].Flip != CameraBp[s32Chn].Flip) ||
                    (Camera[s32Chn].Rotate != CameraBp[s32Chn].Rotate))
                {
                    s32ChangeChn = s32Chn;
                    break;
                }
            }

            for (int s32Chn = 0; s32Chn < u8MaxChnNum; s32Chn++)
            {
                if (s32Chn != s32ChangeChn)
                {
                    Camera[s32Chn].Mirror = Camera[s32ChangeChn].Mirror;
                    Camera[s32Chn].Flip = Camera[s32ChangeChn].Flip;
                    Camera[s32Chn].Rotate = Camera[s32ChangeChn].Rotate;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }
            }
#endif

            if (memcmp(Camera, CameraBp, sizeof(Camera)))
            {
	        	if(ApiSessionManage::instanc()->getImageoperation())
	        	{
	        		return rep.SetRespond(0, "Image params are configing!!!", "data_saving_busy");
	        	}

                ApiSessionManage::instanc()->setImageoperation(true);

                MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, CameraBp, Camera, u32ChnParamBit);

                for (int s32Chn = 0; s32Chn < u8MaxChnNum; s32Chn++)
                {
                    if (CHK_BIT_UNINT(&u32ChnParamBit, s32Chn))
                    {
                        std::vector<std::string> vesubsUrl;

                        
#ifdef _SUPPORT_THERMAL_
                        if ((Camera[s32Chn].Mirror != CameraBp[s32Chn].Mirror) ||
                            (Camera[s32Chn].Flip != CameraBp[s32Chn].Flip) ||
                            (Camera[s32Chn].Rotate != CameraBp[s32Chn].Rotate))
                        {
                            auto iter_supApi = ApiSessionManage::instanc()->m_mSupportSubscribeApi.find(mini_http::AST_ImageCtrl);
                            if (iter_supApi != ApiSessionManage::instanc()->m_mSupportSubscribeApi.end())
                            {
                                std::string subsUrl = iter_supApi->second + "Get";
                                if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                                {
                                    vesubsUrl.push_back(subsUrl);
                                }
                            }
                        }
#endif

                        if ((CameraBp[s32Chn].Rotate % 2) != (Camera[s32Chn].Rotate % 2) || \
                        ((ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX307_2M || \
                            ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC4210 || \
                            ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC200AI || \
                            ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX274 || \
                            ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC2330) && \
                            (CameraBp[s32Chn].DwdrMode != Camera[s32Chn].DwdrMode)))
                        {
                            mini_http::API_SETTING_TYPE_E pgTypeArr[] = {mini_http::AST_MainStreamConfig,
                                                                         mini_http::AST_SubStreamConfig,
                                                                         mini_http::AST_MobileStreamConfig};
                            for (int i = 0; i < 3; i++)
                            {
                                auto iter_supApi = ApiSessionManage::instanc()->m_mSupportSubscribeApi.find(pgTypeArr[i]);
                                if (iter_supApi != ApiSessionManage::instanc()->m_mSupportSubscribeApi.end())
                                {
                                    std::string subsUrl = iter_supApi->second + "Get";
									std::string RangeUrl = iter_supApi->second + "Range";
                                    if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                                    {
                                        vesubsUrl.push_back(subsUrl);
										vesubsUrl.push_back(RangeUrl);
                                    }
                                }
                            }
                        }

                        if (Camera[s32Chn].ImageSetting != CameraBp[s32Chn].ImageSetting)
                        {
                            std::string subsUrl = "AlarmConfig/Deterrence/Get";
                            if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                            {
                                vesubsUrl.push_back(subsUrl);
                            }
                        }

                        /*
                            MTK 33x              320*240  ,sdk   90        4   divp     1920*1080 -》320*240
                            369g/379g   
                            AX620   
                            52x     （525/528/529）
                            56x          
                            529 + 415         ；    vpe        8  3840*2160 -》320*240
                        */
                    #ifdef __PLATFORM_MTK_SSC339G__
                        if ((CameraBp[s32Chn].Rotate % 2) != (Camera[s32Chn].Rotate % 2) && (Camera[s32Chn].Rotate != CameraBp[s32Chn].Rotate))
                    #elif _SDK_NT98529_  
                        if ((CameraBp[s32Chn].Rotate % 2) != (Camera[s32Chn].Rotate % 2) && (Camera[s32Chn].Rotate != CameraBp[s32Chn].Rotate) && cpstFuncSwitch->CGJFlag)
                    #endif  
                        {
                            std::string subsUrl = "Snapshot/Range";
                            if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                            {
                                vesubsUrl.push_back(subsUrl);
                            }
                        }
                    
                        ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vesubsUrl);
                    }
                }
            }

            if (cpstFuncSwitch->BlackWhiteColorEnable && memcmp(CameraNight, CameraNightBp, sizeof(CameraNight)))
            {
                MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, CameraNightBp, CameraNight, u32ChnParamBit);
            }

            rep.SetRespond(1);
        }
        else if (type == ACTION_DEFAULT)
        {
            IpcSysJsonPara::CameraParam_t Camera[MAX_CHN_NUM], CameraBp[MAX_CHN_NUM];
            IpcSysJsonPara::CameraParam_t CameraNight[MAX_CHN_NUM], CameraNightBp[MAX_CHN_NUM];
            IpcSysJsonPara::PreviewCtrl_t PreviewCtrl[MAX_CHN_NUM], PreviewCtrlBp[MAX_CHN_NUM];
            IpcSysJsonPara::ColorParam_t ColorParam[MAX_CHN_NUM], ColorParamBp[MAX_CHN_NUM];
            IpcSysJsonPara::ThermalCameraParam_t TempCamera, TempCameraBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, CameraBp); 
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, CameraNightBp);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrlBp);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, TempCameraBp);
            #if !defined(__PLATFORM_NT9852X__)
            IpcSysJsonPara::PDFDCCParam_t stFDParam[MAX_CHN_NUM], stFDParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam);
            rs_memcpy_s(stFDParamBp, sizeof(stFDParamBp), stFDParam, sizeof(stFDParam));
            #endif

            std::vector<int> vcReqChs;
            queryReceiveChannels(type, rep, ndChannel, vcReqChs);
            unsigned int u32ChnParamBit = 0;
            bool CFCflag = false, CNFCflag = false;

            for (int ch = 0; ch < u8MaxChnNum; ch++)
            {
                if (ch < (int)vcReqChs.size() && vcReqChs[ch] != -1)
                {
                    SET_BIT_UNINT(&u32ChnParamBit, ch);

                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, ch);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Camera); 
                    if (Camera[ch].FlickerCtrl != CameraBp[ch].FlickerCtrl)
                    {
                        Camera[ch].FlickerCtrl = CameraBp[ch].FlickerCtrl; 
                        CFCflag = true;
                    }

#ifdef _SUPPORT_THERMAL_
                    for (int s32Chn = 0; s32Chn < u8MaxChnNum; s32Chn++)
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);

                        Camera[s32Chn].Mirror = Camera[ch].Mirror;
                        Camera[s32Chn].Flip = Camera[ch].Flip;
                        Camera[s32Chn].Rotate = Camera[ch].Rotate;
                    }

                    if (ch == 1)
                    {
                        ColorParam[1].Palette = 0;
                        //pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, ch);
                        pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA);
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, TempCamera); 

                        if (memcmp(&TempCamera, &TempCameraBp, sizeof(TempCamera)))
                        {
                            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, TempCamera, true);
                            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, &TempCameraBp, &TempCamera);
                        }
                    }
#endif

                    if (cpstFuncSwitch->SupportFullColorMode)
                    {
                        PreviewCtrl[ch].FloodLightValue = 100;
                        PreviewCtrl[ch].SupplementLightValue = 50;
                        PreviewCtrl[ch].SupplementLightValue2 = 50;
                    }

                    
                    std::vector<unsigned int> DefaultScheduleVec;
                    pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_IMAGE, DefaultScheduleVec);
                    pIpcJParmManage().DefaultScheduleParameter(DefaultScheduleVec, ch);

                    if (cpstFuncSwitch->BlackWhiteColorEnable)
                    {
                        pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, ch);
                        if (CameraNight[ch].FlickerCtrl != CameraNightBp[ch].FlickerCtrl)
                        {
                            CameraNight[ch].FlickerCtrl = CameraNightBp[ch].FlickerCtrl; 
                            CNFCflag = true;
                        }
                    }

                    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_LPD))
                    {
                        if (stLPDParam[ch].LPDEnhance && stLPDParam[ch].ChnSwitch)
                        {
                            stLPDParam[ch].LPDEnhance = false;
                        }
                    }

                    #if !defined(__PLATFORM_NT9852X__)
                    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_DLFD))
                    {
                        if (stFDParam[ch].FaceEnhance && stFDParam[ch].ChnSwitch)
                        {
                            stFDParam[ch].FaceEnhance = false;
                        }
                    }
                    #endif
					
                }
            }

            if (memcmp(ColorParam, ColorParamBp, sizeof(ColorParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp, ColorParam, u32ChnParamBit);
            }

            if (memcmp(PreviewCtrl, PreviewCtrlBp, sizeof(PreviewCtrl)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrl, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrlBp, PreviewCtrl, u32ChnParamBit);
            }

            if (memcmp(Camera, CameraBp, sizeof(Camera)) || CFCflag)
            {
                MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, CameraBp, Camera, u32ChnParamBit);
                
                std::vector<std::string> vesubsUrl;
                for (int s32Chn = 0; s32Chn < u8MaxChnNum; s32Chn++)
                {
                    if (CHK_BIT_UNINT(&u32ChnParamBit, s32Chn))
                    {
                        std::vector<std::string> vesubsUrl;

                        
#ifdef _SUPPORT_THERMAL_
                        if ((Camera[s32Chn].Mirror != CameraBp[s32Chn].Mirror) ||
                            (Camera[s32Chn].Flip != CameraBp[s32Chn].Flip) ||
                            (Camera[s32Chn].Rotate != CameraBp[s32Chn].Rotate))
                        {
                            auto iter_supApi = ApiSessionManage::instanc()->m_mSupportSubscribeApi.find(mini_http::AST_ImageCtrl);
                            if (iter_supApi != ApiSessionManage::instanc()->m_mSupportSubscribeApi.end())
                            {
                                std::string subsUrl = iter_supApi->second + "Get";
                                if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                                {
                                    vesubsUrl.push_back(subsUrl);
                                }
                            }
                        }
#endif

                        if ((CameraBp[s32Chn].Rotate % 2) != (Camera[s32Chn].Rotate % 2) || \
                        ((ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX307_2M || \
                            ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC4210 || \
                            ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC200AI || \
                            ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX274 || \
                            ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC2330) && \
                            (CameraBp[s32Chn].DwdrMode != Camera[s32Chn].DwdrMode)))
                        {
                            mini_http::API_SETTING_TYPE_E pgTypeArr[] = {mini_http::AST_MainStreamConfig,
                                                                         mini_http::AST_SubStreamConfig,
                                                                         mini_http::AST_MobileStreamConfig};
                            for (int i = 0; i < 3; i++)
                            {
                                auto iter_supApi = ApiSessionManage::instanc()->m_mSupportSubscribeApi.find(pgTypeArr[i]);
                                if (iter_supApi != ApiSessionManage::instanc()->m_mSupportSubscribeApi.end())
                                {
                                    std::string subsUrl = iter_supApi->second + "Get";
									std::string RangeUrl = iter_supApi->second + "Range";
                                    if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                                    {
                                        vesubsUrl.push_back(subsUrl);
										vesubsUrl.push_back(RangeUrl);
                                    }
                                }
                            }
                        }

                        if (Camera[s32Chn].ImageSetting != CameraBp[s32Chn].ImageSetting)
                        {
                            std::string subsUrl = "AlarmConfig/Deterrence/Get";
                            if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                            {
                                vesubsUrl.push_back(subsUrl);
                            }
                        }

						if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD))
						{
	                        if (memcmp(stLPDParam, stLPDParamBp, sizeof(stLPDParam)))
	                        {
	                            std::string subsUrl = "Event/SettingConfig/Get&&LicensePlate";
	                            if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
	                            {
	                                vesubsUrl.push_back(subsUrl);
	                            }
	                        }
						}
						
                    #if !defined(__PLATFORM_NT9852X__)
                        if (memcmp(stFDParam, stFDParamBp, sizeof(stFDParam)))
                        {
                            std::string subsUrl = "Event/SettingConfig/Get&&FaceDetection";
                            if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                            {
                                vesubsUrl.push_back(subsUrl);
                            }
                        }
                    #endif

						ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vesubsUrl);

                    }
                }
            }

			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
			{
				if (memcmp(stLPDParam, stLPDParamBp, sizeof(stLPDParam)))
				{
					
				   	SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam, u32ChnParamBit, true);
				   	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParamBp, stLPDParam, u32ChnParamBit);
				}
			}
			
        #if !defined(__PLATFORM_NT9852X__)
            if (memcmp(stFDParam, stFDParamBp, sizeof(stFDParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, stFDParamBp, stFDParam, u32ChnParamBit);
            }
        #endif

            if (cpstFuncSwitch->BlackWhiteColorEnable && (memcmp(CameraNight, CameraNightBp, sizeof(CameraNight)) || CNFCflag))
            {
                MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, CameraNightBp, CameraNight, u32ChnParamBit);
            }

            rep.SetRespond(1);
        }
    }

    void action_rangeImageControlConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_ImageCtrl);
    }

    void action_getImageControlConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_ImageCtrl);
    }

    void action_setImageControlConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_ImageCtrl);
    }

    void action_defaulImageControlConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_DEFAULT, AST_ImageCtrl);
    }

#ifdef _SUPPORT_THERMAL_
    void action_infraredCorrControlConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (!UserManage::checkAdminUser(user_name.c_str()))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<string, 2> ndInfraredCorrType("infrared_corr_type", list_of("BackgroundCorr")("ShutterCorr"), false, 0);

        int nValue = 0;
        if (!rep.FindMember(ndInfraredCorrType, nValue))
        {
            return rep.SetRespond(0, "The request data invalid");
        }

        if (nValue == 0)
        {
            ThermalManage::Instance()->BackdropCorrection();
        }
        else if (nValue == 1)
        {
            ThermalManage::Instance()->ShutterCorrection();
        }
        else
        {
            return rep.SetRespond(0, "The request data invalid");
        }

        return rep.SetRespond(1);
    }

    void action_callInfraredCorrControlConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_InfraredCorr);
    }
#endif

    void action_colorConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        bool writelog = (type == ACTION_SET) ? true : false;
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, writelog);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type || ACTION_DEFAULT == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);

        string Transfer;
        int nValue = 0;
        unsigned int u32ChnParamBit = 0;
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);
        ApiRangeNode<int> ndHue("hue", 0, 255);
        ApiRangeNode<int> ndBrightness("bright", 0, 255);
        ApiRangeNode<int> ndContrast("contrast", 0, 255);
        ApiRangeNode<int> ndSaturation("saturation", 0, 255);
        ApiRangeNode<int> ndSharpness("sharpness", 0, 255);
        ApiNode<bool> ndSupportDefault("support_default");
#ifdef _SUPPORT_THERMAL_
        ApiFixedNode<string, 1> ndSupporthermal("text", list_of("Thermal"), false, 0);
        ApiFixedNode<string, 29> ndPalette("palette", list_of("White Hot")("Black Hot")("Rainbow")("Ice Fire")("Red Hot")("Green Hot")("Fusion 1")("Fusion 2")("Hot Iron 1")("Hot Iron 2")("Puce")("Color 1")("Color 2")("Rain")("Dark Blue"), false, 0);
        ApiFixedNode<string, 5> ndRuleboxFontColor("rulebox_font_color", list_of("White")("Black")("Red")("Green")("Blue"), false, 0);
#endif

        if (type == ACTION_RANGE)
        {
            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetDoc())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddMember(ndChannel, ch, &channelItem);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);
                rep.AddItemsMemberRange(ndSupportDefault, &channelItem);
                rep.AddItemsMemberRange(ndBrightness, &channelItem, "Brightness", "", AutoReply::MODE_R);
                rep.AddItemsMemberRange(ndContrast, &channelItem);
#ifdef _SUPPORT_THERMAL_
                if (ch == 1)
                {
                    rep.AddItemsMemberRange(ndPalette, &channelItem);
                    rep.AddItemsMemberRange(ndRuleboxFontColor, &channelItem);
                }
                else
#endif
                {
                    rep.AddItemsMemberRange(ndHue, &channelItem);
                    rep.AddItemsMemberRange(ndSaturation, &channelItem);
                    rep.AddItemsMemberRange(ndSharpness, &channelItem);
                }
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::ColorParam_t *pColorParam = NULL;
            GetStructPtrM(pColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);
            const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
            GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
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
                rep.AddMember(ndStatus, 1, &objChannel);
                rep.AddMember(ndBrightness, (unsigned int)pColorParam[ch].Bright, &objChannel);
                rep.AddMember(ndContrast, (unsigned int)pColorParam[ch].Contrast, &objChannel);
                rep.AddMember(ndSupportDefault, RS_TRUE, &objChannel);
#ifdef _SUPPORT_THERMAL_
                if (ch == 1)
                {
                    rep.AddMember(ndSupporthermal, 0, &objChannel);
                    rep.AddMember(ndPalette, (unsigned int)pColorParam[ch].Palette, &objChannel);
                    rep.AddMember(ndRuleboxFontColor, (unsigned int)pstMeasureParam->DisaplyColor, &objChannel);
                }
                else
#endif
                {
                    rep.AddMember(ndHue, (unsigned int)pColorParam[ch].Hue, &objChannel);
                    rep.AddMember(ndSaturation, (unsigned int)pColorParam[ch].Saturation, &objChannel);
                    rep.AddMember(ndSharpness, (unsigned int)pColorParam[ch].Sharpness, &objChannel);
                }

                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::ColorParam_t ColorParam[MAX_CHN_NUM], ColorParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam);
            rs_memcpy_s(ColorParamBp, sizeof(ColorParamBp), ColorParam, sizeof(ColorParam));

            IpcSysJsonPara::MeasureParam_t stMeasureParam, stMeasureParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam);
            rs_memcpy_s(&stMeasureParamBp, sizeof(stMeasureParamBp), &stMeasureParam, sizeof(stMeasureParam));

            httpoptlog::WebEventOptLog optlog(NET_CLT_CLRSET, atoi(user_name.c_str()), remoteip);

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                bool bFind = false;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    SET_BIT_UNINT(&u32ChnParamBit, ch);
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);

                    if (rep.FindMember(ndBrightness, nValue, &objChannel))
                    {
                        ColorParam[ch].Bright = (RS_U8)nValue;
                    }
                    if (rep.FindMember(ndContrast, nValue, &objChannel))
                    {
                        ColorParam[ch].Contrast = (RS_U8)nValue;
                    }

#ifdef _SUPPORT_THERMAL_
                    if (ch == 1)
                    {
                        if (rep.FindMember(ndPalette, nValue, &objChannel))
                        {
                            ColorParam[1].Palette = (RS_U8)nValue;
                        }
                        if (rep.FindMember(ndRuleboxFontColor, nValue, &objChannel))
                        {
                            stMeasureParam.DisaplyColor = (RS_U8)nValue;
                        }
                    }
                    else
#endif
                    {
                        if (rep.FindMember(ndHue, nValue, &objChannel))
                        {
                            ColorParam[ch].Hue = (RS_U8)nValue;
                        }

                        if (rep.FindMember(ndSaturation, nValue, &objChannel))
                        {
                            ColorParam[ch].Saturation = (RS_U8)nValue;
                        }

                        if (rep.FindMember(ndSharpness, nValue, &objChannel))
                        {
                            ColorParam[ch].Sharpness = (RS_U8)nValue;
                        }
                    }
                }
            }

            if (memcmp(ColorParam, ColorParamBp, sizeof(ColorParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp, ColorParam, u32ChnParamBit);
            }

            if (memcmp(&stMeasureParam, &stMeasureParamBp, sizeof(stMeasureParam)))
            {

                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MEASURE, &stMeasureParamBp, &stMeasureParam);
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }

            rep.SetRespond(1);
        }
        else if (type == ACTION_DEFAULT)
        {
            IpcSysJsonPara::ColorParam_t ColorParam[MAX_CHN_NUM], ColorParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp);

            IpcSysJsonPara::MeasureParam_t stMeasureParam, stMeasureParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam);
            rs_memcpy_s(&stMeasureParamBp, sizeof(stMeasureParamBp), &stMeasureParam, sizeof(stMeasureParam));

            std::vector<int> vcReqChs;
            queryReceiveChannels(type, rep, ndChannel, vcReqChs);

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                if (ch < (int)vcReqChs.size() && vcReqChs[ch] != -1)
                {
                    SET_BIT_UNINT(&u32ChnParamBit, ch);

                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_COLOR, ch);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam);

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
                    rep.AddMember(ndStatus, 1, &objChannel);
                    rep.AddMember(ndBrightness, (unsigned int)ColorParam[ch].Bright, &objChannel);
                    rep.AddMember(ndContrast, (unsigned int)ColorParam[ch].Contrast, &objChannel);
                    rep.AddMember(ndSupportDefault, RS_TRUE, &objChannel);

#ifdef _SUPPORT_THERMAL_
                    if (ch == 1)
                    {
                        rep.AddMember(ndPalette, (unsigned int)ColorParam[1].Palette, &objChannel);
						stMeasureParam.DisaplyColor = 0;
                        rep.AddMember(ndRuleboxFontColor, (unsigned int)stMeasureParam.DisaplyColor, &objChannel);                      
                    }
                    else
#endif
                    {
                        rep.AddMember(ndHue, (unsigned int)ColorParam[ch].Hue, &objChannel);
                        rep.AddMember(ndSaturation, (unsigned int)ColorParam[ch].Saturation, &objChannel);
                        rep.AddMember(ndSharpness, (unsigned int)ColorParam[ch].Sharpness, &objChannel);
                    }

                    rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
                }
            }

            if (memcmp(ColorParam, ColorParamBp, sizeof(ColorParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp, ColorParam, u32ChnParamBit);
            }

            if (memcmp(&stMeasureParam, &stMeasureParamBp, sizeof(stMeasureParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MEASURE, &stMeasureParamBp, &stMeasureParam);
            }

            rep.SetRespond(1);
        }
    }

    void action_rangeColorConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_PICTURE_COLOR);
    }

    void action_getColorConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_PICTURE_COLOR);
    }

    void action_setColorConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_PICTURE_COLOR);
    }

    void action_defaultColorConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_DEFAULT, AST_PICTURE_COLOR);
    }

#ifdef __RS_DOME__
    void action_ptzVideoCoverConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);
        if (!rep.IsValid(user_name))
            return;

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);
        ApiNode<bool> ndPrivacyZoneEn("privacy_zone_enable");
        ApiArrayNode ndZoneInfo("zone_info", 0, MAX_COVER_NUM);
        ApiObjectNode ndZoneInfoItem("");
        ApiNode<bool> ndZoneEn("zone_enable");
        ApiObjectNode ndobjrectItem("");
        ApiObjectNode ndRect("rect");
        ApiRangeNode<int> ndZoneNo("zone_no", 1, MAX_COVER_NUM);
        ApiRangeNode<int> ndLeft("left", 0, 704);
        ApiRangeNode<int> ndTop("top", 0, 576);
        ApiRangeNode<int> ndWidth("width", 0, 704);
        ApiRangeNode<int> ndHeight("height", 0, 576);
        ApiNode<bool> ndPtzZoneSupport("ptz_zone_support");            
        ApiArrayNode ndPtzZoneInfo("ptz_zone_info", 0, MAX_COVER_NUM); 
        ApiObjectNode ndPtzZoneInfoItem("");
        ApiRangeNode<string> ndPtzZoneName("ptz_zone_name", 1, 63); 
        ApiFixedNode<string, 3> ndptzCoverCmd("ptz_cover_cmd");
        ndptzCoverCmd.AddValue("ptz_cover_cmd_get", PTZ_COVER_CMD_GET);
        ndptzCoverCmd.AddValue("ptz_cover_cmd_add", PTZ_COVER_CMD_ADD);
        ndptzCoverCmd.AddValue("ptz_cover_cmd_delete", PTZ_COVER_CMD_DELETE);
        ApiRangeNode<int> ndCurPtzZone("cur_ptz_zone", 0, MAX_COVER_NUM); 
        int DisplayFactor = 0;
        CIntfDomeManage::Instance()->GetDisplayFactor(DisplayFactor);
        ApiRangeNode<int> ndDisplayFactor("display_factor", 1, DisplayFactor);

        int nValue = 0;
        string Transfer;

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, MAX_CHN_NUM);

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

            hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[0], pChannelInfo);
            rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);
            rep.AddItemsMemberRange(ndPrivacyZoneEn, &channelItem);

            hl::json::Value &zoneInfo = rep.AddItemsMemberRange(ndZoneInfo, &channelItem);
            for (int j = 0; j != MAX_COVER_NUM; ++j)
            {
                hl::json::Value &zoneItem = rep.AddItemsMemberRange(ndZoneInfoItem, &zoneInfo);
                rep.AddMember(ndZoneNo, j + 1, &zoneItem);
                rep.AddMemberRange(ndZoneEn, &zoneItem);

                hl::json::Value &rectInfo = rep.AddMemberRange(ndRect, &zoneItem);
                rep.AddItemsMemberRange(ndLeft, &rectInfo);
                rep.AddItemsMemberRange(ndTop, &rectInfo);
                rep.AddItemsMemberRange(ndWidth, &rectInfo);
                rep.AddItemsMemberRange(ndHeight, &rectInfo);
            }

            {
                // ptz
                rep.AddItemsMemberRange(ndPtzZoneSupport, &channelItem);
                rep.AddItemsMemberRange(ndptzCoverCmd, &channelItem);
                rep.AddItemsMemberRange(ndCurPtzZone, &channelItem);

                hl::json::Value &ptzZoneInfo = rep.AddItemsMemberRange(ndPtzZoneInfo, &channelItem);
                for (int j = 0; j != MAX_COVER_NUM; ++j)
                {
                    hl::json::Value &ptzZoneItem = rep.AddItemsMemberRange(ndPtzZoneInfoItem, &ptzZoneInfo);
                    rep.AddMember(ndZoneNo, j + 1, &ptzZoneItem);
                    rep.AddMemberRange(ndZoneEn, &ptzZoneItem);
                    rep.AddMemberRange(ndPtzZoneName, &ptzZoneItem);
                    if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                    {
                        ndDisplayFactor.SetDefaultValue(1);
                        rep.AddMemberRange(ndDisplayFactor, &ptzZoneItem, "", "", AutoReply::MODE_R, true, true);
                    }
                }
            }
        }
        else if (type == ACTION_GET)
        {
            IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
            GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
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
            rep.AddMember(ndPrivacyZoneEn, pstCover[0][0].CoverEnable, &objChannel);

            for (int j = 0; j != MAX_COVER_NUM; ++j)
            {
                hl::json::Value objZoneItem(hl::json::kObjectType);

                Rect_t stRect = {0};
                ExchangleRect(0, pstCover[0][j].Rect, stRect, RS_FALSE);
                RS_BOOL bRetEnable = (RS_BOOL)pstCover[0][j].CoverSwitch;
            #ifdef __PLATFORM_MTK_SSC379G__
                if(pIpcJParmManage().getFuncSwitch()->SupportDigitalAntiShake && pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct && pstCamera[0].DISEnable)
                {
                    CMediaManage::Instance()->GetCoverRectDis(stRect, pCMainThread()->DisLevelToSize(pstCamera[0].DisLevel), bRetEnable);
                    bRetEnable = (bRetEnable == RS_FALSE)? RS_FALSE : bRetEnable;
                }
            #endif
                rep.AddMember(ndZoneNo, j + 1, &objZoneItem);
                rep.AddMember(ndZoneEn, bRetEnable, &objZoneItem);
                hl::json::Value objRectInfo(hl::json::kObjectType);
                rep.AddMember(ndLeft, stRect.X, &objRectInfo);
                rep.AddMember(ndTop, stRect.Y, &objRectInfo);
                rep.AddMember(ndWidth, stRect.Width, &objRectInfo);
                rep.AddMember(ndHeight, stRect.Height, &objRectInfo);
                rep.AddMember(ndRect, objRectInfo, &objZoneItem);
                rep.AddMember(ndZoneInfo, ndZoneInfoItem, objZoneItem, &objChannel);
            }

            {
                // get ptz
                rep.AddMember(ndPtzZoneSupport, 1, &objChannel);
                rep.AddMember(ndCurPtzZone, 0, &objChannel);
                char ZoneNamebuf[64] = {0};
                const IpcSysJsonPara::DomeParam_t *pstDomeParam = NULL;
                GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);

                int tmp_flag = 0;
                for (int j = 0; j != MAX_COVER_NUM; ++j)
                {
                    
                    if (pstDomeParam->stDomePrivateParam.stPrivate_point[j].PresetBusy == 0)
                    {
                        tmp_flag++;
                        continue;
                    }

                    hl::json::Value objPtzZoneItem(hl::json::kObjectType);
                    rep.AddMember(ndZoneNo, j + 1, &objPtzZoneItem);
                    rep.AddMember(ndZoneEn, pstCover[0][j].CoverSwitch, &objPtzZoneItem);

                    if (strlen(pstDomeParam->stDomePrivateParam.stPrivate_point[j].name) == 0)
                    {
                        Transfer.clear();
                        rs_sprintf_s(ZoneNamebuf, sizeof(ZoneNamebuf), "Privacy Mask %d", j + 1);
                        Transfer = ZoneNamebuf;
                        rs_memset_s(ZoneNamebuf, sizeof(ZoneNamebuf), 0, sizeof(ZoneNamebuf));
                    }
                    else
                    {
                        Transfer.clear();
                        Transfer = pstDomeParam->stDomePrivateParam.stPrivate_point[j].name;
                    }
                    rep.AddMember(ndPtzZoneName, Transfer, &objPtzZoneItem);
                    if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                    {
                        rep.AddMember(ndDisplayFactor, pstCover[0][j].DisplayFactor, &objPtzZoneItem);
                    }

                    rep.AddMember(ndPtzZoneInfo, ndPtzZoneInfoItem, objPtzZoneItem, &objChannel);
                }
                if (tmp_flag == MAX_COVER_NUM)
                {
                    hl::json::Value objPtzZoneItem(hl::json::kArrayType);
                    rep.AddMember(ndPtzZoneInfo, objPtzZoneItem, &objChannel);
                }
            }

            rep.AddMember(vcNdChannel[0], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {
            // set ptz
            int ctlCmd = -1;
            IpcSysJsonPara::DomeParam_t stDomeParam, stDomeParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
            rs_memcpy_s(&stDomeParamBp, sizeof(stDomeParamBp), &stDomeParam, sizeof(stDomeParam));
            IpcSysJsonPara::CoverParam_t stCoverParam[MAX_CHN_NUM][MAX_COVER_NUM], stCoverParamBp[MAX_CHN_NUM][MAX_COVER_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam);
            rs_memcpy_s(stCoverParamBp, sizeof(stCoverParamBp), stCoverParam, sizeof(stCoverParam));
            httpoptlog::WebEventOptLog optlog(NET_CLT_COVERSET, atoi(user_name.c_str()), remoteip);
            if (rep.FindMember(ndptzCoverCmd, nValue))
            {
                
                ctlCmd = nValue;
            }

            if (ctlCmd != -1)
            {
                int chn = -1;
                DomeRsHttpApiInfo_T ptzCrl = {0};
                if (!rep.FindMember(ndChannel, chn))
                {
                    return rep.SetRespond(0, "The request channel number error!");
                }

                int zoneId = 0;
                rep.FindMember(ndZoneNo, zoneId);
                zoneId -= 1;
                Transfer.clear();
                rep.FindMember(ndPtzZoneName, Transfer);

                if (ctlCmd == PTZ_COVER_CMD_GET)
                {
                    
                    if (stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].PresetBusy)
                    {
                        ptzCrl.curiseMode = 0x02;
                        if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                        {
                            ptzCrl.SpeedOrIndex = zoneId + 1; 
                            CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PRIVATE_PRESET, &ptzCrl);
                        }
                        else
                        {
                            ptzCrl.panPos = stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].panPos;
                            ptzCrl.tiltPos = stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].tiltPos;
                            ptzCrl.zoomPos = stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].zoomPos;
                            ptzCrl.focusPos = stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].focusPos;
                            CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PRIVATE_PRESET, &ptzCrl);
                        }
                    }

                    IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
                    GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);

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
                    hl::json::Value objPtzZoneItem(hl::json::kObjectType);
                    rep.AddMember(ndZoneNo, zoneId + 1, &objPtzZoneItem);

                    Rect_t stPtzRect = {0};
                    ExchangleRect(0,pstCover[0][zoneId].Rect, stPtzRect, RS_FALSE);
                    RS_BOOL bRetEnable = (RS_BOOL)pstCover[0][zoneId].CoverSwitch;
				#ifdef __PLATFORM_MTK_SSC379G__
					if(pIpcJParmManage().getFuncSwitch()->SupportDigitalAntiShake && pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct && pstCamera[0].DISEnable)
					{
                        CMediaManage::Instance()->GetCoverRectDis(stPtzRect, pCMainThread()->DisLevelToSize(pstCamera[0].DisLevel), bRetEnable);
					}
				#endif
                    hl::json::Value objPtzRectInfo(hl::json::kObjectType);
                    rep.AddMember(ndLeft, stPtzRect.X, &objPtzRectInfo);
                    rep.AddMember(ndTop, stPtzRect.Y, &objPtzRectInfo);
                    rep.AddMember(ndWidth, stPtzRect.Width, &objPtzRectInfo);
                    rep.AddMember(ndHeight, stPtzRect.Height, &objPtzRectInfo);
                    rep.AddMember(ndRect, objPtzRectInfo, &objPtzZoneItem);
                    rep.AddMember(ndPtzZoneInfo, ndPtzZoneInfoItem, objPtzZoneItem, &objChannel);

                    rep.AddMember(vcNdChannel[0], objChannel, pChannelInfo);
                }
                else if (ctlCmd == PTZ_COVER_CMD_ADD)
                {
                    
                    if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                    {
                        ptzCrl.SpeedOrIndex = zoneId + 1;
                        ptzCrl.curiseMode = 0x01;
                        CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PRIVATE_PRESET, &ptzCrl);
                    }

                    if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
                    {
                        DomePosRadInfo_T stMs41908Pos = {};
                        unsigned int zoomPositionMax = 0;
                        unsigned int zoomPositionCur = 0;
#if !defined(__PLATFORM_AX620__)
                        OperationAFManager::Instance()->Get(chn)->Rs_GetAutoFocusValue(AF_GET_ZOOM_VALUE, (unsigned int *)&zoomPositionMax, (unsigned int *)&zoomPositionCur);
#endif
                        CIntfDomeManage::Instance()->TakeDomePosRadInfo(stMs41908Pos);
                        stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].panPos = stMs41908Pos.panPos;
                        stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].tiltPos = stMs41908Pos.tiltPos;
                        stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].zoomPos = zoomPositionCur;
                        stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].focusPos = stMs41908Pos.focusValue;
                    }

                    stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].PresetBusy = 1;
                    rs_strncpy_s(stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].name, sizeof(stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].name), Transfer.c_str(), sizeof(stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].name) - 1);
                    stCoverParam[0][zoneId].DisplayFactor = 1; 
                }
                else if (ctlCmd == PTZ_COVER_CMD_DELETE)
                {
                    

                    if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                    {
                        ptzCrl.SpeedOrIndex = zoneId + 1;
                        ptzCrl.curiseMode = 0x03;
                        CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PRIVATE_PRESET, &ptzCrl);
                    }

                    stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].PresetBusy = 0;
                    rs_memset_s(stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].name, sizeof(stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].name), 0, sizeof(stDomeParam.stDomePrivateParam.stPrivate_point[zoneId].name));

                    stCoverParam[0][zoneId].CoverSwitch = 0;
                    stCoverParam[0][zoneId].Rect.Height = 0;
                    stCoverParam[0][zoneId].Rect.Width = 0;
                    Rect_t stRect = {0};
                    ExchangleRect(0, stRect, stCoverParam[0][zoneId].Rect, RS_FALSE, RS_TRUE);
                    DomePosRadInfo_T stPosInfo;
                    CIntfDomeManage::Instance()->TakeDomePosRadInfo(stPosInfo);
                    stCoverParam[0][zoneId].BallPosh = stPosInfo.posRadh;
                    stCoverParam[0][zoneId].BallPosv = stPosInfo.posRadv;
                    stCoverParam[0][zoneId].BallZoom = stPosInfo.zoomValue;
                    stCoverParam[0][zoneId].CurrentRect.X = stCoverParam[0][zoneId].Rect.X;
                    stCoverParam[0][zoneId].CurrentRect.Y = stCoverParam[0][zoneId].Rect.Y;
                    stCoverParam[0][zoneId].CurrentRect.Height = stCoverParam[0][zoneId].Rect.Height;
                    stCoverParam[0][zoneId].CurrentRect.Width = stCoverParam[0][zoneId].Rect.Width;
                    // MainThread::Instance()->TakeCurrentToOriginalByRect(stCoverParam[0][zoneId].Rect, stCoverParam[0][zoneId].Rect);
                    if (stCoverParam[0][zoneId].CoverSwitch)
                    {
                        CIntfDomeManage::Instance()->PTZ_NOMCU_SavePrivacyZonePara(zoneId, stCoverParam[0][zoneId].Rect.X,
                                                                                   stCoverParam[0][zoneId].Rect.Y,
                                                                                   stCoverParam[0][zoneId].Rect.Width,
                                                                                   stCoverParam[0][zoneId].Rect.Height);
                    }
                    stCoverParam[0][zoneId].DisplayFactor = 1; 
                }
            }
            else
            {
                // save
                const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
                GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                bool bFind = false;
                int s32CurPtzZone = 0;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);

                    if (bFind && objChannel.IsObject())
                    {
                        if (rep.FindMember(ndPrivacyZoneEn, nValue, &objChannel))
                        {
                            for (int i = 0; i < MAX_COVER_NUM; ++i)
                            {
                                stCoverParam[0][i].CoverEnable = (RS_U8)nValue;
                            }
                        }

                        if (rep.FindMember(ndCurPtzZone, nValue, &objChannel))
                        {
                            s32CurPtzZone = nValue - 1;
                        }

                        const hl::json::Value &ptzZoneInfo = rep.FindMember(ndPtzZoneInfo, bFind, &objChannel);
                        if (bFind && ptzZoneInfo.IsArray())
                        {
                            int len = ptzZoneInfo.Size();
                            for (int j = 0; j != len; ++j)
                            {
                                const hl::json::Value &ptzZoneItem = ptzZoneInfo[j];
                                int ptzZoneId = 0;
                                if (rep.FindMember(ndZoneNo, ptzZoneId, &ptzZoneItem))
                                {
                                    ptzZoneId -= 1;

                                    
                                    if (rep.FindMember(ndZoneEn, nValue, &ptzZoneItem))
                                    {
                                        if (ptzZoneId == s32CurPtzZone)
                                        {
                                            // DEBUG("\033[1;31;40m<%s>(%d)[ljr]ptzZoneId=%d, s32CurPtzZone=%d\033[0m\n", __func__, __LINE__, ptzZoneId, s32CurPtzZone);
                                            stCoverParam[0][ptzZoneId].CoverSwitch = nValue;
                                        }
                                    }

                                    if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                                    {
                                        if (rep.FindMember(ndDisplayFactor, nValue, &ptzZoneItem))
                                        {
                                            stCoverParam[0][ptzZoneId].DisplayFactor = nValue;
                                        }
                                    }

                                    Transfer.clear();
                                    rep.FindMember(ndPtzZoneName, Transfer, &ptzZoneItem);
                                    
                                    stDomeParam.stDomePrivateParam.stPrivate_point[ptzZoneId].PresetBusy = 1;
                                    rs_strncpy_s(stDomeParam.stDomePrivateParam.stPrivate_point[ptzZoneId].name, sizeof(stDomeParam.stDomePrivateParam.stPrivate_point[ptzZoneId].name), Transfer.c_str(), sizeof(stDomeParam.stDomePrivateParam.stPrivate_point[ptzZoneId].name) - 1);

                                    
                                    if (ptzZoneId == s32CurPtzZone)
                                    {
                                        
                                        DEBUG("set CurPtzZone, ptzZoneId=%d\n", ptzZoneId);
                                        if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                                        {
                                            DomeRsHttpApiInfo_T ptzCrl = {0};
                                            ptzCrl.SpeedOrIndex = ptzZoneId + 1;
                                            ptzCrl.curiseMode = 0x01;
                                            CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PRIVATE_PRESET, &ptzCrl);
                                        }

                                        if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
                                        {
                                            DomePosRadInfo_T stMs41908Pos = {};
                                            unsigned int zoomPositionMax = 0;
                                            unsigned int zoomPositionCur = 0;
#if !defined(__PLATFORM_AX620__)
                                            OperationAFManager::Instance()->Get(0)->Rs_GetAutoFocusValue(AF_GET_ZOOM_VALUE, (unsigned int *)&zoomPositionMax, (unsigned int *)&zoomPositionCur);
#endif
                                            CIntfDomeManage::Instance()->TakeDomePosRadInfo(stMs41908Pos);
                                            stDomeParam.stDomePrivateParam.stPrivate_point[ptzZoneId].panPos = stMs41908Pos.panPos;
                                            stDomeParam.stDomePrivateParam.stPrivate_point[ptzZoneId].tiltPos = stMs41908Pos.tiltPos;
                                            stDomeParam.stDomePrivateParam.stPrivate_point[ptzZoneId].zoomPos = zoomPositionCur;
                                            stDomeParam.stDomePrivateParam.stPrivate_point[ptzZoneId].focusPos = stMs41908Pos.focusValue;
                                        }
                                        stDomeParam.stDomePrivateParam.stPrivate_point[ptzZoneId].PresetBusy = 1;
                                        
                                        const hl::json::Value &ptzRectInfo = rep.FindMember(ndRect, bFind, &ptzZoneItem);
                                        if (bFind && ptzRectInfo.IsObject())
                                        {
                                            Rect_t stRect = {0};
                                            if (rep.FindMember(ndLeft, nValue, &ptzRectInfo))
                                                stRect.X = nValue;
                                            if (rep.FindMember(ndTop, nValue, &ptzRectInfo))
                                                stRect.Y = nValue;
                                            if (rep.FindMember(ndWidth, nValue, &ptzRectInfo))
                                                stRect.Width = nValue;
                                            if (rep.FindMember(ndHeight, nValue, &ptzRectInfo))
                                                stRect.Height = nValue;

                                            if ((stRect.X + stRect.Width > 704) || (stRect.Y + stRect.Height > 576))
                                                return rep.SetRespond(0, "The request rectangle data error!");

                                            if (stCoverParam[0][ptzZoneId].CoverSwitch && ((stRect.Width == 0) || (stRect.Height == 0)))
                                            {
                                                
                                                return rep.SetRespond(0, "The request rectangle data error!");
                                            }

                                            ExchangleRect(0, stRect, stCoverParam[0][ptzZoneId].Rect, RS_FALSE, RS_TRUE);

                                            if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
                                            {
                                                DomePosRadInfo_T stPosInfo;
                                                CIntfDomeManage::Instance()->TakeDomePosRadInfo(stPosInfo);
                                                stCoverParam[0][ptzZoneId].BallPosh = stPosInfo.posRadh;
                                                stCoverParam[0][ptzZoneId].BallPosv = stPosInfo.posRadv;
                                                stCoverParam[0][ptzZoneId].BallZoom = stPosInfo.zoomValue;
                                                stCoverParam[0][ptzZoneId].CurrentRect.X = stCoverParam[0][ptzZoneId].Rect.X;
                                                stCoverParam[0][ptzZoneId].CurrentRect.Y = stCoverParam[0][ptzZoneId].Rect.Y;
                                                stCoverParam[0][ptzZoneId].CurrentRect.Height = stCoverParam[0][ptzZoneId].Rect.Height;
                                                stCoverParam[0][ptzZoneId].CurrentRect.Width = stCoverParam[0][ptzZoneId].Rect.Width;
                                                if (stCoverParam[0][ptzZoneId].CoverSwitch)
                                                {
                                                    CIntfDomeManage::Instance()->PTZ_NOMCU_SavePrivacyZonePara(ptzZoneId, stCoverParam[0][ptzZoneId].Rect.X,
                                                                                                               stCoverParam[0][ptzZoneId].Rect.Y,
                                                                                                               stCoverParam[0][ptzZoneId].Rect.Width,
                                                                                                               stCoverParam[0][ptzZoneId].Rect.Height);
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam, true);
            if (0 != memcmp(&stDomeParam, &stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
            }
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParamBp, stCoverParam);
            if (stCoverParam[0][0].CoverEnable)
            {
                CIntfDomeManage::Instance()->PTZ_CoverRefreshDisplayFactor();
            }
        }

        return rep.SetRespond(1);
    }
#endif

    void action_commonVideoCoverConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);
        if (!rep.IsValid(user_name))
            return;

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);
        ApiNode<bool> ndPrivacyZoneEn("privacy_zone_enable");
        ApiArrayNode ndZoneInfo("zone_info", 0, MAX_COVER_NUM);
        ApiObjectNode ndZoneInfoItem("");
        ApiNode<bool> ndZoneEn("zone_enable");
        ApiObjectNode ndobjrectItem("");
        ApiObjectNode ndRect("rect");
        ApiRangeNode<int> ndZoneNo("zone_no", 1, MAX_COVER_NUM);
        ApiRangeNode<int> ndLeft("left", 0, 704);
        ApiRangeNode<int> ndTop("top", 0, 576);
        ApiRangeNode<int> ndWidth("width", 0, 704);
        ApiRangeNode<int> ndHeight("height", 0, 576);

        ApiRangeNode<int> ndtimeout("default_timeout", 0, 65536);
        ApiNode<bool> ndtips("show_tips");

        int nValue = 0;
        unsigned int u32ChnParamBit = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
            if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                rep.AddMember(ndtimeout, 60000); // ms
            }
#endif

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                if (false == MediaManage::IsChnSupportCover(ch))
                {
                    continue;
                }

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

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);
                rep.AddItemsMemberRange(ndPrivacyZoneEn, &channelItem);

                hl::json::Value &zoneInfo = rep.AddItemsMemberRange(ndZoneInfo, &channelItem);
                for (int j = 0; j != MAX_COVER_NUM; ++j)
                {
                    hl::json::Value &zoneItem = rep.AddItemsMemberRange(ndZoneInfoItem, &zoneInfo);
                    rep.AddMember(ndZoneNo, j + 1, &zoneItem);
                    rep.AddMemberRange(ndZoneEn, &zoneItem);

                    hl::json::Value &rectInfo = rep.AddMemberRange(ndRect, &zoneItem);
                    rep.AddItemsMemberRange(ndLeft, &rectInfo);
                    rep.AddItemsMemberRange(ndTop, &rectInfo);
                    rep.AddItemsMemberRange(ndWidth, &rectInfo);
                    rep.AddItemsMemberRange(ndHeight, &rectInfo);
                }
            }
        }
        else if (type == ACTION_GET)
        {
            IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
            GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
            const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
            GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                if (false == MediaManage::IsChnSupportCover(ch))
                {
                    continue;
                }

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
#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
                if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
                {
                    rep.AddMember(ndtips, 1, &objChannel); 
                }
#endif
                rep.AddMember(ndPrivacyZoneEn, pstCover[ch][0].CoverEnable, &objChannel);

#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
                if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
                {
                    for (int j = 0; j != MAX_COVER_NUM; ++j)
                    {
                        hl::json::Value objZoneItem(hl::json::kObjectType);
                        rep.AddMember(ndZoneNo, j + 1, &objZoneItem);
                        rep.AddMember(ndZoneEn, pstCover[ch][j].CoverSwitch, &objZoneItem);

                        Rect_t stSrcRect = PrivacyZone::Instance()->GetCurCoverRect(ch, j), stDestRect{};
                        ExchangleRect(ch, stSrcRect, stDestRect, RS_FALSE);

                        hl::json::Value objRectInfo(hl::json::kObjectType);
                        rep.AddMember(ndLeft, stDestRect.X, &objRectInfo);
                        rep.AddMember(ndTop, stDestRect.Y, &objRectInfo);
                        rep.AddMember(ndWidth, stDestRect.Width, &objRectInfo);
                        rep.AddMember(ndHeight, stDestRect.Height, &objRectInfo);
                        rep.AddMember(ndRect, objRectInfo, &objZoneItem);
                        rep.AddMember(ndZoneInfo, ndZoneInfoItem, objZoneItem, &objChannel);
                    }
                }
                else
#endif
                {
                    for (int j = 0; j != MAX_COVER_NUM; ++j)
                    {
                        hl::json::Value objZoneItem(hl::json::kObjectType);
                        Rect_t stRect{};
                        ExchangleRect(ch, pstCover[ch][j].Rect, stRect, RS_FALSE);
                        RS_BOOL bRetEnable = (RS_BOOL)pstCover[ch][j].CoverSwitch;
                    #ifdef __PLATFORM_MTK_SSC379G__
                        if(pIpcJParmManage().getFuncSwitch()->SupportDigitalAntiShake && pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct && pstCamera[ch].DISEnable)
                        {
                            CMediaManage::Instance()->GetCoverRectDis(stRect, pCMainThread()->DisLevelToSize(pstCamera[ch].DisLevel), bRetEnable);
                            bRetEnable = (bRetEnable == RS_FALSE)? RS_FALSE : bRetEnable;
                        }
                    #endif
                        rep.AddMember(ndZoneNo, j + 1, &objZoneItem);
                        rep.AddMember(ndZoneEn, bRetEnable, &objZoneItem);
                        hl::json::Value objRectInfo(hl::json::kObjectType);
                        rep.AddMember(ndLeft, stRect.X, &objRectInfo);
                        rep.AddMember(ndTop, stRect.Y, &objRectInfo);
                        rep.AddMember(ndWidth, stRect.Width, &objRectInfo);
                        rep.AddMember(ndHeight, stRect.Height, &objRectInfo);
                        rep.AddMember(ndRect, objRectInfo, &objZoneItem);
                        rep.AddMember(ndZoneInfo, ndZoneInfoItem, objZoneItem, &objChannel);
                    }
                }

                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::CoverParam_t stCoverParam[MAX_CHN_NUM][MAX_COVER_NUM], stCoverParamBp[MAX_CHN_NUM][MAX_COVER_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam);
            rs_memcpy_s(stCoverParamBp, sizeof(stCoverParamBp), stCoverParam, sizeof(stCoverParam));

            httpoptlog::WebEventOptLog optlog(NET_CLT_COVERSET, atoi(user_name.c_str()), remoteip);

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                if (false == MediaManage::IsChnSupportCover(ch))
                {
                    continue;
                }

                bool bFind = false;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);

                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, ch);

                        if (rep.FindMember(ndPrivacyZoneEn, nValue, &objChannel))
                        {
                            for (int i = 0; i < MAX_COVER_NUM; ++i)
                            {
                                stCoverParam[ch][i].CoverEnable = (RS_U8)nValue;
                            }
                        }

                        const hl::json::Value &zoneInfo = rep.FindMember(ndZoneInfo, bFind, &objChannel);
                        if (bFind && zoneInfo.IsArray())
                        {
                            int len = zoneInfo.Size();

                            for (int j = 0; j != len; ++j)
                            {
                                const hl::json::Value &zoneItem = zoneInfo[j];
                                int zoneId = 0;
                                if (rep.FindMember(ndZoneNo, zoneId, &zoneItem))
                                {
                                    zoneId -= 1;
                                    if (rep.FindMember(ndZoneEn, nValue, &zoneItem))
                                    {
                                        stCoverParam[ch][zoneId].CoverSwitch = nValue;
                                    }

                                    const hl::json::Value &rectInfo = rep.FindMember(ndRect, bFind, &zoneItem);
                                    if (bFind && rectInfo.IsObject())
                                    {
                                        Rect_t stRect = {0};
                                        if (rep.FindMember(ndLeft, nValue, &rectInfo))
                                            stRect.X = nValue;
                                        if (rep.FindMember(ndTop, nValue, &rectInfo))
                                            stRect.Y = nValue;
                                        if (rep.FindMember(ndWidth, nValue, &rectInfo))
                                            stRect.Width = nValue;
                                        if (rep.FindMember(ndHeight, nValue, &rectInfo))
                                            stRect.Height = nValue;

                                        if ((stRect.X + stRect.Width > 704) || (stRect.Y + stRect.Height > 576))
                                        {
                                            return rep.SetRespond(0, "The request rectangle data error!");
                                        }
                                        if (((stRect.Width == 0) || (stRect.Height == 0)) && (stRect.X != 0) && (stRect.Y != 0))
                                        {
                                            
                                            return rep.SetRespond(0, "The request rectangle data error!");
                                        }

#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
                                        if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
                                        {
                                            Rect_t stCurRect = PrivacyZone::Instance()->GetCurCoverRect(ch, zoneId);
                                             ExchangleRect(ch, stRect, stRect, RS_FALSE, RS_TRUE);

                                            if (memcmp(&stCurRect, &stRect, sizeof(stRect)))
                                            {
                                                stCoverParam[ch][zoneId].Rect = stRect;
                                                stCoverParam[ch][zoneId].BallZoom = PrivacyZone::Instance()->GetCurZoomValue(ch);
                                            }
                                        }
                                        else
#endif
                                        {
                                            ExchangleRect(ch, stRect, stCoverParam[ch][zoneId].Rect, RS_FALSE, RS_TRUE);
                                        }

                                        if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
                                        {
                                            DomePosRadInfo_T stPosInfo;
                                            CIntfDomeManage::Instance()->TakeDomePosRadInfo(stPosInfo);
                                            stCoverParam[ch][zoneId].BallPosh = stPosInfo.posRadh;
                                            stCoverParam[ch][zoneId].BallPosv = stPosInfo.posRadv;
                                            stCoverParam[ch][zoneId].BallZoom = stPosInfo.zoomValue;
                                            stCoverParam[ch][zoneId].CurrentRect.X = stCoverParam[ch][zoneId].Rect.X;
                                            stCoverParam[ch][zoneId].CurrentRect.Y = stCoverParam[ch][zoneId].Rect.Y;
                                            stCoverParam[ch][zoneId].CurrentRect.Height = stCoverParam[ch][zoneId].Rect.Height;
                                            stCoverParam[ch][zoneId].CurrentRect.Width = stCoverParam[ch][zoneId].Rect.Width;

                                            if (stCoverParam[ch][zoneId].CoverSwitch)
                                            {
                                                CIntfDomeManage::Instance()->PTZ_NOMCU_SavePrivacyZonePara(zoneId, stCoverParam[ch][zoneId].Rect.X,
                                                                                                           stCoverParam[ch][zoneId].Rect.Y,
                                                                                                           stCoverParam[ch][zoneId].Rect.Width,
                                                                                                           stCoverParam[ch][zoneId].Rect.Height);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(stCoverParam, stCoverParamBp, sizeof(stCoverParamBp)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParamBp, stCoverParam, u32ChnParamBit);
            }

#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
            if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                bool isopen = false;
                for (RS_S32 i = 0; i < 4; i++)
                {
                    if (stCoverParam[0][i].CoverEnable && !stCoverParamBp[0][i].CoverEnable)
                        isopen = true;
                }
                pCMainThread()->DillwithCGJCOVER(isopen);
            }
#endif
        }

        return rep.SetRespond(1);
    }

    void action_videoCoverConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
#ifdef __RS_DOME__
        action_ptzVideoCoverConfig(v, handle, user_name, remoteip, type);
#else
        action_commonVideoCoverConfig(v, handle, user_name, remoteip, type);
#endif
    }

    void action_rangeVideoCoverConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_VideoCover);
    }

    void action_getVideoCoverConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_VideoCover);
    }

    void action_setVideoCoverConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_VideoCover);
    }

#if !defined(_SDK_SC335X_16M_)
    void action_RoiConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        string Transfer;
        string Fullfeame;
        int nValue = 0;
        unsigned int u32ChnParamBit = 0;

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndRoiInfo("roi_info");
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiObjectNode ndMainStreamInfo("main_stream_info");
        ApiObjectNode ndSubStreamInfo("sub_stream_info");
        ApiObjectNode ndMobileStreamInfo("mobile_stream_info");
        ApiObjectNode ndRoiId("roi_id");
        vector<ApiObjectNode> vcNdRoiId;
        initRoiIdNode(vcNdRoiId, 0, 8);
        ApiRangeNode<int> ndRoiZoneNo("roi_zone_no", 1, 8);
        ApiFixedNode<string, 3> ndStreamType("stream_type", list_of("MainStream")("SubStream")("MobileStream"), list_of(0)(1)(2));
        ApiNode<bool> ndRoiSwitch("roi_switch");
        ApiRangeNode<int> ndRoiIndex("roi_index", 0, 8);
        ApiFixedNode<string, 6> ndRoiLevel("roi_level", list_of("Lowest")("Lower")("Low")("Medium")("Higher")("Highest"), false, 0);
        ApiObjectNode ndRect("rect");
        ApiObjectNode ndRectItem("");
        ApiRangeNode<int> ndLeft("left", 0, 704);
        ApiRangeNode<int> ndTop("top", 0, 576);
        ApiRangeNode<int> ndWidth("width", 0, 704);
        ApiRangeNode<int> ndHeight("height", 0, 576);

        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
        const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
        GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
        const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
        GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);

        ApiFixedNode<string, 60> ndmainNonRoiFps("main_non_roi_fps");
        ApiFixedNode<string, 60> ndsubNonRoiFps("sub_non_roi_fps");
        ApiFixedNode<string, 60> ndmobileNonRoiFps("mobile_non_roi_fps");

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, MAX_CHN_NUM);
            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                bool bFind;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetDoc())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                ndmainNonRoiFps.Clear();
                for (int i = 1; (pstMainStream[ch].Fps == 1) ? (i <= pstMainStream[ch].Fps) : (i < pstMainStream[ch].Fps); i++)
                {
                    char buf[3] = {0};
                    rs_sprintf_s(buf, sizeof(buf), "%d", i);
                    Transfer = buf;
                    ndmainNonRoiFps.AddValue(Transfer, i);
                }

                ndsubNonRoiFps.Clear();
                for (int i = 1; (pstSubStream[ch].Fps == 1) ? (i <= pstSubStream[ch].Fps) : (i < pstSubStream[ch].Fps); i++)
                {
                    char buf[3] = {0};
                    rs_sprintf_s(buf, sizeof(buf), "%d", i);
                    Transfer = buf;
                    ndsubNonRoiFps.AddValue(Transfer, i);
                }

                if (MediaManage::IsChnSupportMobileStream(ch))
                {
                    ndmobileNonRoiFps.Clear();
                    for (int i = 1; (pstMobileStream[ch].Fps == 1) ? (i <= pstMobileStream[ch].Fps) : (i < pstMobileStream[ch].Fps); i++)
                    {
                        char buf[3] = {0};
                        rs_sprintf_s(buf, sizeof(buf), "%d", i);
                        Transfer = buf;
                        ndmobileNonRoiFps.AddValue(Transfer, i);
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                hl::json::Value &MainStreamItem = rep.AddItemsMemberRange(ndMainStreamInfo, &channelItem);
                hl::json::Value &SubStreamItem = rep.AddItemsMemberRange(ndSubStreamInfo, &channelItem);
                hl::json::Value &MobileStreamItem = rep.AddItemsMemberRange(ndMobileStreamInfo, &channelItem);

                for (int i = 0; i < 8; i++)
                {
                    hl::json::Value &mainRoiObj = rep.AddItemsMemberRange(vcNdRoiId[i], &MainStreamItem);
                    rep.AddItemsMemberRange(ndRoiSwitch, &mainRoiObj);
                    rep.AddItemsMemberRange(ndRoiLevel, &mainRoiObj);
#if !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_AX620__)
                    rep.AddItemsMemberRange(ndmainNonRoiFps, &mainRoiObj);
#endif
                    hl::json::Value &MainrectInfo = rep.AddItemsMemberRange(ndRect, &mainRoiObj);
                    rep.AddItemsMemberRange(ndLeft, &MainrectInfo);
                    rep.AddItemsMemberRange(ndTop, &MainrectInfo);
                    rep.AddItemsMemberRange(ndWidth, &MainrectInfo);
                    rep.AddItemsMemberRange(ndHeight, &MainrectInfo);
                }

                for (int i = 0; i < 8; i++)
                {
                    hl::json::Value &subRoiObj = rep.AddItemsMemberRange(vcNdRoiId[i], &SubStreamItem);
                    rep.AddItemsMemberRange(ndRoiSwitch, &subRoiObj);
                    rep.AddItemsMemberRange(ndRoiLevel, &subRoiObj);
#if !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_AX620__)
                    rep.AddItemsMemberRange(ndsubNonRoiFps, &subRoiObj);
#endif
                    hl::json::Value &SubrectInfo = rep.AddItemsMemberRange(ndRect, &subRoiObj);
                    rep.AddItemsMemberRange(ndLeft, &SubrectInfo);
                    rep.AddItemsMemberRange(ndTop, &SubrectInfo);
                    rep.AddItemsMemberRange(ndWidth, &SubrectInfo);
                    rep.AddItemsMemberRange(ndHeight, &SubrectInfo);
                }

                if (MediaManage::IsChnSupportMobileStream(ch))
                {
                    for (int i = 0; i < 8; i++)
                    {
                        hl::json::Value &mobileRoiObj = rep.AddItemsMemberRange(vcNdRoiId[i], &MobileStreamItem);
                        rep.AddItemsMemberRange(ndRoiSwitch, &mobileRoiObj);
                        rep.AddItemsMemberRange(ndRoiLevel, &mobileRoiObj);
#if !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_AX620__)
                        rep.AddItemsMemberRange(ndmobileNonRoiFps, &mobileRoiObj);
#endif
                        hl::json::Value &MobilerectInfo = rep.AddItemsMemberRange(ndRect, &mobileRoiObj);
                        rep.AddItemsMemberRange(ndLeft, &MobilerectInfo);
                        rep.AddItemsMemberRange(ndTop, &MobilerectInfo);
                        rep.AddItemsMemberRange(ndWidth, &MobilerectInfo);
                        rep.AddItemsMemberRange(ndHeight, &MobilerectInfo);
                    }
                }
            }
        }
        else if (type == ACTION_GET)
        {
            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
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

                ndmainNonRoiFps.Clear();
                for (int i = 1; (pstMainStream[ch].Fps == 1) ? (i <= pstMainStream[ch].Fps) : (i < pstMainStream[ch].Fps); i++)
                {
                    char buf[3] = {0};
                    rs_sprintf_s(buf, sizeof(buf), "%d", i);
                    Transfer = buf;
                    ndmainNonRoiFps.AddValue(Transfer, i);
                }

                ndsubNonRoiFps.Clear();
                for (int i = 1; (pstSubStream[ch].Fps == 1) ? (i <= pstSubStream[ch].Fps) : (i < pstSubStream[ch].Fps); i++)
                {
                    char buf[3] = {0};
                    rs_sprintf_s(buf, sizeof(buf), "%d", i);
                    Transfer = buf;
                    ndsubNonRoiFps.AddValue(Transfer, i);
                }

                if (MediaManage::IsChnSupportMobileStream(ch))
                {
                    ndmobileNonRoiFps.Clear();
                    for (int i = 1; (pstMobileStream[ch].Fps == 1) ? (i <= pstMobileStream[ch].Fps) : (i < pstMobileStream[ch].Fps); i++)
                    {
                        char buf[3] = {0};
                        rs_sprintf_s(buf, sizeof(buf), "%d", i);
                        Transfer = buf;
                        ndmobileNonRoiFps.AddValue(Transfer, i);
                    }
                }

                hl::json::Value objChannel(hl::json::kObjectType);
                hl::json::Value objMainStreamRoi(hl::json::kObjectType);
                hl::json::Value objSubStreamRoi(hl::json::kObjectType);
                hl::json::Value objMobileStreamRoi(hl::json::kObjectType);

                for (int i = 0; i < 8; i++)
                {
                    hl::json::Value objRoi(hl::json::kObjectType);
                    rep.AddMember(ndRoiSwitch, pstMainStream[ch].RoiParam[i].RoiSwitch, &objRoi);
                    rep.AddMember(ndRoiLevel, pstMainStream[ch].RoiParam[i].ROILevel - 1, &objRoi);
#if !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_AX620__)
                    rep.AddMember(ndmainNonRoiFps, pstMainStream[ch].RoiParam[i].ROIBgFrameRate, &objRoi);
#endif
                    hl::json::Value objRect(hl::json::kObjectType);
                    Rect_t stRect = {0};
                    ExchangleRect(ch, pstMainStream[ch].RoiParam[i].Rect, stRect, RS_FALSE);
                    rep.AddMember(ndLeft, stRect.X, &objRect);
                    rep.AddMember(ndTop, stRect.Y, &objRect);
                    rep.AddMember(ndWidth, stRect.Width, &objRect);
                    rep.AddMember(ndHeight, stRect.Height, &objRect);
                    rep.AddMember(ndRect, objRect, &objRoi);
                    rep.AddMember(vcNdRoiId[i], objRoi, &objMainStreamRoi);
                }

                for (int i = 0; i < 8; i++)
                {
                    hl::json::Value objRoi(hl::json::kObjectType);
                    rep.AddMember(ndRoiSwitch, pstSubStream[ch].RoiParam[i].RoiSwitch, &objRoi);
                    rep.AddMember(ndRoiLevel, pstSubStream[ch].RoiParam[i].ROILevel - 1, &objRoi);
#if !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_AX620__)
                    rep.AddMember(ndsubNonRoiFps, pstSubStream[ch].RoiParam[i].ROIBgFrameRate, &objRoi);
#endif
                    hl::json::Value objRect(hl::json::kObjectType);
                    Rect_t stRect = {0};
                    ExchangleRect(ch, pstSubStream[ch].RoiParam[i].Rect, stRect, RS_FALSE);
                    rep.AddMember(ndLeft, stRect.X, &objRect);
                    rep.AddMember(ndTop, stRect.Y, &objRect);
                    rep.AddMember(ndWidth, stRect.Width, &objRect);
                    rep.AddMember(ndHeight, stRect.Height, &objRect);
                    rep.AddMember(ndRect, objRect, &objRoi);
                    rep.AddMember(vcNdRoiId[i], objRoi, &objSubStreamRoi);
                }

                if (MediaManage::IsChnSupportMobileStream(ch))
                {
                    for (int i = 0; i < 8; i++)
                    {
                        hl::json::Value objRoi(hl::json::kObjectType);

                        rep.AddMember(ndRoiSwitch, pstMobileStream[ch].RoiParam[i].RoiSwitch, &objRoi);
                        rep.AddMember(ndRoiLevel, pstMobileStream[ch].RoiParam[i].ROILevel - 1, &objRoi);
#if !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_AX620__)
                        rep.AddMember(ndmobileNonRoiFps, pstMobileStream[ch].RoiParam[i].ROIBgFrameRate, &objRoi);
#endif
                        hl::json::Value objRect(hl::json::kObjectType);
                        Rect_t stRect = {0};
                        ExchangleRect(ch, pstMobileStream[ch].RoiParam[i].Rect, stRect, RS_FALSE);
                        rep.AddMember(ndLeft, stRect.X, &objRect);
                        rep.AddMember(ndTop, stRect.Y, &objRect);
                        rep.AddMember(ndWidth, stRect.Width, &objRect);
                        rep.AddMember(ndHeight, stRect.Height, &objRect);
                        rep.AddMember(ndRect, objRect, &objRoi);
                        rep.AddMember(vcNdRoiId[i], objRoi, &objMobileStreamRoi);
                    }

                    rep.AddMember(ndMobileStreamInfo, objMobileStreamRoi, &objChannel);
                }

                rep.AddMember(ndMainStreamInfo, objMainStreamRoi, &objChannel);
                rep.AddMember(ndSubStreamInfo, objSubStreamRoi, &objChannel);
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::MainStreamParam_t stMainStream[MAX_CHN_NUM], stMainStreamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream);
            rs_memcpy_s(stMainStreamBp, sizeof(stMainStream), stMainStream, sizeof(stMainStream));

            IpcSysJsonPara::SubStreamParam_t stSubStream[MAX_CHN_NUM], stSubStreamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStream);
            rs_memcpy_s(stSubStreamBp, sizeof(stSubStream), stSubStream, sizeof(stSubStream));

            IpcSysJsonPara::MobileStreamParam_t stMobileStream[MAX_CHN_NUM], stMobileStreamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStream);
            rs_memcpy_s(stMobileStreamBp, sizeof(stMobileStream), stMobileStream, sizeof(stMobileStream));

            std::map<int, int> mapMutualParam;

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                bool bFind = false;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    SET_BIT_UNINT(&u32ChnParamBit, ch);

                    ndmainNonRoiFps.Clear();
                    for (int i = 1; (pstMainStream[ch].Fps == 1) ? (i <= pstMainStream[ch].Fps) : (i < pstMainStream[ch].Fps); i++)
                    {
                        char buf[3] = {0};
                        rs_sprintf_s(buf, sizeof(buf), "%d", i);
                        Transfer = buf;
                        ndmainNonRoiFps.AddValue(Transfer, i);
                    }

                    ndsubNonRoiFps.Clear();
                    for (int i = 1; (pstSubStream[ch].Fps == 1) ? (i <= pstSubStream[ch].Fps) : (i < pstSubStream[ch].Fps); i++)
                    {
                        char buf[3] = {0};
                        rs_sprintf_s(buf, sizeof(buf), "%d", i);
                        Transfer = buf;
                        ndsubNonRoiFps.AddValue(Transfer, i);
                    }

                    if (MediaManage::IsChnSupportMobileStream(ch))
                    {
                        ndmobileNonRoiFps.Clear();
                        for (int i = 1; (pstMobileStream[ch].Fps == 1) ? (i <= pstMobileStream[ch].Fps) : (i < pstMobileStream[ch].Fps); i++)
                        {
                            char buf[3] = {0};
                            rs_sprintf_s(buf, sizeof(buf), "%d", i);
                            Transfer = buf;
                            ndmobileNonRoiFps.AddValue(Transfer, i);
                        }
                    }

                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                    const hl::json::Value &mainObjRoi = rep.FindMember(ndMainStreamInfo, bFind, &objChannel);
                    if (bFind && mainObjRoi.IsObject())
                    {
                        for (int j = 0; j != 8; ++j)
                        {
                            const hl::json::Value &roiIdItem = rep.FindMember(vcNdRoiId[j], bFind, &mainObjRoi);

                            if (rep.FindMember(ndRoiSwitch, nValue, &roiIdItem))
                                stMainStream[ch].RoiParam[j].RoiSwitch = nValue;
                            if (rep.FindMember(ndRoiLevel, nValue, &roiIdItem))
                                stMainStream[ch].RoiParam[j].ROILevel = nValue + 1;
#if !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_AX620__)
                            if (rep.FindMember(ndmainNonRoiFps, Transfer, &roiIdItem))
                                stMainStream[ch].RoiParam[j].ROIBgFrameRate = atoi(Transfer.c_str());
#endif

                            Rect_t stRect = {0};
                            const hl::json::Value &rectInfo = rep.FindMember(ndRect, bFind, &roiIdItem);
                            if (bFind && rectInfo.IsObject())
                            {
                                if (rep.FindMember(ndLeft, nValue, &rectInfo))
                                    stRect.X = nValue;
                                if (rep.FindMember(ndTop, nValue, &rectInfo))
                                    stRect.Y = nValue;
                                if (rep.FindMember(ndWidth, nValue, &rectInfo))
                                    stRect.Width = nValue;
                                if (rep.FindMember(ndHeight, nValue, &rectInfo))
                                    stRect.Height = nValue;
                            }

                            if (stMainStreamBp[ch].UseVideoTypePlus && stMainStream[ch].RoiParam[j].RoiSwitch)
                            {
                                mapMutualParam[ch] |= 1 << 30;
                            }

                            if ((stRect.X + stRect.Width > 704) || (stRect.Y + stRect.Height > 576))
                            {
                                return rep.SetRespond(0, "The request rectangle data error!");
                            }

                            ExchangleRect(ch, stRect, stMainStream[ch].RoiParam[j].Rect, RS_FALSE, RS_TRUE);
                        }
                    }

                    const hl::json::Value &subObjRoi = rep.FindMember(ndSubStreamInfo, bFind, &objChannel);
                    if (bFind && subObjRoi.IsObject())
                    {
                        for (int j = 0; j != 8; ++j)
                        {
                            const hl::json::Value &roiIdItem = rep.FindMember(vcNdRoiId[j], bFind, &subObjRoi);

                            if (rep.FindMember(ndRoiSwitch, nValue, &roiIdItem))
                                stSubStream[ch].RoiParam[j].RoiSwitch = nValue;
                            if (rep.FindMember(ndRoiLevel, nValue, &roiIdItem))
                                stSubStream[ch].RoiParam[j].ROILevel = nValue + 1;
#if !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_AX620__)
                            if (rep.FindMember(ndsubNonRoiFps, Transfer, &roiIdItem))
                                stSubStream[ch].RoiParam[j].ROIBgFrameRate = atoi(Transfer.c_str());
#endif

                            Rect_t stRect = {0};
                            const hl::json::Value &rectInfo = rep.FindMember(ndRect, bFind, &roiIdItem);
                            if (bFind && rectInfo.IsObject())
                            {
                                if (rep.FindMember(ndLeft, nValue, &rectInfo))
                                    stRect.X = nValue;
                                if (rep.FindMember(ndTop, nValue, &rectInfo))
                                    stRect.Y = nValue;
                                if (rep.FindMember(ndWidth, nValue, &rectInfo))
                                    stRect.Width = nValue;
                                if (rep.FindMember(ndHeight, nValue, &rectInfo))
                                    stRect.Height = nValue;
                            }

                            if (stSubStreamBp[ch].UseVideoTypePlus && stSubStream[ch].RoiParam[j].RoiSwitch)
                            {
                                mapMutualParam[ch] |= 1 << 30;
                            }

                            if ((stRect.X + stRect.Width > 704) || (stRect.Y + stRect.Height > 576))
                            {
                                return rep.SetRespond(0, "The request rectangle data error!");
                            }

                            ExchangleRect(ch, stRect, stSubStream[ch].RoiParam[j].Rect, RS_FALSE, RS_TRUE);
                        }
                    }

                    const hl::json::Value &mobileobjRoi = rep.FindMember(ndMobileStreamInfo, bFind, &objChannel);
                    if (MediaManage::IsChnSupportMobileStream(ch) && bFind && mobileobjRoi.IsObject())
                    {
                        for (int j = 0; j != 8; ++j)
                        {
                            const hl::json::Value &roiIdItem = rep.FindMember(vcNdRoiId[j], bFind, &mobileobjRoi);

                            if (rep.FindMember(ndRoiSwitch, nValue, &roiIdItem))
                                stMobileStream[ch].RoiParam[j].RoiSwitch = nValue;
                            if (rep.FindMember(ndRoiLevel, nValue, &roiIdItem))
                                stMobileStream[ch].RoiParam[j].ROILevel = nValue + 1;
#if !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_AX620__)
                            if (rep.FindMember(ndmobileNonRoiFps, Transfer, &roiIdItem))
                                stMobileStream[ch].RoiParam[j].ROIBgFrameRate = atoi(Transfer.c_str());
#endif

                            Rect_t stRect = {0};
                            const hl::json::Value &rectInfo = rep.FindMember(ndRect, bFind, &roiIdItem);
                            if (bFind && rectInfo.IsObject())
                            {
                                if (rep.FindMember(ndLeft, nValue, &rectInfo))
                                    stRect.X = nValue;
                                if (rep.FindMember(ndTop, nValue, &rectInfo))
                                    stRect.Y = nValue;
                                if (rep.FindMember(ndWidth, nValue, &rectInfo))
                                    stRect.Width = nValue;
                                if (rep.FindMember(ndHeight, nValue, &rectInfo))
                                    stRect.Height = nValue;
                            }

                            if (stMobileStreamBp[ch].UseVideoTypePlus && stMobileStream[ch].RoiParam[j].RoiSwitch)
                            {
                                mapMutualParam[ch] |= 1 << 30;
                            }

                            if ((stRect.X + stRect.Width > 704) || (stRect.Y + stRect.Height > 576))
                            {
                                return rep.SetRespond(0, "The request rectangle data error!");
                            }

                            ExchangleRect(ch, stRect, stMobileStream[ch].RoiParam[j].Rect, RS_FALSE, RS_TRUE);
                        }
                    }
                }

                if (rep.HasInValidMember())
                {
                    return rep.SetRespond(0, "The request data error!");
                }
            }

            
            if (mapMutualParam.size())
            {
                return rep.SetRespondForMutualFunc(ndChannel, 0, "Illegal Operation, aganist the intelligent mutual exclusion !", "part_failed", "illegal_operation", mapMutualParam, false, 400);
            }

            if (memcmp(stMainStream, stMainStreamBp, sizeof(stMainStream)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamBp, stMainStream, u32ChnParamBit);
            }

            if (memcmp(stSubStream, stSubStreamBp, sizeof(stSubStream)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStream, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamBp, stSubStream, u32ChnParamBit);
            }

            if (memcmp(stMobileStream, stMobileStreamBp, sizeof(stMobileStream)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStream, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamBp, stMobileStream, u32ChnParamBit);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeRoiConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Roi);
    }

    void action_getRoiConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Roi);
    }

    void action_setRoiConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Roi);
    }
#endif

    static void ConfigResFpsRange(int *minfps, int *maxfps, MENC_STREAM_TYPE_E streamType, ApiFixedNode<string, 8> &ndResolution, int chnID)
    {
        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        const IpcSysJsonPara::CameraParam_t *pCameraParam = NULL;
        GetStructPtrM(pCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        Size_t size{};
        char buf[32]{};
        string Transfer;

#ifdef _SUPPORT_STREAM_FOURTH_
        if (streamType == MENC_TYPE_FOURTHSTREAM)
        {
            streamType = MENC_TYPE_MOBILESTREAM;
        }
#endif

        for (const auto &pair : SensorManage::Instance()->GetResList(chnID, (MENC_STREAM_TYPE_E)streamType))
        {
            Resolution_E res = pair;

#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
            if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
                GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
                if (res == RES_QVGA && !pstCover[chnID][0].CoverEnable)
                {
                    continue;
                }
            }
#endif

            if (cpstFuncSwitch->FishEyeResolutionEnable == RS_TRUE &&
                ProductType::Instance()->GetProductTypeInfo()->sensorType[chnID] == SENSOR_OV12895_9M)
            {
                if (streamType == MENC_TYPE_SMALLSTREAM)
                {
                    if (pstMainStream[chnID].Resolution == RES_3840_3000)
                    {
                        if (res != RES_VGA && res != RES_960P)
                        {
                            continue;
                        }
                    }
                    else
                    {
                        if (res == RES_VGA || res == RES_960P)
                            continue;
                    }
                }
                else if (streamType == MENC_TYPE_MOBILESTREAM)
                {
                    if (pstMainStream[chnID].Resolution == RES_3840_3000)
                    {
                        if (res != RES_VGA)
                            continue;
                    }
                    else
                    {
                        if (res == RES_VGA)
                            continue;
                    }
                }
            }

            if (IsSupportCorridorMode(chnID) && ((pCamera[chnID].Rotate % 2) == 1) && (res == RES_QVGA))
            {
                continue;
            }

            size = GetImageSize(res);
            rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
            rs_sprintf_s(buf, sizeof(buf), "%d x %d", size.w, size.h);
            Transfer = buf;
            ndResolution.AddValue(Transfer, res);
            minfps[res] = 1;

            tvsystem_t eFormat = TS_PAL;
            if (pCameraParam[chnID].FlickerCtrl == 1)
            {
                eFormat = TS_NTSC;
            }

            maxfps[res] = MediaManage::GetStreamMaxFps(chnID, (MENC_STREAM_TYPE_E)streamType, eFormat, res);
        }
    }

    static void GetBitrateData(int s32Chn, MENC_STREAM_TYPE_E streamType, Resolution_E res, RS_BOOL isFishEye, void *BitrateData)
    {
        if (!BitrateData)
        {
            CDEBUG(DBG_COLOR_RED, "BitrateData is null");
            return;
        }

        if (isFishEye) 
        {
            
            switch (res)
            {
            case RES_FE_3000:
            {
                RS_S32 BitrateBuf[30] = {2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 4096, 4096,
                                         4096, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                         6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_9M:
            {
                RS_S32 BitrateBuf[30] = {2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 4096, 4096,
                                         4096, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                         6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_FE_2560:
            {
                RS_S32 BitrateBuf[30] = {1024, 1024, 1024, 1536, 1536, 2048, 2048, 2048, 2048, 2048,
                                         2048, 3072, 3072, 3072, 3072, 4096, 4096, 4096, 4096, 5120,
                                         5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144, 6144, 6144};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_FE_2160:
            {
                RS_S32 BitrateBuf[30] = {768, 768, 768, 1024, 1024, 1536, 1536, 1536, 2048, 2048,
                                         2048, 3072, 3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096,
                                         4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120, 5120, 5120};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_FE_1520:
            {
                RS_S32 BitrateBuf[30] = {384, 384, 384, 512, 512, 768, 768, 768, 1024, 1024,
                                         1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 2048,
                                         2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072, 3072, 3072};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_1080_1080_E:
            case RES_FE_1080:
            {
                RS_S32 BitrateBuf[30] = {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                         1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                         1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_FE_720:
            {
                RS_S32 BitrateBuf[30] = {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                         1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                         1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_FE_240:
            {
                RS_S32 BitrateBuf[30] = {128, 128, 128, 256, 256, 384, 384, 384, 512, 512,
                                         512, 512, 512, 512, 512, 768, 768, 768, 768, 768,
                                         768, 768, 768, 1024, 1024, 1024, 1024, 1024, 1024, 1024};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_FE_480:
            {
                RS_S32 BitrateBuf[30] = {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                         768, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1536,
                                         1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_FE_512:
            {
                RS_S32 BitrateBuf[30] = {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                         768, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1536,
                                         1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_3536_3536_E:
            case RES_3840_3000:
            {
                RS_S32 BitrateBuf[MAX_STREAM_FPS] = {2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072, 4096, 4096,
                                                     4096, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                     6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                     8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                     10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                     12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_960P:
            {
                RS_S32 BitrateBuf[MAX_STREAM_FPS] = {256, 256, 256, 256, 256, 512, 512, 512, 768, 768,
                                                     768, 1024, 1024, 1024, 1024, 1536, 1536, 1536, 1536, 1792,
                                                     1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                     2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                     2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                     4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_VGA:
            {
                RS_S32 BitrateBuf[MAX_STREAM_FPS] = {128, 128, 128, 256, 256, 256, 256, 256, 512, 512,
                                                     512, 512, 512, 512, 512, 768, 768, 768, 768, 768,
                                                     768, 768, 768, 768, 768, 768, 768, 768, 768, 768,
                                                     1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                     1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                     2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            default:
            {
                CDEBUG(DBG_COLOR_RED, "No resolution match, res = %d", res);
                break;
            }
            }
        }
        else
        {
            if (streamType == MENC_TYPE_BIGSTREAM)
            {
                switch (res)
                {
                case RES_D1:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {256, 256, 256, 256, 256, 512, 512, 512, 768, 768,
                                                         768, 1024, 1024, 1024, 1024, 1536, 1536, 1536, 1536, 1792,
                                                         1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
                case RES_VGA:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {256, 256, 256, 256, 256, 512, 512, 512, 768, 768,
                                                         768, 1024, 1024, 1024, 1024, 1536, 1536, 1536, 1536, 1792,
                                                         1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
                case RES_720P:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {256, 256, 256, 256, 256, 512, 512, 512, 768, 768,
                                                         768, 1024, 1024, 1024, 1024, 1536, 1536, 1536, 1536, 1792,
                                                         1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#if defined(_SUPPORT_DSENSOR_) // double sensor lwl
                case RES_3072_864:
#endif
                case RES_1080P:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {384, 384, 384, 512, 512, 768, 768, 768, 1024, 1024,
                                                         1024, 1280, 1280, 1280, 1280, 1792, 1792, 1792, 1792, 3072,
                                                         3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                         4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                         5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
                case RES_960P:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {256, 256, 256, 256, 256, 512, 512, 512, 768, 768,
                                                         768, 1024, 1024, 1024, 1024, 1536, 1536, 1536, 1536, 1792,
                                                         1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#if defined(_SUPPORT_DSENSOR_) // double sensor lwl
                case RES_3840_1080:
#endif
                case RES_3M:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                         1536, 1792, 1792, 1792, 1792, 2048, 2048, 2048, 2048, 3072,
                                                         3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                         4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
                case RES_5M:
#ifdef _SDK_SC338Q_64M_
                    // 220805
                    {
                        RS_S32 BitrateBuf[MAX_STREAM_FPS] = {1536, 1536, 1536, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                             3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                             6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                             8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                        rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                        break;
                    }
#elif defined(_SDK_SC339G_128M_)
                {
                    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_OS05A20)
                    {
                        RS_S32 BitrateBuf[MAX_STREAM_FPS] = {1536, 1536, 1536, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                             3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                             4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                             6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                             8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                        rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    }
                    else
                    {
                        RS_S32 BitrateBuf[MAX_STREAM_FPS] = {1536, 1536, 1536, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                             3072, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 6144,
                                                             6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                             8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                        rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    }
                    break;
                }
#elif defined(__PLATFORM_MTK_SSC327DE__)
                {
                    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC5235)
                    {
                        RS_S32 BitrateBuf[MAX_STREAM_FPS] = {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                             1536, 1792, 1792, 1792, 1792, 2048, 2048, 2048, 2048, 3072,
                                                             3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                             4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                             6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192};
                        rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    }
                    break;
                }
#else
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {1536, 1536, 1536, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         3072, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 6144,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                         8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#endif
#if defined(_SUPPORT_DSENSOR_) // double sensor lwl
                case RES_4096_1152:
#endif
                case RES_4M:
                case RES_JUNI_4M:
                case RES_2688_1520:
#if defined(_SDK_NT98529_)
                {
                    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC4210) 
                    {
                        RS_S32 BitrateBuf[MAX_STREAM_FPS] = {768, 768, 768, 1024, 1024, 1536, 1536, 1536, 1792, 1792,
                                                             1792, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 4096,
                                                             4096, 4096, 4096, 4096, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                        rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    }
                    else
                    {
                        RS_S32 BitrateBuf[MAX_STREAM_FPS] = {768, 768, 768, 1024, 1024, 1536, 1536, 1536, 1792, 1792,
                                                             1792, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 4096,
                                                             4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                             5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120,
                                                             6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                        rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    }
                    break;
                }
#elif defined(__PLATFORM_MTK_SSC327DE__)
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                         1536, 1792, 1792, 1792, 1792, 2048, 2048, 2048, 2048, 3072,
                                                         3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                         5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#else
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {768, 768, 768, 1024, 1024, 1536, 1536, 1536, 1792, 1792,
                                                         1792, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 4096,
                                                         4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                         5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#endif
                case RES_MINI_3M:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                         1536, 1792, 1792, 1792, 1792, 2048, 2048, 2048, 2048, 3072,
                                                         3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                         4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
                case RES_JUNI_3M:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                         1536, 1792, 1792, 1792, 1792, 2048, 2048, 2048, 2048, 3072,
                                                         3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                         4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#if defined(_SUPPORT_DSENSOR_) // double sensor lwl
                case RES_5120_1440:
                case RES_4608_1296:
#endif
                case RES_4K:
                case RES_12M:
#ifdef __PLATFORM_NT9852X__
                case RES_4512_2512:
#endif
#ifdef _SDK_SC338Q_64M_
                { 
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072, 4096, 4096,
                                                         4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                         6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                         8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                         10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                         12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#elif _SDK_NT98528_
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072, 4096, 4096,
                                                         4096, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                         10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                         12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#elif defined(_SDK_NT98529_)
                {
                    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_OV12895_12M ||
                        ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SP8235) 
                    {
                        RS_S32 BitrateBuf[MAX_STREAM_FPS] = {2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072, 4096, 4096,
                                                             4096, 4096, 4096, 4096, 4096, 6144, 6144, 6144, 6144, 6144,
                                                             6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                             10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                             12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384};
                        rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    }
                    else
                    {
                        RS_S32 BitrateBuf[MAX_STREAM_FPS] = {2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072, 4096, 4096,
                                                             4096, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                             6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                             8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                             10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                             12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384};
                        rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    }
                    break;
                }
#else
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072, 4096, 4096,
                                                         4096, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                         8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                         10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                         12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#endif
                case RES_JUNI_5M:
                case RES_WQHD_5M:
                case RES_MSTAR_JUNI_5M:
#ifdef _SDK_SC338Q_64M_
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {1536, 1536, 1536, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                         8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#elif defined(_SDK_NT98525_) || defined(_SDK_SC30KQ_128M_)
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {1536, 1536, 1536, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                         4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                         8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#else
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {1536, 1536, 1536, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         3072, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 6144,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                         8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                         8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#endif
                default:
                {
                    CDEBUG(DBG_COLOR_RED, "No resolution match, res = %d", res);
                    break;
                }
                }
            }
            else if (streamType == MENC_TYPE_SMALLSTREAM || streamType == MENC_TYPE_MOBILESTREAM)
            {
                switch (res)
                {
                case RES_1080P:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {384, 384, 384, 512, 512, 768, 768, 768, 1024, 1024,
                                                         1024, 1024, 1024, 1024, 1024, 1792, 1792, 1792, 1792, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         3072, 3072, 3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096,
                                                         4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#if defined(_SUPPORT_DSENSOR_) // double sensor lwl
                case RES_2048_576:
#endif
                case RES_720P:
#ifdef __PLATFORM_NT9852X__
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {256, 256, 256, 256, 256, 512, 512, 512, 1024, 1024,
                                                         1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                         1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                         2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#else
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {256, 256, 256, 256, 256, 512, 512, 512, 1024, 1024,
                                                         1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                         1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                         2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                         2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                         4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#endif
                case RES_D1:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {128, 128, 128, 256, 256, 256, 256, 256, 512, 512,
                                                         512, 512, 512, 512, 512, 768, 768, 768, 768, 768,
                                                         768, 768, 768, 768, 768, 768, 768, 768, 768, 768,
                                                         1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                         1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                         2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#if defined(_SUPPORT_DSENSOR_) // double sensor lwl
                case RES_1536_432:
#endif
                case RES_VGA:
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {128, 128, 128, 256, 256, 256, 256, 256, 512, 512,
                                                         512, 512, 512, 512, 512, 512, 512, 512, 512, 512,
                                                         512, 512, 512, 512, 512, 512, 512, 512, 512, 512,
                                                         1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                         1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                         2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#if defined(_SUPPORT_DSENSOR_) // double sensor lwl
                case RES_1024_288:
#endif
#ifdef _SUPPORT_THERMAL_
                case RES_256_192:
#endif
                case RES_QVGA:
#if defined(__PLATFORM_MTK_SSC327DE__)
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {128, 128, 128, 128, 128, 128, 128, 128, 256, 256,
                                                         256, 256, 256, 256, 256, 256, 256, 256, 256, 256,
                                                         256, 256, 256, 256, 256, 256, 256, 256, 256, 256,
                                                         512, 512, 512, 512, 512, 768, 768, 768, 768, 768,
                                                         1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                         1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#else
                {
                    RS_S32 BitrateBuf[MAX_STREAM_FPS] = {128, 128, 128, 128, 128, 128, 128, 128, 256, 256,
                                                         256, 256, 256, 256, 256, 256, 256, 256, 256, 512,
                                                         512, 512, 512, 512, 512, 512, 512, 512, 512, 512,
                                                         768, 768, 768, 768, 768, 768, 768, 768, 768, 768,
                                                         1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                         1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536};
                    rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                    break;
                }
#endif
                default:
                {
                    CDEBUG(DBG_COLOR_RED, "No resolution match, res = %d", res);
                    break;
                }
                }
            }
        }
    }

#ifdef _SUPPORT_URMET_BITRATE_
    static void GetBitrateData(MENC_STREAM_TYPE_E streamType, Resolution_E res, RS_BOOL isFishEye, RS_S32 BitrateData[VT_MAX][MAX_STREAM_FPS])
    {
        if (streamType == MENC_TYPE_BIGSTREAM)
        {
            switch (res)
            {
            case RES_D1:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048}};
                rs_memcpy_s(BitrateData, sizeof(BitrateBuf), BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_720P:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096}};
                rs_memcpy_s(BitrateData, sizeof(BitrateBuf), BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_1080P:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{768, 768, 768, 1024, 1024, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 2048, 2048, 2048, 2048, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144},
                                                             {384, 384, 384, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1664, 1664, 1664, 1664, 2048,
                                                              2048, 2048, 2048, 2560, 2560, 2560, 2560, 2560, 2560, 2560,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144},
                                                             {768, 768, 768, 1024, 1024, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 2048, 2048, 2048, 2048, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144},
                                                             {768, 768, 768, 1024, 1024, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 2048, 2048, 2048, 2048, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144},
                                                             {384, 384, 384, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1664, 1664, 1664, 1664, 2048,
                                                              2048, 2048, 2048, 2560, 2560, 2560, 2560, 2560, 2560, 2560,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144}};
                rs_memcpy_s(BitrateData, sizeof(BitrateBuf), BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_960P:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096}};
                rs_memcpy_s(BitrateData, sizeof(BitrateBuf), BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_3M:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{768, 768, 768, 1536, 1536, 2304, 2304, 2304, 3072, 3072,
                                                              3072, 3840, 3840, 3840, 3840, 4680, 4680, 4680, 4680, 5376,
                                                              5376, 5376, 5376, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192},
                                                             {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 1792, 1792, 1792, 1792, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {768, 768, 768, 1536, 1536, 2304, 2304, 2304, 3072, 3072,
                                                              3072, 3840, 3840, 3840, 3840, 4680, 4680, 4680, 4680, 5376,
                                                              5376, 5376, 5376, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192},
                                                             {768, 768, 768, 1536, 1536, 2304, 2304, 2304, 3072, 3072,
                                                              3072, 3840, 3840, 3840, 3840, 4680, 4680, 4680, 4680, 5376,
                                                              5376, 5376, 5376, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192},
                                                             {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 1792, 1792, 1792, 1792, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096}};
                rs_memcpy_s(BitrateData, sizeof(BitrateBuf), BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_5M:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{2048, 2048, 2048, 3072, 3072, 4096, 4096, 4096, 5120, 5120,
                                                              5120, 6144, 6144, 6144, 6144, 7168, 7168, 7168, 7168, 8192,
                                                              8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {1536, 1536, 1536, 2048, 2048, 2560, 2560, 2560, 3328, 3328,
                                                              3328, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 6144,
                                                              6144, 6144, 6144, 7168, 7168, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {2048, 2048, 2048, 3072, 3072, 4096, 4096, 4096, 5120, 5120,
                                                              5120, 6144, 6144, 6144, 6144, 7168, 7168, 7168, 7168, 8192,
                                                              8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {2048, 2048, 2048, 3072, 3072, 4096, 4096, 4096, 5120, 5120,
                                                              5120, 6144, 6144, 6144, 6144, 7168, 7168, 7168, 7168, 8192,
                                                              8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {1536, 1536, 1536, 2048, 2048, 2560, 2560, 2560, 3328, 3328,
                                                              3328, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 6144,
                                                              6144, 6144, 6144, 7168, 7168, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192}};
                rs_memcpy_s(BitrateData, sizeof(BitrateBuf), BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_4M:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{1024, 1024, 1024, 2048, 2048, 3072, 3072, 3072, 4096, 4096,
                                                              4096, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 7168,
                                                              7168, 7168, 7168, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {768, 768, 768, 1024, 1024, 1536, 1536, 1536, 2048, 2048,
                                                              2048, 2560, 2560, 2560, 2560, 3328, 3328, 3328, 3328, 4096,
                                                              4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {1024, 1024, 1024, 2048, 2048, 3072, 3072, 3072, 4096, 4096,
                                                              4096, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 7168,
                                                              7168, 7168, 7168, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {1024, 1024, 1024, 2048, 2048, 3072, 3072, 3072, 4096, 4096,
                                                              4096, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 7168,
                                                              7168, 7168, 7168, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {768, 768, 768, 1024, 1024, 1536, 1536, 1536, 2048, 2048,
                                                              2048, 2560, 2560, 2560, 2560, 3328, 3328, 3328, 3328, 4096,
                                                              4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192}};
                rs_memcpy_s(BitrateData, sizeof(BitrateBuf), BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_MINI_3M:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{768, 768, 768, 1536, 1536, 2304, 2304, 2304, 3072, 3072,
                                                              3072, 3840, 3840, 3840, 3840, 4680, 4680, 4680, 4680, 5376,
                                                              5376, 5376, 5376, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192},
                                                             {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 1792, 1792, 1792, 1792, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {768, 768, 768, 1536, 1536, 2304, 2304, 2304, 3072, 3072,
                                                              3072, 3840, 3840, 3840, 3840, 4680, 4680, 4680, 4680, 5376,
                                                              5376, 5376, 5376, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192},
                                                             {768, 768, 768, 1536, 1536, 2304, 2304, 2304, 3072, 3072,
                                                              3072, 3840, 3840, 3840, 3840, 4680, 4680, 4680, 4680, 5376,
                                                              5376, 5376, 5376, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192},
                                                             {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 1792, 1792, 1792, 1792, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096}};
                rs_memcpy_s(BitrateData, sizeof(BitrateBuf), BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_JUNI_3M:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{768, 768, 768, 1536, 1536, 2304, 2304, 2304, 3072, 3072,
                                                              3072, 3840, 3840, 3840, 3840, 4680, 4680, 4680, 4680, 5376,
                                                              5376, 5376, 5376, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192},
                                                             {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 1792, 1792, 1792, 1792, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {768, 768, 768, 1536, 1536, 2304, 2304, 2304, 3072, 3072,
                                                              3072, 3840, 3840, 3840, 3840, 4680, 4680, 4680, 4680, 5376,
                                                              5376, 5376, 5376, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192},
                                                             {768, 768, 768, 1536, 1536, 2304, 2304, 2304, 3072, 3072,
                                                              3072, 3840, 3840, 3840, 3840, 4680, 4680, 4680, 4680, 5376,
                                                              5376, 5376, 5376, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192},
                                                             {512, 512, 512, 768, 768, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 1792, 1792, 1792, 1792, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584, 3584,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096}};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_4K:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{3072, 3072, 3072, 4096, 4096, 5120, 5120, 5120, 6144, 6144,
                                                              6144, 7168, 7168, 7168, 7168, 8192, 8192, 8192, 8192, 10240,
                                                              10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288, 12288, 12288,
                                                              8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                              12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384},
                                                             {2048, 2048, 2048, 2560, 2560, 3328, 3328, 3328, 4096, 4096,
                                                              4096, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 7168,
                                                              7168, 7168, 7168, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                              12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384},
                                                             {3072, 3072, 3072, 4096, 4096, 5120, 5120, 5120, 6144, 6144,
                                                              6144, 7168, 7168, 7168, 7168, 8192, 8192, 8192, 8192, 10240,
                                                              10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288, 12288, 12288,
                                                              8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                              12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384},
                                                             {3072, 3072, 3072, 4096, 4096, 5120, 5120, 5120, 6144, 6144,
                                                              6144, 7168, 7168, 7168, 7168, 8192, 8192, 8192, 8192, 10240,
                                                              10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288, 12288, 12288,
                                                              8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                              12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384},
                                                             {2048, 2048, 2048, 2560, 2560, 3328, 3328, 3328, 4096, 4096,
                                                              4096, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 7168,
                                                              7168, 7168, 7168, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288,
                                                              12288, 12288, 12288, 12288, 12288, 16384, 16384, 16384, 16384, 16384}};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_JUNI_5M:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{2048, 2048, 2048, 3072, 3072, 4096, 4096, 4096, 5120, 5120,
                                                              5120, 6144, 6144, 6144, 6144, 7168, 7168, 7168, 7168, 8192,
                                                              8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {1536, 1536, 1536, 2048, 2048, 2560, 2560, 2560, 3328, 3328,
                                                              3328, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 6144,
                                                              6144, 6144, 6144, 7168, 7168, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {2048, 2048, 2048, 3072, 3072, 4096, 4096, 4096, 5120, 5120,
                                                              5120, 6144, 6144, 6144, 6144, 7168, 7168, 7168, 7168, 8192,
                                                              8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {2048, 2048, 2048, 3072, 3072, 4096, 4096, 4096, 5120, 5120,
                                                              5120, 6144, 6144, 6144, 6144, 7168, 7168, 7168, 7168, 8192,
                                                              8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240, 10240,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192},
                                                             {1536, 1536, 1536, 2048, 2048, 2560, 2560, 2560, 3328, 3328,
                                                              3328, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 6144,
                                                              6144, 6144, 6144, 7168, 7168, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192,
                                                              8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192, 8192}};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            default:
            {
                CDEBUG(DBG_COLOR_RED, "No resolution match, res = %d", res);
                break;
            }
            }
        }
        else if (streamType == MENC_TYPE_SMALLSTREAM || streamType == MENC_TYPE_MOBILESTREAM)
        {
            switch (res)
            {
            case RES_1080P:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{768, 768, 768, 1024, 1024, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 2048, 2048, 2048, 2048, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144},
                                                             {384, 384, 384, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1792, 1792, 1792, 1792, 3072,
                                                              3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144},
                                                             {768, 768, 768, 1024, 1024, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 2048, 2048, 2048, 2048, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144},
                                                             {768, 768, 768, 1024, 1024, 1280, 1280, 1280, 1536, 1536,
                                                              1536, 2048, 2048, 2048, 2048, 2560, 2560, 2560, 2560, 3072,
                                                              3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144},
                                                             {384, 384, 384, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1792, 1792, 1792, 1792, 3072,
                                                              3072, 3072, 3072, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                                                              4096, 4096, 4096, 4096, 4096, 5120, 5120, 5120, 5120, 5120,
                                                              5120, 5120, 5120, 5120, 5120, 6144, 6144, 6144, 6144, 6144,
                                                              6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144, 6144}};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_720P:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},
                                                             {256, 256, 256, 512, 512, 768, 768, 768, 1024, 1024,
                                                              1024, 1280, 1280, 1280, 1280, 1536, 1536, 1536, 1536, 1792,
                                                              1792, 1792, 1792, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
                                                              2048, 2048, 2048, 2048, 2048, 3072, 3072, 3072, 3072, 3072,
                                                              4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096}};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_D1:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048}};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_VGA:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048},
                                                             {256, 256, 256, 384, 384, 512, 512, 512, 768, 768,
                                                              768, 1024, 1024, 1024, 1024, 1280, 1280, 1280, 1280, 1536,
                                                              1536, 1536, 1536, 1792, 1792, 1792, 1792, 1792, 1792, 1792,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536,
                                                              2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048}};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            case RES_QVGA:
            {
                RS_S32 BitrateBuf[VT_MAX][MAX_STREAM_FPS] = {{128, 128, 128, 256, 256, 384, 384, 384, 512, 512,
                                                              512, 640, 640, 640, 640, 768, 768, 768, 768, 896,
                                                              896, 896, 896, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              768, 768, 768, 768, 768, 768, 768, 768, 768, 768,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536},
                                                             {128, 128, 128, 256, 256, 384, 384, 384, 512, 512,
                                                              512, 640, 640, 640, 640, 768, 768, 768, 768, 896,
                                                              896, 896, 896, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              768, 768, 768, 768, 768, 768, 768, 768, 768, 768,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536},
                                                             {128, 128, 128, 256, 256, 384, 384, 384, 512, 512,
                                                              512, 640, 640, 640, 640, 768, 768, 768, 768, 896,
                                                              896, 896, 896, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              768, 768, 768, 768, 768, 768, 768, 768, 768, 768,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536},
                                                             {128, 128, 128, 256, 256, 384, 384, 384, 512, 512,
                                                              512, 640, 640, 640, 640, 768, 768, 768, 768, 896,
                                                              896, 896, 896, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              768, 768, 768, 768, 768, 768, 768, 768, 768, 768,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536},
                                                             {128, 128, 128, 256, 256, 384, 384, 384, 512, 512,
                                                              512, 640, 640, 640, 640, 768, 768, 768, 768, 896,
                                                              896, 896, 896, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              768, 768, 768, 768, 768, 768, 768, 768, 768, 768,
                                                              1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024,
                                                              1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536, 1536}};
                rs_memcpy_s((RS_S32 *)BitrateData, sizeof(BitrateBuf), (RS_S32 *)BitrateBuf, sizeof(BitrateBuf));
                break;
            }
            default:
            {
                CDEBUG(DBG_COLOR_RED, "No resolution match, res = %d", res);
                break;
            }
            }
        }
    }
#endif

#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_NT9852X__) || \
    defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_NT9856X__) || defined(__PLATFORM_MTK_SSC379G__)
    static bool RoiSwitchJudge(int s32Chn, MENC_STREAM_TYPE_E streamType)
    {
        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
        const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
        GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
        const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
        GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
#ifdef _SUPPORT_STREAM_FOURTH_
        const IpcSysJsonPara::MobileStreamParam_t *pstFourthStream = NULL;
        GetStructPtrM(pstFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
#endif

        const IpcSysJsonPara::RoiParam_t *pRoiParam = NULL;
        if (streamType == MENC_TYPE_BIGSTREAM)
        {
            pRoiParam = pstMainStream[s32Chn].RoiParam;
        }
        else if (streamType == MENC_TYPE_SMALLSTREAM)
        {
            pRoiParam = pstSubStream[s32Chn].RoiParam;
        }
        else if (streamType == MENC_TYPE_MOBILESTREAM)
        {
            pRoiParam = pstMobileStream[s32Chn].RoiParam;
        }
#ifdef _SUPPORT_STREAM_FOURTH_
        else if (streamType == MENC_TYPE_FOURTHSTREAM)
        {
            pRoiParam = pstFourthStream[s32Chn].RoiParam;
        }
#endif
        for (int i = 0; i < 8; i++)
        {
            if (pRoiParam[i].RoiSwitch)
                return true;
        }
        return false;
    }
#endif

    void action_streamConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,
                             const std::string &sid, ACTION_TYPE type, MENC_STREAM_TYPE_E streamType)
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

        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        const IpcSysJsonPara::CameraParam_t *pstCameraParam = NULL;
        GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");

        Size_t size = {0};
        RS_S8 ResStr[16] = {0};
        bool bFind = false;
        string Transfer;
        int nValue = 0;
        unsigned int u32ChnParamBit = 0;
        RS_U8 Func_Shield_H265 = 0;
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);

        ApiArrayNode ndStreamInfo("streaminfo", 0, 4); /** Full_Frame_Rate info **/
        ApiObjectNode ndStreamInfoItem("");
        ApiNode<bool> ndMobileStreamEnable("enable_stream");
#ifdef _SUPPORT_STREAM_FOURTH_
        ApiNode<bool> ndFourthStreamEnable("enable_stream");
#endif
        ApiRangeNode<int> ndFps("fps", 1, MAX_STREAM_FPS);
        ApiFixedNode<string, 8> ndResolution("resolution");
        ApiFixedNode<string, 5> ndVideoEncodeType("video_encode_type");
        ndVideoEncodeType.AddValue("H.264", 0);
#ifdef _SUPPORT_CUSTOM_CONFIG_
        Func_Shield_H265 = cpstFuncSwitch->Func_Shield_H265;
#endif

        if (!Func_Shield_H265)
        {
            ndVideoEncodeType.AddValue("H.265", 1);
        }

#if !defined(__PLATFORM_MTK_SSC335X__) && !defined(__PLATFORM_NT9856X__)
        if (streamType == MENC_TYPE_SMALLSTREAM)
        {
            ndVideoEncodeType.AddValue("MJPEG", 2);
        }
#endif

        if (cpstFuncSwitch->VirtualIFrameEnable)
        {
            ndVideoEncodeType.AddValue("H.264+", 3);
            ndVideoEncodeType.AddValue("H.265+", 4);
        }

        ApiFixedNode<string, 3> ndVideoEncodeLevel("video_encode_level");
        ndVideoEncodeLevel.AddValue("Baseline", 0);
        ndVideoEncodeLevel.AddValue("MainProfile", 1);
        ndVideoEncodeLevel.AddValue("HighProfile", 2);
        ApiFixedNode<string, 1> ndVideoEncodeResRange("video_encode_type_resolution_range");
        ApiFixedNode<string, 1> ndH265EncodeLevel("video_encode_level", list_of("MainProfile"), false, 0);
        ApiFixedNode<string, 3> ndH264EncodeLevel("video_encode_level", list_of("Baseline")("MainProfile")("HighProfile"), false, 0);
        ApiFixedNode<string, 1> ndMJPEGEncodeLevel("video_encode_level", list_of(""), false, 0);
        ApiFixedNode<string, 2> ndBitrateControl("bitrate_control", list_of("CBR")("VBR"), false, 0);
        ApiFixedNode<string, 6> ndVideoQuality("video_quality", list_of("Lowest")("Lower")("Low")("Medium")("Higher")("Highest"), false, 0);
        ApiFixedNode<string, 2> ndBitrateMode("bitrate_mode", list_of("Predefined")("UserDefined"), false, 0);
        /*   （  327DE）：noticeRule_1
        1、  264/265  264+/265+      
        2、 264+/265+           （   、video code level，code type）              

 
        1、 264/265   264+/265+   264+/265+   264/265              */
        ApiFixedNode<string, 2> ndIsneedNotice("codeparam_setting_notice", list_of("noticeRule_1")("noticeRule_2"), false, 0);

        vector<string> strBitrateList;
        if (streamType == MENC_TYPE_BIGSTREAM)
        {
            strBitrateList = GetMainStreamBitrateList();
        }
        else
        {
            strBitrateList = GetSubStreamBitrateList();
        }

        ApiRangeNode<int> ndBitrate("bitrate", 8, 100000);
        ApiRangeNode<int> ndCustBitrate("custom_bitrate", 8, 100000);
        ApiObjectNode ndBitrateDefaultValInfo("bitrate_default");
        ApiNode<bool> ndAudio("audio");
        ApiRangeNode<int> ndIFrameInterval("i_frame_interval", 1, MAX_STREAM_FPS * 4);
        ApiFixedNode<string, 1> ndOperType("oper_type", list_of("get_default_data"), false, 0);

        RS_S8 const *EncodeStr[] = {"H.264", "H.265", "MJPEG", "H.264+", "H.265+"};
        int minfps[RES_MAX] = {0}, maxfps[RES_MAX] = {0};
        vector<string> vcBitrate;
#ifndef _SUPPORT_URMET_BITRATE_
        RS_S32 MaxBitrateRange = MAIN_BITRATE_8192k;
#endif

        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);

        const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
        GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);

        const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
        GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);

#ifdef _SUPPORT_STREAM_FOURTH_
        const IpcSysJsonPara::MobileStreamParam_t *pstFourthStream = NULL;
        GetStructPtrM(pstFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
#endif
        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        ApiRangeNode<int> ndtimeout("default_timeout", 0, 65536);

        if (type == ACTION_RANGE)
        {
            int tempStreamType = streamType;

#ifdef _SUPPORT_STREAM_FOURTH_
            if (streamType == MENC_TYPE_FOURTHSTREAM)
            {
                tempStreamType = MENC_TYPE_MOBILESTREAM;
            }
#endif

            hl::json::Value objChannel(hl::json::kObjectType);
            rep.AddMember(ndMaxChannel, GetMaxChnNum());

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                
#if defined(_SUPPORT_THERMAL_) && defined(__PLATFORM_NT9852X__)
                if (ch < MAX_OPTICAL_CHN_NUM)
                {
                    ndResolution.Clear();
                    ConfigResFpsRange(minfps, maxfps, streamType, ndResolution, ch);
                }
                else
                {
                    if (streamType == MENC_TYPE_MOBILESTREAM)
                    {
                        continue;
                    }
                    ndResolution.Clear();
                    ConfigResFpsRange(minfps, maxfps, streamType, ndResolution, ch);
                }
#else
                ndResolution.Clear();
                ConfigResFpsRange(minfps, maxfps, streamType, ndResolution, ch);
#endif

                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);

                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
                if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
                {
                    rep.AddMember(ndtimeout, 60000); // ms
                }
#endif

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);
                hl::json::Value &streamInfop = rep.AddItemsMemberRange(ndStreamInfo, &channelItem);
                hl::json::Value &streamItem = rep.AddItemsMemberRange(ndStreamInfoItem, &streamInfop);
                rep.AddMemberRange(ndResolution, &streamItem);

                hl::json::Value &retFps = rep.AddMemberRange(ndFps, &streamItem, "Each range {min,max} corresponds to one resolution.", "", AutoReply::MODE_RW, false);
                IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
                GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);

                std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(ch, (MENC_STREAM_TYPE_E)tempStreamType);

                for (const auto &pair : vResList)
                {
                    hl::json::Value ftpArray(rapidjson::kArrayType);
                    Resolution_E res = pair;

#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
                    if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
                    {
                        if (res == RES_QVGA && !pstCover[ch][0].CoverEnable)
                        {
                            continue;
                        }
                    }
#endif

                    if (cpstFuncSwitch->FishEyeResolutionEnable == RS_TRUE &&
                        ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] == SENSOR_OV12895_9M)
                    {
                        if (streamType == MENC_TYPE_SMALLSTREAM)
                        {
                            if (pstMainStream[ch].Resolution == RES_3840_3000)
                            {
                                if (res != RES_VGA && res != RES_960P)
                                {
                                    continue;
                                }
                            }
                            else
                            {
                                if (res == RES_VGA || res == RES_960P)
                                    continue;
                            }
                        }
                        else if (streamType == MENC_TYPE_MOBILESTREAM)
                        {
                            if (pstMainStream[ch].Resolution == RES_3840_3000)
                            {
                                if (res != RES_VGA)
                                    continue;
                            }
                            else
                            {
                                if (res == RES_VGA)
                                    continue;
                            }
                        }
                    }

                    if (IsSupportCorridorMode(ch) && ((pCamera[ch].Rotate % 2) == 1) && (res == RES_QVGA))
                    {
                        continue;
                    }

                    for (int i = minfps[res]; i <= maxfps[res]; ++i)
                    {
                        ftpArray.PushBack(i, rep.GetDoc().GetAllocator());
                    }

                    rep.AddMemberValueRange(ndFps, ftpArray, &retFps);
                }

                vcBitrate.clear();

                for (RS_S32 j = 0; j < vResList.size() && j < 8; ++j)
                {
                    string strBitrate;
                    UINT bitrateUseFlag = 0;

                    if (streamType == MENC_TYPE_BIGSTREAM)
                    {
#ifdef _SUPPORT_URMET_BITRATE_
#if defined(_SDK_SC339G_128M_)
                        for (RS_S32 k = MAIN_BITRATE_256k; k <= MAIN_BITRATE_12288k; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = MAIN_BITRATE_256k; k <= MAIN_BITRATE_8192k; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif
#elif defined(__PLATFORM_NT9856X__)
						for (RS_S32 k = MAIN_BITRATE_1024k; k <= MAIN_BITRATE_6144k; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
						SET_BIT_UNINT(&bitrateUseFlag, MAIN_BITRATE_3072k);

#else /* not _SUPPORT_URMET_BITRATE_ */
                        if ((cpstFuncSwitch->FishEyeEnable || cpstFuncSwitch->IPC4KEnable || cpstFuncSwitch->FishEyeResolutionEnable))
                        {
                        #if defined(__PLATFORM_NT9853X__)
                            const IpcSysJsonPara::FishEyeParam_t *pstFishEyeParam = NULL;
                            GetStructPtrM(pstFishEyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
                            if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
                            {
                                if(pstFishEyeParam->DisplayMode == 5)
                                {
                                    pSessionManage()->setUserIntData(sid, MAIN_BITRATE_6144k, SUDT_STREAM_maxBitrate);
                                }
                                else if(pstFishEyeParam->DisplayMode == 4)
                                {
                                    pSessionManage()->setUserIntData(sid, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate);
                                }
                                else if(pstFishEyeParam->DisplayMode == 6)
                                {
                                    if(ch == 0)
                                        pSessionManage()->setUserIntData(sid, MAIN_BITRATE_16384k, SUDT_STREAM_maxBitrate);
                                    else
                                        pSessionManage()->setUserIntData(sid, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate);
                                }
                            }
                            else
                            {
                                pSessionManage()->setUserIntData(sid, MAIN_BITRATE_16384k, SUDT_STREAM_maxBitrate);
                            }
                        #else
                                pSessionManage()->setUserIntData(sid, MAIN_BITRATE_16384k, SUDT_STREAM_maxBitrate); 
                        #endif 
                        }
                        else
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, MAIN_BITRATE_3072k);
                        }

#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_)
                        pSessionManage()->setUserIntData(sid, MAIN_BITRATE_4096k, SUDT_STREAM_maxBitrate);
#endif

                        #if defined(__PLATFORM_NT9853X__)
                        const IpcSysJsonPara::FishEyeParam_t *pstFishEyeParam = NULL;
                        GetStructPtrM(pstFishEyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
                        if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
                        {
                            if(pstFishEyeParam->DisplayMode == 5)
                            {
                                pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_6144k, SUDT_STREAM_maxBitrate);
                            }
                            else if(pstFishEyeParam->DisplayMode == 4)
                            {
                                pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate);
                            }
                            else if(pstFishEyeParam->DisplayMode == 6)
                            {
                                if(ch == 0)
                                    pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_16384k, SUDT_STREAM_maxBitrate);
                                else
                                    pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate);
                            }
                        }
                        else
                        {
                            pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate);
                        }
                        #else
                        pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate);
                        #endif


                        for (RS_S32 k = MAIN_BITRATE_256k; k <= MaxBitrateRange; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif
                    }
                    else if (streamType == MENC_TYPE_SMALLSTREAM)
                    {
#ifdef _SUPPORT_URMET_BITRATE_
                        for (RS_S32 k = SUB_BITRATE_64k; k <= SUB_BITRATE_2048k; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#elif defined(__PLATFORM_NT9856X__)
						for (RS_S32 k = SUB_BITRATE_256k; k <= SUB_BITRATE_2048k; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_)
                        for (RS_S32 k = SUB_BITRATE_128k; k <= SUB_BITRATE_1024k; ++k)
#else
                        for (RS_S32 k = SUB_BITRATE_128k; k <= SUB_BITRATE_4096k; ++k)
#endif
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif
                    }
                    else if (streamType == MENC_TYPE_MOBILESTREAM)
                    {
#ifdef _SUPPORT_URMET_BITRATE_
                        for (RS_S32 k = SUB_BITRATE_64k; k <= SUB_BITRATE_2048k; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
#if defined(__PLATFORM_NT9852X__)
                        for (RS_S32 k = SUB_BITRATE_16k; k <= SUB_BITRATE_1536k; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = SUB_BITRATE_8k; k <= SUB_BITRATE_1536k; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif
#endif
                    }
#ifdef _SUPPORT_STREAM_FOURTH_
                    else if (streamType == MENC_TYPE_FOURTHSTREAM)
                    {
#ifdef _SUPPORT_URMET_BITRATE_
                        for (RS_S32 k = SUB_BITRATE_64k; k <= SUB_BITRATE_2048k; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = SUB_BITRATE_8k; k <= SUB_BITRATE_1536k; ++k)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif
                    }
#endif

                    if (streamType == MENC_TYPE_BIGSTREAM)
                    {
                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
#ifdef _SUPPORT_URMET_BITRATE_
                            strBitrate += strBitrateList[k] + ",";
#else
                            if (28 < strBitrateList.size())
                            {
                                if (k == 22 && (bitrateUseFlag & (0x1 << 28)))
                                {
                                    strBitrate += strBitrateList[28] + ",";
                                }

                                if (k == 25 && (bitrateUseFlag & (0x1 << 30)))
                                {
                                    strBitrate += strBitrateList[30] + ",";
                                }
                            }

                            if (k != 28 && k != 30 && bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
#endif
                        }
                    }
                    else
                    {
                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
                            if (bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
                        }
                    }

                    if (strBitrate.length() > 0)
                    {
                        vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                    }
                }

                 
                hl::json::Value &BitrateDefaultValItem = rep.AddMemberRange(ndBitrateDefaultValInfo, &streamItem);

                for (const auto &pair : vResList)
                {
                    Resolution_E res = pair;

                    size = GetImageSize(res);

                    rs_memset_s(ResStr, sizeof(ResStr), 0, sizeof(ResStr));
                    rs_sprintf_s(ResStr, sizeof(ResStr), "%d x %d", size.w, size.h);

                    Transfer = ResStr;

                    ApiObjectNode ndBitrateResInfo(Transfer);
                    hl::json::Value &BitrateResItem = rep.AddItemsMemberRange(ndBitrateResInfo, &BitrateDefaultValItem);

#ifndef _SUPPORT_URMET_BITRATE_
                    RS_S32 BitrateData[MAX_STREAM_FPS] = {0};
                    GetBitrateData(ch, (MENC_STREAM_TYPE_E)tempStreamType, res, cpstFuncSwitch->FishEyeResolutionEnable, BitrateData);
#else
                    RS_S32 UrmetBitrateData[VT_MAX][MAX_STREAM_FPS] = {0};
                    GetBitrateData((MENC_STREAM_TYPE_E)tempStreamType, res, cpstFuncSwitch->FishEyeResolutionEnable, UrmetBitrateData);
#endif

                    for (RS_S32 t = minfps[res] - 1; t < maxfps[res]; t++) 
                    {
                        RS_S8 FpsStr[8] = {0};
                        rs_memset_s(FpsStr, sizeof(FpsStr), 0, sizeof(FpsStr));
                        rs_sprintf_s(FpsStr, sizeof(FpsStr), "%d", t + 1); 
                        Transfer = FpsStr;

#ifndef _SUPPORT_URMET_BITRATE_
                        ApiRangeNode<int> ndBitrateFpsInfo(Transfer, 8, 100000);
                        ndBitrateFpsInfo.SetDefaultValue(BitrateData[t]);
                        rep.AddItemsMemberRange(ndBitrateFpsInfo, &BitrateResItem, "", "", AutoReply::MODE_R, true, true);
#else
                        ApiObjectNode ndUrmetBitrateFpsInfo(Transfer);
                        hl::json::Value &BitrateFpsItem = rep.AddItemsMemberRange(ndUrmetBitrateFpsInfo, &BitrateResItem);

                        for (int m = 0; m < ndVideoEncodeType.GetUseCount(); m++)
                        {
                            ndVideoEncodeType.GetDstValueByIndex(m, Transfer);
                            ApiRangeNode<int> ndBitrateVideoEncodeInfo(Transfer, 8, 100000);
#if defined(SUPPORT_VE_VIRTUAL_I)
                            if (tempStreamType != MENC_TYPE_SMALLSTREAM && m > 1)
                            {
                                ndBitrateVideoEncodeInfo.SetDefaultValue(UrmetBitrateData[m + 1][t]);
                            }
                            else
#endif
                            {
                                ndBitrateVideoEncodeInfo.SetDefaultValue(UrmetBitrateData[m][t]);
                            }

                            rep.AddItemsMemberRange(ndBitrateVideoEncodeInfo, &BitrateFpsItem, "", "", AutoReply::MODE_R, true, true);
                        }
#endif
                    }
                }

                hl::json::Value &retBitrate = rep.AddMemberRange(ndBitrate, &streamItem, "Each range corresponds to one resolution.", "", AutoReply::MODE_RW, false);
                ndCustBitrate.SetDefaultValue(4096);
                hl::json::Value &retCustBitrate = rep.AddMemberRange(ndCustBitrate, &streamItem, "Each range {min,max} corresponds to one resolution.", "", AutoReply::MODE_RW, false, true);

                for (RS_S32 s = 0; s != ndResolution.GetUseCount(); ++s)
                {
                    hl::json::Value objectArray(rapidjson::kArrayType);
                    int min = -1, max = -1;
                    vector<string> vcCurBitrate;
                    if (stringSplit(vcCurBitrate, vcBitrate[s], ",") != 0)
                    {
                        for (RS_U32 k = 0; k < vcCurBitrate.size(); k++)
                        {
                            objectArray.PushBack(boost::lexical_cast<int>(vcCurBitrate[k]), rep.GetDoc().GetAllocator());
                            if (min == -1)
                            {
                                min = boost::lexical_cast<int>(vcCurBitrate[k]);
                            }

                            max = boost::lexical_cast<int>(vcCurBitrate[k]);
                        }
                    }
                    rep.AddMemberValueRange(ndBitrate, objectArray, &retBitrate);

                    if (min == -1)
                    {
                        max = min = 0;
                    }

                    if (max < min)
                    {
                        max = min;
                    }

                    rep.AddMemberValueRange(ndCustBitrate, min, max, &retCustBitrate, true);
                }

                rep.AddItemsMemberRange(ndVideoEncodeType, &channelItem);

                hl::json::Value &retEncodeLevel = rep.AddItemsMemberRange(ndVideoEncodeLevel, &channelItem, "Each range corresponds to one encodetype.", "", AutoReply::MODE_RW, false);
                hl::json::document::AllocatorType &allocator = rep.GetDoc().GetAllocator();

#define ADD_RANGE_ENCODELEVEL(apiNode)                                             \
    do                                                                             \
    {                                                                              \
        hl::json::Value objectArray(rapidjson::kArrayType);                        \
        for (int i = 0; i < apiNode.GetUseCount(); ++i)                            \
        {                                                                          \
            string dstValue;                                                       \
            if (apiNode.GetDstValueByIndex(i, dstValue))                           \
            {                                                                      \
                hl::json::Value strValue(rapidjson::kStringType);                  \
                string str = boost::lexical_cast<string>(dstValue);                \
                strValue.SetString(str.c_str(), str.length(), allocator);          \
                objectArray.PushBack(strValue, allocator);                         \
            }                                                                      \
        }                                                                          \
        rep.AddMemberValueRange(ndVideoEncodeLevel, objectArray, &retEncodeLevel); \
    } while (0);

                ADD_RANGE_ENCODELEVEL(ndH264EncodeLevel);
                ADD_RANGE_ENCODELEVEL(ndH265EncodeLevel);

                if (streamType == MENC_TYPE_SMALLSTREAM)
                {
                    ADD_RANGE_ENCODELEVEL(ndMJPEGEncodeLevel);
                }

                if (cpstFuncSwitch->VirtualIFrameEnable)
                {
                    ADD_RANGE_ENCODELEVEL(ndH264EncodeLevel);
                    ADD_RANGE_ENCODELEVEL(ndH265EncodeLevel);
                }

                hl::json::Value &retEncodeResRange = rep.AddItemsMemberRange(ndVideoEncodeResRange, &channelItem, "Each range corresponds to one encodetype.", "", AutoReply::MODE_RW, false);

                for (int m = 0; m < ndVideoEncodeType.GetUseCount(); m++)
                {
                    hl::json::Value objectArray(rapidjson::kArrayType);
                    for (int i = 0; i < ndResolution.GetUseCount(); ++i)
                    {
#if defined(_SDK_NT98525_)
                        int resValue, encodeTypeValue;
                        ndResolution.GetSrcValueByIndex(i, resValue);
                        ndVideoEncodeType.GetSrcValueByIndex(m, encodeTypeValue);
                        if (resValue == RES_WQHD_5M && (encodeTypeValue == 0 || encodeTypeValue == 3)) 
                        {
                            continue;
                        }
#endif

                        string dstValue;
                        if (ndResolution.GetDstValueByIndex(i, dstValue))
                        {
                            hl::json::Value strValue(rapidjson::kStringType);
                            string str = boost::lexical_cast<string>(dstValue);
                            strValue.SetString(str.c_str(), str.length(), allocator);
                            objectArray.PushBack(strValue, allocator);
                        }
                    }
                    rep.AddMemberValueRange(ndVideoEncodeResRange, objectArray, &retEncodeResRange);
                }

#if defined(__PLATFORM_MTK_SSC327DE__) || defined(_SDK_SC338Q_64M_)
                rep.AddItemsMemberRange(ndIsneedNotice, &channelItem);
#endif
                rep.AddItemsMemberRange(ndBitrateControl, &channelItem);
                rep.AddItemsMemberRange(ndVideoQuality, &channelItem);
                rep.AddItemsMemberRange(ndBitrateMode, &channelItem);

                if (cpstFuncSwitch->AudioShowFlag)
                {  
                    rep.AddItemsMemberRange(ndAudio, &channelItem);
                    
                }

                if (streamType == MENC_TYPE_MOBILESTREAM)
                {
                    rep.AddItemsMemberRange(ndMobileStreamEnable, &channelItem);
                }

#ifdef _SUPPORT_STREAM_FOURTH_
                if (streamType == MENC_TYPE_FOURTHSTREAM)
                {
                    rep.AddItemsMemberRange(ndFourthStreamEnable, &channelItem);
                }
#endif

                 
#if 0
    			hl::json::Value &IFrameIntervalItem = rep.AddItemsMemberRange(ndIFrameIntervalInfo, &channelItem);

    			for(RS_S32 i = 1; i <= MAX_STREAM_FPS; i++)
    			{
    				RS_S8 FpsStr[8] = {0};
    				rs_memset_s(FpsStr, 0, sizeof(FpsStr));
    				rs_sprintf_s(FpsStr, sizeof(FpsStr), "%d", i);
    				Transfer = FpsStr;

    				ApiRangeNode<int> ndIFrameIntervalFpsInfo(Transfer);
    				ndIFrameIntervalFpsInfo.SetRange(1, i * 4);
    				ndIFrameIntervalFpsInfo.SetDefaultValue(i * 2);

    				rep.AddItemsMemberRange(ndIFrameIntervalFpsInfo, &IFrameIntervalItem, "", "", AutoReply::MODE_R, true, true);
    			}
#endif

                ApiObjectNode ndIFrame_Info("i_frame_interval");
                hl::json::Value &ndIFrame_Item = rep.AddItemsMemberRange(ndIFrame_Info, &channelItem);

                for (RS_S32 s = 0; s != VT_MJPEG; s++) 
                {
                    Transfer.clear();
                    Transfer = EncodeStr[s];
                    ApiRangeNode<int> ndIFrame_Inter(Transfer, 1, MAX_STREAM_FPS * 4);
                    rep.AddItemsMemberRange(ndIFrame_Inter, &ndIFrame_Item, "", "", AutoReply::MODE_R, true, false);
                }

                ApiNode<bool> ndDefaultBtn("btn_get_default_data");
                if (channelItem != NULL && channelItem.HasMember("items"))
                {
                    hl::json::Value &items = channelItem["items"];
                    rep.AddMember(ndDefaultBtn, true, &items);
                }
            }
        }
        else if (type == ACTION_GET)
        {
            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                
#if defined(_SUPPORT_THERMAL_) && defined(__PLATFORM_NT9852X__)
                if (ch < MAX_OPTICAL_CHN_NUM)
                {
                    ndResolution.Clear();
                    ConfigResFpsRange(minfps, maxfps, streamType, ndResolution, ch);
                }
                else
                {
                    if (streamType == MENC_TYPE_MOBILESTREAM)
                    {
                        continue;
                    }
                    ndResolution.Clear();
                    ConfigResFpsRange(minfps, maxfps, streamType, ndResolution, ch);
                }
#else
                ndResolution.Clear();
                ConfigResFpsRange(minfps, maxfps, streamType, ndResolution, ch);
#endif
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

                std::string sTransfer;
                int opertype = -1;
                if (rep.FindMember(ndOperType, sTransfer))
                {
                    if (sTransfer == "get_default_data")
                    {
                        opertype = 0;
                    }
                }
                hl::json::Value objChannel(hl::json::kObjectType);

                if (streamType == MENC_TYPE_BIGSTREAM)
                {
                    if (opertype == 0) 
                    {
                        IpcSysJsonPara::MainStreamParam_t pstMainDefStream[MAX_CHN_NUM];
                        GetStructDefParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, pstMainDefStream);

                        rep.AddMember(ndResolution, pstMainDefStream[ch].Resolution, &objChannel);
                        if (pstMainDefStream[ch].Fps <= maxfps[pstMainDefStream[ch].Resolution])
                        {
                            rep.AddMember(ndFps, pstMainDefStream[ch].Fps, &objChannel);
                        }
                        else
                        {
                            rep.AddMember(ndFps, maxfps[pstMainDefStream[ch].Resolution], &objChannel);
                        }

                        vcBitrate.clear();
                        string strBitrate;
                        UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
#if defined(_SDK_SC339G_128M_)
                        for (RS_S32 k = 0; k < MAIN_BITRATE_MAX; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = 0; k < MAIN_BITRATE_10240k; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif
#else // no _SUPPORT_URMET_BITRATE_
                        SET_BIT_UNINT(&bitrateUseFlag, 28);

                        pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate);

                        for (RS_S32 k = 9; k <= MaxBitrateRange; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif

                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
#ifdef _SUPPORT_URMET_BITRATE_
                            strBitrate += strBitrateList[k] + ",";
#else
                            if (28 < strBitrateList.size())
                            {
                                if (k == 22 && (bitrateUseFlag & (0x1 << 28)))
                                {
                                    strBitrate += strBitrateList[28] + ",";
                                }

                                if (k == 25 && (bitrateUseFlag & (0x1 << 30)))
                                {
                                    strBitrate += strBitrateList[30] + ",";
                                }
                            }

                            if (k != 28 && k != 30 && bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
#endif
                        }

                        if (strBitrate.length() > 0)
                        {
                            vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                        }

                        RS_U8 bit = pstMainDefStream[ch].Bitrate;
                        bool bFindBit = false;
                        vector<string> vcCurBitrate;

                        if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                        {
                            for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                            {
                                if (vcCurBitrate[k] == strBitrateList[bit])
                                {
                                    rep.AddMember(ndBitrate, boost::lexical_cast<int>(strBitrateList[bit]), &objChannel);
                                    bFindBit = true;
                                    break;
                                }
                            }

                            if (!bFindBit)
                            {
                                rep.AddMember(ndBitrate, boost::lexical_cast<int>(vcCurBitrate[0]), &objChannel);
                            }
                        }
#ifdef __PLATFORM_MTK_SSC327DE__
                        rep.AddMember(ndIsneedNotice, 0, &objChannel);
#elif _SDK_SC338Q_64M_
                        rep.AddMember(ndIsneedNotice, 1, &objChannel);
#endif
                        rep.AddMember(ndBitrateMode, pstMainDefStream[ch].BitrateMode, &objChannel);
                        rep.AddMember(ndCustBitrate, pstMainDefStream[ch].CustomBitrate, &objChannel);

                        if (cpstFuncSwitch->VirtualIFrameEnable)
                        {
                            if (pstMainDefStream[ch].UseVideoTypePlus == 1)
                            {
                                if (pstMainDefStream[ch].VideoType == VT_H264 || pstMainDefStream[ch].VideoType == VT_H265)
                                {
                                    rep.AddMember(ndVideoEncodeType, pstMainDefStream[ch].VideoType + 3, &objChannel);
                                }
                            }
                            else
                            {
                                rep.AddMember(ndVideoEncodeType, pstMainDefStream[ch].VideoType, &objChannel);
                            }
                        }
                        else
                        {
                            rep.AddMember(ndVideoEncodeType, pstMainDefStream[ch].VideoType, &objChannel);
                        }

                        rep.AddMember(ndVideoEncodeLevel, pstMainDefStream[ch].ProfileLevel, &objChannel);
                        rep.AddMember(ndBitrateControl, pstMainDefStream[ch].BitrateType, &objChannel);
                        rep.AddMember(ndVideoQuality, pstMainDefStream[ch].VideoQuality, &objChannel);

                        if (cpstFuncSwitch->AudioShowFlag)
                        {
                            
                            rep.AddMember(ndAudio, pstMainDefStream[ch].AudioSwitch, &objChannel);
                            
                        }
                        if (pstMainDefStream[ch].Fps <= maxfps[pstMainDefStream[ch].Resolution])
                        {
                            rep.AddMember(ndIFrameInterval, pstMainDefStream[ch].IFrameInterval, &objChannel);
                        }
                        else
                        {
                            rep.AddMember(ndIFrameInterval, maxfps[pstMainDefStream[ch].Resolution] * 2, &objChannel);
                        }
                    }
                    else
                    {
                        rep.AddMember(ndResolution, pstMainStream[ch].Resolution, &objChannel);
                        rep.AddMember(ndFps, pstMainStream[ch].Fps, &objChannel);

                        vcBitrate.clear();
                        string strBitrate;
                        UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
#if defined(_SDK_SC339G_128M_)
                        for (RS_S32 k = 0; k < MAIN_BITRATE_MAX; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = 0; k < MAIN_BITRATE_10240k; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif
#else // no _SUPPORT_URMET_BITRATE_
                        SET_BIT_UNINT(&bitrateUseFlag, 28);

                        pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate);

                        for (RS_S32 k = 9; k <= MaxBitrateRange; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif

                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
#ifdef _SUPPORT_URMET_BITRATE_
                            strBitrate += strBitrateList[k] + ",";
#else
                            if (28 < strBitrateList.size())
                            {
                                if (k == 22 && (bitrateUseFlag & (0x1 << 28)))
                                {
                                    strBitrate += strBitrateList[28] + ",";
                                }

                                if (k == 25 && (bitrateUseFlag & (0x1 << 30)))
                                {
                                    strBitrate += strBitrateList[30] + ",";
                                }
                            }

                            if (k != 28 && k != 30 && bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
#endif
                        }

                        if (strBitrate.length() > 0)
                        {
                            vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                        }

                        RS_U8 bit = pstMainStream[ch].Bitrate;
                        bool bFindBit = false;
                        vector<string> vcCurBitrate;

                        if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                        {
                            for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                            {
                                if (vcCurBitrate[k] == strBitrateList[bit])
                                {
                                    rep.AddMember(ndBitrate, boost::lexical_cast<int>(strBitrateList[bit]), &objChannel);
                                    bFindBit = true;
                                    break;
                                }
                            }

                            if (!bFindBit)
                            {
                                rep.AddMember(ndBitrate, boost::lexical_cast<int>(vcCurBitrate[0]), &objChannel);
                            }
                        }
#ifdef __PLATFORM_MTK_SSC327DE__
                        rep.AddMember(ndIsneedNotice, 0, &objChannel);
#elif _SDK_SC338Q_64M_
                        rep.AddMember(ndIsneedNotice, 1, &objChannel);
#endif
                        rep.AddMember(ndBitrateMode, pstMainStream[ch].BitrateMode, &objChannel);
                        rep.AddMember(ndCustBitrate, pstMainStream[ch].CustomBitrate, &objChannel);

                        if (cpstFuncSwitch->VirtualIFrameEnable)
                        {
                            if (pstMainStream[ch].UseVideoTypePlus == 1)
                            {
                                if (pstMainStream[ch].VideoType == VT_H264 || pstMainStream[ch].VideoType == VT_H265)
                                {
                                    rep.AddMember(ndVideoEncodeType, pstMainStream[ch].VideoType + 3, &objChannel);
                                }
                            }
                            else
                            {
                                rep.AddMember(ndVideoEncodeType, pstMainStream[ch].VideoType, &objChannel);
                            }
                        }
                        else
                        {
                            rep.AddMember(ndVideoEncodeType, pstMainStream[ch].VideoType, &objChannel);
                        }

                        rep.AddMember(ndVideoEncodeLevel, pstMainStream[ch].ProfileLevel, &objChannel);
                        rep.AddMember(ndBitrateControl, pstMainStream[ch].BitrateType, &objChannel);
                        rep.AddMember(ndVideoQuality, pstMainStream[ch].VideoQuality, &objChannel);

                    if (cpstFuncSwitch->AudioShowFlag)
                    {
                        rep.AddMember(ndAudio, pstMainStream[ch].AudioSwitch, &objChannel);
                    }

                        rep.AddMember(ndIFrameInterval, pstMainStream[ch].IFrameInterval, &objChannel);
                    }

                    #ifdef _SDK_SC338Q_64M_
                    
                    mini_http::addIntMutualRelation(ch, E_INT_CONTROL_MAX, objChannel, rep); 
                    #endif

                    rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);      
                }
                else if (streamType == MENC_TYPE_SMALLSTREAM)
                {
                    if (opertype == 0)
                    {
                        IpcSysJsonPara::SubStreamParam_t pstSubDefStream[MAX_CHN_NUM];
                        GetStructDefParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, pstSubDefStream);

                        rep.AddMember(ndResolution, pstSubDefStream[ch].Resolution, &objChannel);

                        if (pstSubDefStream[ch].Fps <= maxfps[pstSubDefStream[ch].Resolution])
                        {
                            rep.AddMember(ndFps, pstSubDefStream[ch].Fps, &objChannel);
                        }
                        else
                        {
                            rep.AddMember(ndFps, maxfps[pstSubDefStream[ch].Resolution], &objChannel);
                        }

                        vcBitrate.clear();
                        string strBitrate;
                        UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
                        for (RS_S32 k = 0; k < SUB_BITRATE_MAX; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = 8; k < 23; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif

                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
                            if (bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
                        }

                        if (strBitrate.length() > 0)
                        {
                            vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                        }

                        RS_U8 bit = pstSubDefStream[ch].Bitrate;
                        bool bFindBit = false;
                        vector<string> vcCurBitrate;

                        if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                        {
                            for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                            {
                                if (vcCurBitrate[k] == strBitrateList[bit])
                                {
                                    rep.AddMember(ndBitrate, boost::lexical_cast<int>(strBitrateList[bit]), &objChannel);
                                    bFindBit = true;
                                    break;
                                }
                            }

                            if (!bFindBit)
                            {
                                rep.AddMember(ndBitrate, boost::lexical_cast<int>(vcCurBitrate[0]), &objChannel);
                            }
                        }

#ifdef __PLATFORM_MTK_SSC327DE__
                        rep.AddMember(ndIsneedNotice, 0, &objChannel);
#elif _SDK_SC338Q_64M_
                        rep.AddMember(ndIsneedNotice, 1, &objChannel);
#endif
                        rep.AddMember(ndBitrateMode, pstSubDefStream[ch].BitrateMode, &objChannel);
                        rep.AddMember(ndCustBitrate, pstSubDefStream[ch].CustomBitrate, &objChannel);

                        if (cpstFuncSwitch->VirtualIFrameEnable)
                        {
                            if (pstSubDefStream[ch].UseVideoTypePlus == 1)
                            {
                                if (pstSubDefStream[ch].VideoType == VT_H264 || pstSubDefStream[ch].VideoType == VT_H265)
                                {
                                    rep.AddMember(ndVideoEncodeType, pstSubDefStream[ch].VideoType + 3, &objChannel);
                                }
                            }
                            else
                            {
                                rep.AddMember(ndVideoEncodeType, pstSubDefStream[ch].VideoType, &objChannel);
                            }
                        }
                        else
                        {
                            rep.AddMember(ndVideoEncodeType, pstSubDefStream[ch].VideoType, &objChannel);
                        }

                        rep.AddMember(ndVideoEncodeLevel, pstSubDefStream[ch].ProfileLevel, &objChannel);
                        rep.AddMember(ndBitrateControl, pstSubDefStream[ch].BitrateType, &objChannel);
                        rep.AddMember(ndVideoQuality, pstSubDefStream[ch].VideoQuality, &objChannel);

                        if (cpstFuncSwitch->AudioShowFlag)
                        {
                            rep.AddMember(ndAudio, pstSubDefStream[ch].AudioSwitch, &objChannel);
                        }

                        if (pstSubDefStream[ch].Fps <= maxfps[pstSubDefStream[ch].Resolution])
                        {
                            rep.AddMember(ndIFrameInterval, pstSubDefStream[ch].IFrameInterval, &objChannel);
                        }
                        else
                        {
                            rep.AddMember(ndIFrameInterval, maxfps[pstSubDefStream[ch].Resolution] * 2, &objChannel);
                        }
                    }
                    else
                    {
                        rep.AddMember(ndResolution, pstSubStream[ch].Resolution, &objChannel);
                        rep.AddMember(ndFps, pstSubStream[ch].Fps, &objChannel);

                        vcBitrate.clear();
                        string strBitrate;
                        UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
                        for (RS_S32 k = 0; k < SUB_BITRATE_MAX; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = 8; k < 23; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif

                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
                            if (bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
                        }

                        if (strBitrate.length() > 0)
                        {
                            vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                        }

                        RS_U8 bit = pstSubStream[ch].Bitrate;
                        bool bFindBit = false;
                        vector<string> vcCurBitrate;

                        if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                        {
                            for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                            {
                                if (vcCurBitrate[k] == strBitrateList[bit])
                                {
                                    rep.AddMember(ndBitrate, boost::lexical_cast<int>(strBitrateList[bit]), &objChannel);
                                    bFindBit = true;
                                    break;
                                }
                            }

                            if (!bFindBit)
                            {
                                rep.AddMember(ndBitrate, boost::lexical_cast<int>(vcCurBitrate[0]), &objChannel);
                            }
                        }

#ifdef __PLATFORM_MTK_SSC327DE__
                        rep.AddMember(ndIsneedNotice, 0, &objChannel);
#elif _SDK_SC338Q_64M_
                        rep.AddMember(ndIsneedNotice, 1, &objChannel);
#endif
                        rep.AddMember(ndBitrateMode, pstSubStream[ch].BitrateMode, &objChannel);
                        rep.AddMember(ndCustBitrate, pstSubStream[ch].CustomBitrate, &objChannel);

                        if (cpstFuncSwitch->VirtualIFrameEnable)
                        {
                            if (pstSubStream[ch].UseVideoTypePlus == 1)
                            {
                                if (pstSubStream[ch].VideoType == VT_H264 || pstSubStream[ch].VideoType == VT_H265)
                                {
                                    rep.AddMember(ndVideoEncodeType, pstSubStream[ch].VideoType + 3, &objChannel);
                                }
                            }
                            else
                            {
                                rep.AddMember(ndVideoEncodeType, pstSubStream[ch].VideoType, &objChannel);
                            }
                        }
                        else
                        {
                            rep.AddMember(ndVideoEncodeType, pstSubStream[ch].VideoType, &objChannel);
                        }

                        if (pstSubStream[ch].VideoType != VT_MJPEG) 
                            rep.AddMember(ndVideoEncodeLevel, pstSubStream[ch].ProfileLevel, &objChannel);

                        rep.AddMember(ndBitrateControl, pstSubStream[ch].BitrateType, &objChannel);
                        rep.AddMember(ndVideoQuality, pstSubStream[ch].VideoQuality, &objChannel);

                        if (cpstFuncSwitch->AudioShowFlag)
                        {
                            rep.AddMember(ndAudio, pstSubStream[ch].AudioSwitch, &objChannel);
                        }

                        rep.AddMember(ndIFrameInterval, pstSubStream[ch].IFrameInterval, &objChannel);
                    }

                    #ifdef _SDK_SC338Q_64M_
                    mini_http::addIntMutualRelation(ch, E_INT_CONTROL_MAX, objChannel, rep); 
                    #endif
                    rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);     
                }
                else if ((streamType == MENC_TYPE_MOBILESTREAM) && MediaManage::IsChnSupportMobileStream(ch))
                {
                    if (opertype == 0)
                    {
                        IpcSysJsonPara::MobileStreamParam_t pstMobileDefStream[MAX_CHN_NUM];
                        GetStructDefParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, pstMobileDefStream);

                        rep.AddMember(ndMobileStreamEnable, pstMobileDefStream[ch].VideoSwtich, &objChannel);
                        rep.AddMember(ndResolution, pstMobileDefStream[ch].Resolution, &objChannel);
                        if (pstMobileDefStream[ch].Fps <= maxfps[pstMobileDefStream[ch].Resolution])
                        {
                            rep.AddMember(ndFps, pstMobileDefStream[ch].Fps, &objChannel);
                        }
                        else
                        {
                            rep.AddMember(ndFps, maxfps[pstMobileDefStream[ch].Resolution], &objChannel);
                        }

                        vcBitrate.clear();
                        string strBitrate;
                        UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
                        for (RS_S32 k = 0; k < SUB_BITRATE_MAX; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
#if defined(__PLATFORM_NT9852X__)
                        for (RS_S32 k = SUB_BITRATE_16k; k < SUB_BITRATE_2048k; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = SUB_BITRATE_8k; k < SUB_BITRATE_2048k; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif

#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_)
                        if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] == SENSOR_IMX307_2M) ||
                            (ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] == SENSOR_SC2330) ||
                            (ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] == SENSOR_SC200AI))
                        {
                            const IpcSysJsonPara::CameraParam_t *pCameraParam = NULL;
                            GetStructPtrM(pCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

                            if (pCameraParam[ch].DwdrMode == 0)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, SUB_BITRATE_2048k);
                            }
                        }
#endif
#endif

                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
                            if (bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
                        }

                        if (strBitrate.length() > 0)
                        {
                            vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                        }

                        RS_U8 bit = pstMobileDefStream[ch].Bitrate;
                        bool bFindBit = false;
                        vector<string> vcCurBitrate;

                        if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                        {
                            for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                            {
                                if (vcCurBitrate[k] == strBitrateList[bit])
                                {
                                    rep.AddMember(ndBitrate, boost::lexical_cast<int>(strBitrateList[bit]), &objChannel);
                                    bFindBit = true;
                                    break;
                                }
                            }

                            if (!bFindBit)
                            {
                                rep.AddMember(ndBitrate, boost::lexical_cast<int>(vcCurBitrate[0]), &objChannel);
                            }
                        }

#ifdef __PLATFORM_MTK_SSC327DE__
                        rep.AddMember(ndIsneedNotice, 0, &objChannel);
#elif _SDK_SC338Q_64M_
                        rep.AddMember(ndIsneedNotice, 1, &objChannel);
#endif
                        rep.AddMember(ndBitrateMode, pstMobileDefStream[ch].BitrateMode, &objChannel);
                        rep.AddMember(ndCustBitrate, pstMobileDefStream[ch].CustomBitrate, &objChannel);

                        if (cpstFuncSwitch->VirtualIFrameEnable)
                        {
                            if (pstMobileDefStream[ch].UseVideoTypePlus == 1)
                            {
                                if (pstMobileDefStream[ch].VideoType == VT_H264 || pstMobileDefStream[ch].VideoType == VT_H265)
                                {
                                    rep.AddMember(ndVideoEncodeType, pstMobileDefStream[ch].VideoType + 3, &objChannel);
                                }
                            }
                            else
                            {
                                rep.AddMember(ndVideoEncodeType, pstMobileDefStream[ch].VideoType, &objChannel);
                            }
                        }
                        else
                        {
                            rep.AddMember(ndVideoEncodeType, pstMobileDefStream[ch].VideoType, &objChannel);
                        }

                        rep.AddMember(ndVideoEncodeLevel, pstMobileDefStream[ch].ProfileLevel, &objChannel);
                        rep.AddMember(ndBitrateControl, pstMobileDefStream[ch].BitrateType, &objChannel);
                        rep.AddMember(ndVideoQuality, pstMobileDefStream[ch].VideoQuality, &objChannel);

                        if (cpstFuncSwitch->AudioShowFlag)
                        {
                            rep.AddMember(ndAudio, pstMobileDefStream[ch].AudioSwitch, &objChannel);
                        }
                        if (pstMobileDefStream[ch].Fps <= maxfps[pstMobileDefStream[ch].Resolution])
                        {
                            rep.AddMember(ndIFrameInterval, pstMobileDefStream[ch].IFrameInterval, &objChannel);
                        }
                        else
                        {
                            rep.AddMember(ndIFrameInterval, maxfps[pstMobileDefStream[ch].Resolution] * 2, &objChannel);
                        }
                    }
                    else
                    {
                        rep.AddMember(ndMobileStreamEnable, pstMobileStream[ch].VideoSwtich, &objChannel);
                        rep.AddMember(ndResolution, pstMobileStream[ch].Resolution, &objChannel);
                        rep.AddMember(ndFps, pstMobileStream[ch].Fps, &objChannel);

                        vcBitrate.clear();
                        string strBitrate;
                        UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
                        for (RS_S32 k = 0; k < SUB_BITRATE_MAX; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
#if defined(__PLATFORM_NT9852X__)
                        for (RS_S32 k = SUB_BITRATE_16k; k < SUB_BITRATE_2048k; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = SUB_BITRATE_8k; k < SUB_BITRATE_2048k; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif

#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_)
                        if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] == SENSOR_IMX307_2M) ||
                            (ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] == SENSOR_SC2330) ||
                            (ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] == SENSOR_SC200AI))
                        {
                            const IpcSysJsonPara::CameraParam_t *pCameraParam = NULL;
                            GetStructPtrM(pCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

                            if (pCameraParam[ch].DwdrMode == 0)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, SUB_BITRATE_2048k);
                            }
                        }
#endif
#endif

                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
                            if (bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
                        }

                        if (strBitrate.length() > 0)
                        {
                            vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                        }

                        RS_U8 bit = pstMobileStream[ch].Bitrate;
                        bool bFindBit = false;
                        vector<string> vcCurBitrate;

                        if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                        {
                            for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                            {
                                if (vcCurBitrate[k] == strBitrateList[bit])
                                {
                                    rep.AddMember(ndBitrate, boost::lexical_cast<int>(strBitrateList[bit]), &objChannel);
                                    bFindBit = true;
                                    break;
                                }
                            }

                            if (!bFindBit)
                            {
                                rep.AddMember(ndBitrate, boost::lexical_cast<int>(vcCurBitrate[0]), &objChannel);
                            }
                        }

#ifdef __PLATFORM_MTK_SSC327DE__
                        rep.AddMember(ndIsneedNotice, 0, &objChannel);
#elif _SDK_SC338Q_64M_
                        rep.AddMember(ndIsneedNotice, 1, &objChannel);
#endif
                        rep.AddMember(ndBitrateMode, pstMobileStream[ch].BitrateMode, &objChannel);
                        rep.AddMember(ndCustBitrate, pstMobileStream[ch].CustomBitrate, &objChannel);

                        if (cpstFuncSwitch->VirtualIFrameEnable)
                        {
                            if (pstMobileStream[ch].UseVideoTypePlus == 1)
                            {
                                if (pstMobileStream[ch].VideoType == VT_H264 || pstMobileStream[ch].VideoType == VT_H265)
                                {
                                    rep.AddMember(ndVideoEncodeType, pstMobileStream[ch].VideoType + 3, &objChannel);
                                }
                            }
                            else
                            {
                                rep.AddMember(ndVideoEncodeType, pstMobileStream[ch].VideoType, &objChannel);
                            }
                        }
                        else
                        {
                            rep.AddMember(ndVideoEncodeType, pstMobileStream[ch].VideoType, &objChannel);
                        }

                        rep.AddMember(ndVideoEncodeLevel, pstMobileStream[ch].ProfileLevel, &objChannel);
                        rep.AddMember(ndBitrateControl, pstMobileStream[ch].BitrateType, &objChannel);
                        rep.AddMember(ndVideoQuality, pstMobileStream[ch].VideoQuality, &objChannel);

                        if (cpstFuncSwitch->AudioShowFlag)
                        {
                            rep.AddMember(ndAudio, pstMobileStream[ch].AudioSwitch, &objChannel);
                        }
                        rep.AddMember(ndIFrameInterval, pstMobileStream[ch].IFrameInterval, &objChannel);
                    }

                    #ifdef _SDK_SC338Q_64M_
                    mini_http::addIntMutualRelation(ch, E_INT_CONTROL_MAX, objChannel, rep); 
                    #endif
                    rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
                }
#ifdef _SUPPORT_STREAM_FOURTH_
                else if (streamType == MENC_TYPE_FOURTHSTREAM)
                {
                    if (opertype == 0)
                    {
                        IpcSysJsonPara::MobileStreamParam_t pstFourthDefStream[MAX_CHN_NUM];
                        GetStructDefParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, pstFourthDefStream);

                        rep.AddMember(ndFourthStreamEnable, pstFourthDefStream[ch].VideoSwtich, &objChannel);
                        rep.AddMember(ndResolution, pstFourthDefStream[ch].Resolution, &objChannel);
                        if (pstFourthDefStream[ch].Fps <= maxfps[pstFourthDefStream[ch].Resolution])
                        {
                            rep.AddMember(ndFps, pstFourthDefStream[ch].Fps, &objChannel);
                        }
                        else
                        {
                            rep.AddMember(ndFps, maxfps[pstFourthDefStream[ch].Resolution], &objChannel);
                        }

                        vcBitrate.clear();
                        string strBitrate;
                        UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
                        for (RS_S32 k = 0; k < SUB_BITRATE_MAX; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = 0; k < 20; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif

                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
                            if (bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
                        }

                        if (strBitrate.length() > 0)
                        {
                            vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                        }

                        RS_U8 bit = pstFourthDefStream[ch].Bitrate;
                        bool bFindBit = false;
                        vector<string> vcCurBitrate;

                        if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                        {
                            for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                            {
                                if (vcCurBitrate[k] == strBitrateList[bit])
                                {
                                    rep.AddMember(ndBitrate, boost::lexical_cast<int>(strBitrateList[bit]), &objChannel);
                                    bFindBit = true;
                                    break;
                                }
                            }

                            if (!bFindBit)
                            {
                                rep.AddMember(ndBitrate, boost::lexical_cast<int>(vcCurBitrate[0]), &objChannel);
                            }
                        }

#ifdef __PLATFORM_MTK_SSC327DE__
                        rep.AddMember(ndIsneedNotice, 0, &objChannel);
#elif _SDK_SC338Q_64M_
                        rep.AddMember(ndIsneedNotice, 1, &objChannel);
#endif
                        rep.AddMember(ndBitrateMode, pstFourthDefStream[ch].BitrateMode, &objChannel);
                        rep.AddMember(ndCustBitrate, pstFourthDefStream[ch].CustomBitrate, &objChannel);

                        if (cpstFuncSwitch->VirtualIFrameEnable)
                        {
                            if (pstFourthDefStream[ch].UseVideoTypePlus == 1)
                            {
                                if (pstFourthDefStream[ch].VideoType == VT_H264 || pstFourthDefStream[ch].VideoType == VT_H265)
                                {
                                    rep.AddMember(ndVideoEncodeType, pstFourthDefStream[ch].VideoType + 3, &objChannel);
                                }
                            }
                            else
                            {
                                rep.AddMember(ndVideoEncodeType, pstFourthDefStream[ch].VideoType, &objChannel);
                            }
                        }
                        else
                        {
                            rep.AddMember(ndVideoEncodeType, pstFourthDefStream[ch].VideoType, &objChannel);
                        }

                        rep.AddMember(ndVideoEncodeLevel, pstFourthDefStream[ch].ProfileLevel, &objChannel);
                        rep.AddMember(ndBitrateControl, pstFourthDefStream[ch].BitrateType, &objChannel);
                        rep.AddMember(ndVideoQuality, pstFourthDefStream[ch].VideoQuality, &objChannel);

                        if (cpstFuncSwitch->AudioShowFlag)
                        {
                            rep.AddMember(ndAudio, pstFourthDefStream[ch].AudioSwitch, &objChannel);
                        }
                        if (pstFourthDefStream[ch].Fps <= maxfps[pstFourthDefStream[ch].Resolution])
                        {
                            rep.AddMember(ndIFrameInterval, pstFourthDefStream[ch].IFrameInterval, &objChannel);
                        }
                        else
                        {
                            rep.AddMember(ndIFrameInterval, maxfps[pstFourthDefStream[ch].Resolution] * 2, &objChannel);
                        }
                    }
                    else
                    {
                        rep.AddMember(ndFourthStreamEnable, pstFourthStream[ch].VideoSwtich, &objChannel);
                        rep.AddMember(ndResolution, pstFourthStream[ch].Resolution, &objChannel);
                        rep.AddMember(ndFps, pstFourthStream[ch].Fps, &objChannel);

                        vcBitrate.clear();
                        string strBitrate;
                        UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
                        for (RS_S32 k = 0; k < SUB_BITRATE_MAX; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = 0; k < 20; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif

                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
                            if (bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
                        }

                        if (strBitrate.length() > 0)
                        {
                            vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                        }

                        RS_U8 bit = pstFourthStream[ch].Bitrate;
                        bool bFindBit = false;
                        vector<string> vcCurBitrate;

                        if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                        {
                            for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                            {
                                if (vcCurBitrate[k] == strBitrateList[bit])
                                {
                                    rep.AddMember(ndBitrate, boost::lexical_cast<int>(strBitrateList[bit]), &objChannel);
                                    bFindBit = true;
                                    break;
                                }
                            }

                            if (!bFindBit)
                            {
                                rep.AddMember(ndBitrate, boost::lexical_cast<int>(vcCurBitrate[0]), &objChannel);
                            }
                        }

#ifdef __PLATFORM_MTK_SSC327DE__
                        rep.AddMember(ndIsneedNotice, 0, &objChannel);
#elif _SDK_SC338Q_64M_
                        rep.AddMember(ndIsneedNotice, 1, &objChannel);
#endif
                        rep.AddMember(ndBitrateMode, pstFourthStream[ch].BitrateMode, &objChannel);
                        rep.AddMember(ndCustBitrate, pstFourthStream[ch].CustomBitrate, &objChannel);

                        if (cpstFuncSwitch->VirtualIFrameEnable)
                        {
                            if (pstFourthStream[ch].UseVideoTypePlus == 1)
                            {
                                if (pstFourthStream[ch].VideoType == VT_H264 || pstFourthStream[ch].VideoType == VT_H265)
                                {
                                    rep.AddMember(ndVideoEncodeType, pstFourthStream[ch].VideoType + 3, &objChannel);
                                }
                            }
                            else
                            {
                                rep.AddMember(ndVideoEncodeType, pstFourthStream[ch].VideoType, &objChannel);
                            }
                        }
                        else
                        {
                            rep.AddMember(ndVideoEncodeType, pstFourthStream[ch].VideoType, &objChannel);
                        }

                        rep.AddMember(ndVideoEncodeLevel, pstFourthStream[ch].ProfileLevel, &objChannel);
                        rep.AddMember(ndBitrateControl, pstFourthStream[ch].BitrateType, &objChannel);
                        rep.AddMember(ndVideoQuality, pstFourthStream[ch].VideoQuality, &objChannel);

                        if (cpstFuncSwitch->AudioShowFlag)
                        {
                            rep.AddMember(ndAudio, pstFourthStream[ch].AudioSwitch, &objChannel);
                        }
                        rep.AddMember(ndIFrameInterval, pstFourthStream[ch].IFrameInterval, &objChannel);
                    }

                    #ifdef _SDK_SC338Q_64M_
                    mini_http::addIntMutualRelation(ch, E_INT_CONTROL_MAX, objChannel, rep); 
                    #endif
                    rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
                }
#endif
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::MainStreamParam_t Smainstream[MAX_CHN_NUM], SmainstreamBp[MAX_CHN_NUM];
            IpcSysJsonPara::SubStreamParam_t Ssubstream[MAX_CHN_NUM], SsubstreamBp[MAX_CHN_NUM];
            IpcSysJsonPara::MobileStreamParam_t Smobilestream[MAX_CHN_NUM], SmobilestreamBp[MAX_CHN_NUM];
#ifdef _SUPPORT_STREAM_FOURTH_
            IpcSysJsonPara::MobileStreamParam_t Sfourthstream[MAX_CHN_NUM], SfourthstreamBp[MAX_CHN_NUM];
#endif
            IpcSysJsonPara::VolumeParam_t stVolumeParam;

            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, Ssubstream);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, Smobilestream);
#ifdef _SUPPORT_STREAM_FOURTH_
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, Sfourthstream);
#endif
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);

            rs_memcpy_s(SmainstreamBp, sizeof(Smainstream), Smainstream, sizeof(Smainstream));
            rs_memcpy_s(SsubstreamBp, sizeof(Ssubstream), Ssubstream, sizeof(Ssubstream));
            rs_memcpy_s(SmobilestreamBp, sizeof(Smobilestream), Smobilestream, sizeof(Smobilestream));
#ifdef _SUPPORT_STREAM_FOURTH_
            rs_memcpy_s(SfourthstreamBp, sizeof(Sfourthstream), Sfourthstream, sizeof(Sfourthstream));
#endif
            bool isNeedreboot = RS_FALSE;
            std::map<int, int> mapMutualFunc, mapMutualParam;

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                
#if defined(_SUPPORT_THERMAL_) && defined(__PLATFORM_NT9852X__)
                if (ch < MAX_OPTICAL_CHN_NUM)
                {
                    ndResolution.Clear();
                    ConfigResFpsRange(minfps, maxfps, streamType, ndResolution, ch);
                }
                else
                {
                    if (streamType == MENC_TYPE_MOBILESTREAM)
                    {
                        continue;
                    }
                    ndResolution.Clear();
                    ConfigResFpsRange(minfps, maxfps, streamType, ndResolution, ch);
                }
#else
                ndResolution.Clear();
                ConfigResFpsRange(minfps, maxfps, streamType, ndResolution, ch);
#endif

                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);

                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, ch);

#ifdef _SDK_SC338Q_64M_
                        int s32IntValue = CIntelligent::Instance()->CheckIntSwitchValue(ch);
                        int s32AiValue = CIntelligent::Instance()->CheckAiSwitchValue(ch);
                        CLR_BIT_UNINT(&s32AiValue, E_INT_CONTROL_HEATMAP);
#endif

                        if (streamType == MENC_TYPE_BIGSTREAM)
                        {
                            httpoptlog::WebEventOptLog optlog(NET_CLT_MAINSTREAMSET, atoi(user_name.c_str()), remoteip);

                            if (rep.FindMember(ndResolution, nValue, &objChannel))
                            {
                                Smainstream[ch].Resolution = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndFps, nValue, &objChannel))
                            {
                                unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(ch,
                                                                                             (tvsystem_t)pstCameraParam[ch].FlickerCtrl,
                                                                                             (Resolution_E)Smainstream[ch].Resolution);

                                if (nValue >= 1 && nValue <= u8MaxFps)
                                {
                                    Smainstream[ch].Fps = (RS_U8)nValue;

                                    for (RS_U8 i = 0; i < sizeof(Smainstream[ch].RoiParam) / sizeof(Smainstream[ch].RoiParam[0]); i++)
                                    {
                                        if ((RS_U8)nValue <= Smainstream[ch].RoiParam[i].ROIBgFrameRate)
                                        {
                                            Smainstream[ch].RoiParam[i].ROIBgFrameRate = (nValue - 1) == 0 ? 1 : (RS_U32)(nValue - 1);
                                        }
                                    }
                                }
                                else
                                {
                                    Transfer = "< " + (ndFps.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (rep.FindMember(ndVideoEncodeType, nValue, &objChannel))
                            {
                                Smainstream[ch].VideoType = (RS_U8)nValue;
#if defined(_SDK_NT98525_)
                                if ((Smainstream[ch].VideoType == VT_H264 || Smainstream[ch].VideoType == VT_H264_PLUS) && (Smainstream[ch].Resolution == RES_WQHD_5M))
                                {
                                    std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(ch, MENC_TYPE_BIGSTREAM);
                                    Smainstream[ch].Resolution = (Resolution_E)vResList[vResList.size() - 2];
                                }
#endif

                                if (cpstFuncSwitch->VirtualIFrameEnable)
                                {
                                    if (Smainstream[ch].VideoType == VT_H264_PLUS || Smainstream[ch].VideoType == VT_H265_PLUS)
                                    {
#ifdef _SDK_SC338Q_64M_
                                        std::map<int, int> funOn = CIntelligent::Instance()->CheckMutualType(ch, E_INT_CONTROL_MAX);
                                        for (auto iter = funOn.begin(); iter != funOn.end(); iter++)
                                        {
                                            mapMutualFunc[iter->first] |= iter->second;
                                        }
#endif

#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_AX620__) || \
    defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9856X__)
                                        if (cpstFuncSwitch->SupportRoi && RoiSwitchJudge(ch, streamType))
                                        {
                                            mapMutualParam[ch] |= 1 << 28;
                                        }
#endif

                                        if (Smainstream[ch].VideoType == VT_H264_PLUS)
                                        {
                                            Smainstream[ch].VideoType = VT_H264;
                                            Smainstream[ch].UseVideoTypePlus = 1;
                                        }
                                        else if (Smainstream[ch].VideoType == VT_H265_PLUS)
                                        {
                                            Smainstream[ch].VideoType = VT_H265;
                                            Smainstream[ch].UseVideoTypePlus = 1;
                                        }
                                        else
                                        {
                                            Smainstream[ch].UseVideoTypePlus = 1;
                                        }
                                    }
                                    else
                                    {
                                        Smainstream[ch].UseVideoTypePlus = 0;
                                    }

#ifdef _SDK_SC338Q_64M_
                                    if (Smainstream[ch].UseVideoTypePlus != SmainstreamBp[ch].UseVideoTypePlus)
                                    {
                                        isNeedreboot = RS_TRUE;
                                    }
#endif
                                }

#ifdef _SUPPORT_RTMP_
                                if (Smainstream[ch].VideoType == VT_H265 || Smainstream[ch].VideoType == VT_H265_PLUS || Smainstream[ch].VideoType == VT_MJPEG)
                                {
                                    const IpcSysJsonPara::Rtmp_t *stRtmp_t = NULL;
                                    GetStructPtrM(stRtmp_t, IpcSysJsonPara::Rtmp_t, IpcSysJsonPara::TYPE_NETWORK_RTMP);
                                    if (stRtmp_t->rtmp_switch && stRtmp_t->stream_type == 0)
                                    {
#if (MAX_CHN_NUM > 1)
                                        int j = 0;
                                        for (; j < GetMaxChnNum(); j++)
                                        {
                                            if (CHK_BIT(&stRtmp_t->rtmp_channel, j))
                                                break;
                                        }

                                        if (j == ch)
                                            return rep.SetRespond(0, "RTMP is currently streaming. Please close RTMP first.", "close_rtmp_first", 400, 0);
#else
                                        return rep.SetRespond(0, "RTMP is currently streaming. Please close RTMP first.", "close_rtmp_first", 400, 0);
#endif
                                    }
                                }
#endif
                            }

                            if (rep.FindMember(ndVideoEncodeLevel, nValue, &objChannel))
                            {
                                Smainstream[ch].ProfileLevel = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndBitrateControl, nValue, &objChannel))
                            {
                                Smainstream[ch].BitrateType = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndVideoQuality, nValue, &objChannel))
                            {
                                Smainstream[ch].VideoQuality = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndBitrateMode, nValue, &objChannel))
                            {
                                Smainstream[ch].BitrateMode = (RS_U8)nValue;
                            }

                            int min = -1, max = -1;
                            vcBitrate.clear();
                            string strBitrate;
                            UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__)
                            for (RS_S32 k = 0; k < MAIN_BITRATE_MAX; k++)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, k);
                            }
#else
                            for (RS_S32 k = 0; k < MAIN_BITRATE_10240k; k++)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, k);
                            }
#endif
#else // no _SUPPORT_URMET_BITRATE_
                            SET_BIT_UNINT(&bitrateUseFlag, 28);

                            pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate);

                            for (RS_S32 k = 9; k <= MaxBitrateRange; k++)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, k);
                            }
#endif

                            for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                            {
                                if (28 < strBitrateList.size())
                                {
                                    if (k == 22 && (bitrateUseFlag & (0x1 << 28)))
                                    {
                                        strBitrate += strBitrateList[28] + ",";
                                    }

                                    if (k == 25 && (bitrateUseFlag & (0x1 << 30)))
                                    {
                                        strBitrate += strBitrateList[30] + ",";
                                    }
                                }

                                if (k != 28 && k != 30 && bitrateUseFlag & (0x1 << k))
                                {
                                    strBitrate += strBitrateList[k] + ",";
                                }
                            }

                            if (strBitrate.length() > 0)
                            {
                                vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                            }

                            if (rep.FindMember(ndBitrate, nValue, &objChannel))
                            {
                                bool bFindBit = false;
                                vector<string> vcCurBitrate;

                                if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                                {
                                    for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                                    {
                                        if (boost::lexical_cast<int>(vcCurBitrate[k]) == nValue)
                                        {
                                            for (RS_U32 j = 0; j < strBitrateList.size() && j < 32; j++)
                                            {
                                                if (strBitrateList[j] == vcCurBitrate[k])
                                                {
                                                    Smainstream[ch].Bitrate = j;
                                                    bFindBit = true;
                                                    break;
                                                }
                                            }
                                        }

                                        if (bFindBit)
                                        {
                                            break;
                                        }
                                    }

                                    min = boost::lexical_cast<int>(vcCurBitrate[0]);
                                    max = boost::lexical_cast<int>(vcCurBitrate[vcCurBitrate.size() - 1]);
                                }

                                if (!bFindBit)
                                {
                                    Transfer = "< " + (ndBitrate.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (rep.FindMember(ndCustBitrate, nValue, &objChannel))
                            {
                                if (nValue >= min && nValue <= max)
                                {
                                    Smainstream[ch].CustomBitrate = nValue;
                                }
                                else
                                {
                                    Transfer = "< " + (ndCustBitrate.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (cpstFuncSwitch->AudioShowFlag)
                            {
                                if (rep.FindMember(ndAudio, nValue, &objChannel))
                                {
                                    Smainstream[ch].AudioSwitch = nValue;
                                }
                            }

                            if (rep.FindMember(ndIFrameInterval, nValue, &objChannel))
                            {
                                Smainstream[ch].IFrameInterval = nValue;
                            }

                            if (Smainstream[ch].IFrameInterval > (Smainstream[ch].Fps * 4))
                            {
                                return rep.SetRespond(0, "IFrameInterval must be less than Fps * 4!", "param_error", 400);
                            }

                            if (rep.HasInValidMember())
                            {
                                optlog.SetOpResult(RE_PARAMETER_ERROR);
                                return rep.SetRespond(0, "The request data error!");
                            }

                            auto it = MainThread::Instance()->m_mapNVRSid.find(sid);
                            if (it == MainThread::Instance()->m_mapNVRSid.end())
                            {
                                const IpcSysJsonPara::MainStreamParam_t *pstAlarmStream = NULL;
                                GetStructPtrM(pstAlarmStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_ALARM);
                                if (pstAlarmStream[ch].ETRSwitch)
                                {
                                    if (Smainstream[ch].VideoType != SmainstreamBp[ch].VideoType ||
                                        Smainstream[ch].Resolution != SmainstreamBp[ch].Resolution)
                                    {
                                        mapMutualParam[ch] |= 1 << 23;
                                    }
                                }
                            }

                            if (Smainstream[ch].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
                            {
                                stVolumeParam.AudioSwitch = 1;
                                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
                            }

                            

#if defined(_SDK_SC339G_128M_) || defined(_SDK_SC30KQ_128M_)
                            if (Smainstream[ch].UseVideoTypePlus == 1)
                            {
                                RS_BOOL SwithFlag = RS_FALSE;
                                for (int i = 0; i < 8; i++)
                                {
                                    if (Smainstream[ch].RoiParam[i].RoiSwitch == 1)
                                    {
                                        SwithFlag = RS_TRUE;
                                    }
                                }
                                if (SwithFlag == RS_TRUE)
                                {
                                    RS_U8 leveltmp = Smainstream[ch].RoiParam[0].ROILevel;
                                    Smainstream[ch].RoiParam[0].ROILevel = (leveltmp + 1 > 6) ? 1 : leveltmp + 1;
                                    unsigned int u32ChnParamBitTmp = 0;
                                    SET_BIT_UNINT(&u32ChnParamBitTmp, ch);
                                    SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream, u32ChnParamBitTmp, false);
                                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, SmainstreamBp, Smainstream, u32ChnParamBitTmp);
                                    Smainstream[ch].RoiParam[0].ROILevel = leveltmp;
                                }
                            }
#endif

#if defined(__PLATFORM_MTK_SSC327DE__)
                            isNeedreboot = MainThread::Instance()->JudgeSteamParamNeedReboot(ch, (void *)Smainstream, (void *)SmainstreamBp, 0);
#endif
                        }
                        else if (streamType == MENC_TYPE_SMALLSTREAM)
                        {
                            httpoptlog::WebEventOptLog optlog(NET_CLT_SUBSTREAMSET, atoi(user_name.c_str()), remoteip);

                            if (rep.FindMember(ndResolution, nValue, &objChannel))
                            {
                                const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
                                GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                                if (nValue == RES_QVGA && (pCamera[ch].Rotate == 1 || pCamera[ch].Rotate == 3))
                                {
                                    mapMutualParam[ch] |= 1 << 29;
                                }
                                else
                                {
                                    Ssubstream[ch].Resolution = (RS_U8)nValue;
                                }
                            }

                            if (rep.FindMember(ndFps, nValue, &objChannel))
                            {
                                unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(ch,
                                                                                             (tvsystem_t)pstCameraParam[ch].FlickerCtrl,
                                                                                             (Resolution_E)Ssubstream[ch].Resolution);

                                if (nValue >= 1 && nValue <= u8MaxFps)
                                {
                                    Ssubstream[ch].Fps = (RS_U8)nValue;

                                    for (RS_U8 i = 0; i < sizeof(Ssubstream[ch].RoiParam) / sizeof(Ssubstream[ch].RoiParam[0]); i++)
                                    {
                                        if ((RS_U8)nValue < Ssubstream[ch].RoiParam[i].ROIBgFrameRate)
                                        {
                                            Ssubstream[ch].RoiParam[i].ROIBgFrameRate = (nValue - 1) == 0 ? 1 : (RS_U32)(nValue - 1);
                                        }
                                    }
                                }
                                else
                                {
                                    Transfer = "< " + (ndFps.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (rep.FindMember(ndVideoEncodeType, nValue, &objChannel))
                            {
                                Ssubstream[ch].VideoType = (RS_U8)nValue;

                                if (cpstFuncSwitch->VirtualIFrameEnable)
                                {
                                    if (Ssubstream[ch].VideoType == VT_H264_PLUS || Ssubstream[ch].VideoType == VT_H265_PLUS)
                                    {
#ifdef _SDK_SC338Q_64M_
                                        std::map<int, int> funOn = CIntelligent::Instance()->CheckMutualType(ch, E_INT_CONTROL_MAX);
                                        for (auto iter = funOn.begin(); iter != funOn.end(); iter++)
                                        {
                                            mapMutualFunc[iter->first] |= iter->second;
                                        }
#endif

#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC379G__) || \
    defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_NT9856X__)
                                        if (cpstFuncSwitch->SupportRoi && RoiSwitchJudge(ch, streamType))
                                        {
                                            mapMutualParam[ch] |= 1 << 28;
                                        }
#endif

                                        if (Ssubstream[ch].VideoType == VT_H264_PLUS)
                                        {
                                            Ssubstream[ch].VideoType = VT_H264;
                                            Ssubstream[ch].UseVideoTypePlus = 1;
                                        }
                                        else if (Ssubstream[ch].VideoType == VT_H265_PLUS)
                                        {
                                            Ssubstream[ch].VideoType = VT_H265;
                                            Ssubstream[ch].UseVideoTypePlus = 1;
                                        }
                                        else
                                        {
                                            Ssubstream[ch].UseVideoTypePlus = 1;
                                        }
                                    }
                                    else
                                    {
                                        Ssubstream[ch].UseVideoTypePlus = 0;
                                    }

                                    // 338q
#ifdef _SDK_SC338Q_64M_
                                    if (Ssubstream[ch].UseVideoTypePlus != SsubstreamBp[ch].UseVideoTypePlus)
                                    {
                                        isNeedreboot = RS_TRUE;
                                    }
#endif
                                }
                            }
#ifdef _SUPPORT_RTMP_
                            if (Ssubstream[ch].VideoType == VT_H265 || Ssubstream[ch].VideoType == VT_H265_PLUS || Ssubstream[ch].VideoType == VT_MJPEG)
                            {
                                const IpcSysJsonPara::Rtmp_t *stRtmp_t = NULL;
                                GetStructPtrM(stRtmp_t, IpcSysJsonPara::Rtmp_t, IpcSysJsonPara::TYPE_NETWORK_RTMP);
                                if (stRtmp_t->rtmp_switch && stRtmp_t->stream_type == 1)
                                {
#if (MAX_CHN_NUM > 1)
                                    int j = 0;
                                    for (; j < GetMaxChnNum(); j++)
                                    {
                                        if (CHK_BIT(&stRtmp_t->rtmp_channel, j))
                                            break;
                                    }
                                    if (j == ch)
                                        return rep.SetRespond(0, "RTMP is currently streaming. Please close RTMP first.", "close_rtmp_first", 400, 0);
#else
                                    return rep.SetRespond(0, "RTMP is currently streaming. Please close RTMP first.", "close_rtmp_first", 400, 0);
#endif
                                }
                            }
#endif
                            if (Ssubstream[ch].VideoType != 2)
                            {
                                if (rep.FindMember(ndVideoEncodeLevel, nValue, &objChannel))
                                {
                                    Ssubstream[ch].ProfileLevel = (RS_U8)nValue;
                                }
                            }

                            if (rep.FindMember(ndBitrateControl, nValue, &objChannel))
                            {
                                Ssubstream[ch].BitrateType = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndVideoQuality, nValue, &objChannel))
                            {
                                Ssubstream[ch].VideoQuality = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndBitrateMode, nValue, &objChannel))
                            {
                                Ssubstream[ch].BitrateMode = (RS_U8)nValue;
                            }

                            int min = -1, max = -1;
                            vcBitrate.clear();
                            string strBitrate;
                            UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
                            for (RS_S32 k = 0; k < SUB_BITRATE_MAX; k++)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, k);
                            }
#else
                            for (RS_S32 k = 8; k < 23; k++)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, k);
                            }
#endif

                            for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                            {
                                if (bitrateUseFlag & (0x1 << k))
                                {
                                    strBitrate += strBitrateList[k] + ",";
                                }
                            }

                            if (strBitrate.length() > 0)
                            {
                                vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                            }

                            if (rep.FindMember(ndBitrate, nValue, &objChannel))
                            {
                                bool bFindBit = false;
                                vector<string> vcCurBitrate;

                                if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                                {
                                    for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                                    {
                                        if (boost::lexical_cast<int>(vcCurBitrate[k]) == nValue)
                                        {
                                            for (RS_U32 j = 0; j < strBitrateList.size() && j < 32; j++)
                                            {
                                                if (strBitrateList[j] == vcCurBitrate[k])
                                                {
                                                    Ssubstream[ch].Bitrate = j;
                                                    bFindBit = true;
                                                    break;
                                                }
                                            }
                                        }
                                        if (bFindBit)
                                        {
                                            break;
                                        }
                                    }

                                    min = boost::lexical_cast<int>(vcCurBitrate[0]);
                                    max = boost::lexical_cast<int>(vcCurBitrate[vcCurBitrate.size() - 1]);
                                }

                                if (!bFindBit)
                                {
                                    Transfer = "< " + (ndBitrate.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (rep.FindMember(ndCustBitrate, nValue, &objChannel))
                            {
                                if (nValue >= min && nValue <= max)
                                {
                                    Ssubstream[ch].CustomBitrate = nValue;
                                }
                                else
                                {
                                    Transfer = "< " + (ndCustBitrate.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (rep.FindMember(ndAudio, nValue, &objChannel))
                            {
                                Ssubstream[ch].AudioSwitch = nValue;
                            }

                            if (rep.FindMember(ndIFrameInterval, nValue, &objChannel))
                            {
                                Ssubstream[ch].IFrameInterval = nValue;
                            }

                            if (Ssubstream[ch].IFrameInterval > (Ssubstream[ch].Fps * 4))
                            {
                                return rep.SetRespond(0, "IFrameInterval must be less than Fps * 4!", "param_error", 400);
                            }

                            if (rep.HasInValidMember())
                            {
                                optlog.SetOpResult(RE_PARAMETER_ERROR);
                                return rep.SetRespond(0, "The request data error!");
                            }

                            if (Ssubstream[ch].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
                            {
                                stVolumeParam.AudioSwitch = 1;
                                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
                            }

                            

#if defined(_SDK_SC339G_128M_) || defined(_SDK_SC30KQ_128M_)
                            if (Ssubstream[ch].UseVideoTypePlus == 1)
                            {
                                RS_BOOL SwithFlag = RS_FALSE;
                                for (int i = 0; i < 8; i++)
                                {
                                    if (Ssubstream[ch].RoiParam[i].RoiSwitch == 1)
                                    {
                                        SwithFlag = RS_TRUE;
                                    }
                                }
                                if (SwithFlag == RS_TRUE)
                                {
                                    RS_U8 leveltmp = Ssubstream[ch].RoiParam[0].ROILevel;
                                    Ssubstream[ch].RoiParam[0].ROILevel = (leveltmp + 1 > 6) ? 1 : leveltmp + 1;
                                    unsigned int u32ChnParamBitTmp = 0;
                                    SET_BIT_UNINT(&u32ChnParamBitTmp, ch);
                                    SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, Ssubstream, u32ChnParamBitTmp, false);
                                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, SsubstreamBp, Ssubstream, u32ChnParamBitTmp);
                                    Ssubstream[ch].RoiParam[0].ROILevel = leveltmp;
                                }
                            }
#endif
// 327
#if defined(__PLATFORM_MTK_SSC327DE__)
                            isNeedreboot = MainThread::Instance()->JudgeSteamParamNeedReboot(ch, (void *)Ssubstream, (void *)SsubstreamBp, MENC_TYPE_SMALLSTREAM);
#endif
                        }
                        else if ((streamType == MENC_TYPE_MOBILESTREAM) && MediaManage::IsChnSupportMobileStream(ch))
                        {
                            httpoptlog::WebEventOptLog optlog(NET_CLT_MOBILESTREAMSET, atoi(user_name.c_str()), remoteip);

                            if (rep.FindMember(ndMobileStreamEnable, nValue, &objChannel))
                            {
                                Smobilestream[ch].VideoSwtich = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndResolution, nValue, &objChannel))
                            {
                                const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
                                GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                                if (nValue == RES_QVGA && (pCamera[ch].Rotate == 1 || pCamera[ch].Rotate == 3))
                                {
                                    mapMutualParam[ch] |= 1 << 29;
                                }
                                else
                                {
                                    Smobilestream[ch].Resolution = (RS_U8)nValue;
                                }
                            }

                            if (rep.FindMember(ndFps, nValue, &objChannel))
                            {
                                unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(ch,
                                                                                             (tvsystem_t)pstCameraParam[ch].FlickerCtrl,
                                                                                             (Resolution_E)Smobilestream[ch].Resolution);

                                if (nValue >= 1 && nValue <= u8MaxFps)
                                {
                                    Smobilestream[ch].Fps = (RS_U8)nValue;

                                    for (RS_U8 i = 0; i < sizeof(Smobilestream[ch].RoiParam) / sizeof(Smobilestream[ch].RoiParam[0]); i++)
                                    {
                                        if ((RS_U8)nValue <= Smobilestream[ch].RoiParam[i].ROIBgFrameRate)
                                        {
                                            Smobilestream[ch].RoiParam[i].ROIBgFrameRate = (nValue - 1) == 0 ? 1 : (RS_U32)(nValue - 1);
                                        }
                                    }
                                }
                                else
                                {
                                    Transfer = "< " + (ndFps.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (rep.FindMember(ndVideoEncodeType, nValue, &objChannel))
                            {
                                Smobilestream[ch].VideoType = (RS_U8)nValue;

                                if (cpstFuncSwitch->VirtualIFrameEnable)
                                {
                                    if (Smobilestream[ch].VideoType == VT_H264_PLUS || Smobilestream[ch].VideoType == VT_H265_PLUS)
                                    {
#ifdef _SDK_SC338Q_64M_
                                        std::map<int, int> funOn = CIntelligent::Instance()->CheckMutualType(ch, E_INT_CONTROL_MAX);
                                        for (auto iter = funOn.begin(); iter != funOn.end(); iter++)
                                        {
                                            mapMutualFunc[iter->first] |= iter->second;
                                        }
#endif

#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC379G__) || \
    defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_NT9856X__)
                                        if (cpstFuncSwitch->SupportRoi && RoiSwitchJudge(ch, streamType))
                                        {
                                            mapMutualParam[ch] |= 1 << 28;
                                        }
#endif
                                        if (Smobilestream[ch].VideoType == VT_H264_PLUS)
                                        {
                                            Smobilestream[ch].VideoType = VT_H264;
                                            Smobilestream[ch].UseVideoTypePlus = 1;
                                        }
                                        else if (Smobilestream[ch].VideoType == VT_H265_PLUS)
                                        {
                                            Smobilestream[ch].VideoType = VT_H265;
                                            Smobilestream[ch].UseVideoTypePlus = 1;
                                        }
                                        else
                                        {
                                            Smobilestream[ch].UseVideoTypePlus = 1;
                                        }
                                    }
                                    else
                                    {
                                        Smobilestream[ch].UseVideoTypePlus = 0;
                                    }

#ifdef _SDK_SC338Q_64M_
                                    if (Smobilestream->UseVideoTypePlus != SmobilestreamBp->UseVideoTypePlus)
                                    {
                                        isNeedreboot = RS_TRUE;
                                    }
#endif
                                }
                            }

                            if (rep.FindMember(ndVideoEncodeLevel, nValue, &objChannel))
                            {
                                Smobilestream[ch].ProfileLevel = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndBitrateControl, nValue, &objChannel))
                            {
                                Smobilestream[ch].BitrateType = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndVideoQuality, nValue, &objChannel))
                            {
                                Smobilestream[ch].VideoQuality = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndBitrateMode, nValue, &objChannel))
                            {
                                Smobilestream[ch].BitrateMode = (RS_U8)nValue;
                            }

                            int min = -1, max = -1;
                            vcBitrate.clear();
                            string strBitrate;
                            UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
                            for (RS_S32 k = 0; k < SUB_BITRATE_MAX; k++)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, k);
                            }
#else
#if defined(__PLATFORM_NT9852X__)
                            for (RS_S32 k = SUB_BITRATE_16k; k < SUB_BITRATE_2048k; k++)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, k);
                            }
#else
                            for (RS_S32 k = SUB_BITRATE_8k; k < SUB_BITRATE_2048k; k++)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, k);
                            }
#endif
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_)
                            if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] == SENSOR_IMX307_2M) ||
                                (ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] == SENSOR_SC2330) ||
                                (ProductType::Instance()->GetProductTypeInfo()->sensorType[ch] == SENSOR_SC200AI))
                            {
                                const IpcSysJsonPara::CameraParam_t *pCameraParam = NULL;
                                GetStructPtrM(pCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

                                if (pCameraParam[ch].DwdrMode == 0)
                                {
                                    SET_BIT_UNINT(&bitrateUseFlag, SUB_BITRATE_2048k);
                                }
                            }
#endif
#endif

                            for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                            {
                                if (bitrateUseFlag & (0x1 << k))
                                {
                                    strBitrate += strBitrateList[k] + ",";
                                }
                            }

                            if (strBitrate.length() > 0)
                            {
                                vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                            }

                            if (rep.FindMember(ndBitrate, nValue, &objChannel))
                            {
                                bool bFindBit = false;
                                vector<string> vcCurBitrate;

                                if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                                {
                                    for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                                    {
                                        if (boost::lexical_cast<int>(vcCurBitrate[k]) == nValue)
                                        {
                                            for (RS_U32 j = 0; j < strBitrateList.size() && j < 32; j++)
                                            {
                                                if (strBitrateList[j] == vcCurBitrate[k])
                                                {
                                                    Smobilestream[ch].Bitrate = j;
                                                    bFindBit = true;
                                                    break;
                                                }
                                            }
                                        }
                                        if (bFindBit)
                                        {
                                            break;
                                        }
                                    }

                                    min = boost::lexical_cast<int>(vcCurBitrate[0]);
                                    max = boost::lexical_cast<int>(vcCurBitrate[vcCurBitrate.size() - 1]);
                                }

                                if (!bFindBit)
                                {
                                    Transfer = "< " + (ndBitrate.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (rep.FindMember(ndCustBitrate, nValue, &objChannel))
                            {
                                if (nValue >= min && nValue <= max)
                                {
                                    Smobilestream[ch].CustomBitrate = nValue;
                                }
                                else
                                {
                                    Transfer = "< " + (ndCustBitrate.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (rep.FindMember(ndAudio, nValue, &objChannel))
                            {
                                Smobilestream[ch].AudioSwitch = nValue;
                            }

                            if (rep.FindMember(ndIFrameInterval, nValue, &objChannel))
                            {
                                Smobilestream[ch].IFrameInterval = nValue;
                            }

                            if (Smobilestream[ch].IFrameInterval > (Smobilestream[ch].Fps * 4))
                            {
                                return rep.SetRespond(0, "IFrameInterval must be less than Fps * 4!", "param_error", 400);
                            }

                            if (rep.HasInValidMember())
                            {
                                optlog.SetOpResult(RE_PARAMETER_ERROR);
                                return rep.SetRespond(0, "The request data error!");
                            }

                            if (Smobilestream[ch].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
                            {
                                stVolumeParam.AudioSwitch = 1;
                                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
                            }

                           

#if defined(_SDK_SC339G_128M_) || defined(_SDK_SC30KQ_128M_)
                            if (Smobilestream[ch].UseVideoTypePlus == 1)
                            {
                                RS_BOOL SwithFlag = RS_FALSE;
                                for (int i = 0; i < 8; i++)
                                {
                                    if (Smobilestream[ch].RoiParam[i].RoiSwitch == 1)
                                    {
                                        SwithFlag = RS_TRUE;
                                    }
                                }
                                if (SwithFlag == RS_TRUE)
                                {
                                    RS_U8 leveltmp = Smobilestream[ch].RoiParam[0].ROILevel;
                                    Smobilestream[ch].RoiParam[0].ROILevel = (leveltmp + 1 > 6) ? 1 : leveltmp + 1;
                                    unsigned int u32ChnParamBitTmp = 0;
                                    SET_BIT_UNINT(&u32ChnParamBitTmp, ch);
                                    SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, Smobilestream, u32ChnParamBitTmp, false);
                                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, SmobilestreamBp, Smobilestream, u32ChnParamBitTmp);
                                    Smobilestream[ch].RoiParam[0].ROILevel = leveltmp;
                                }
                            }
#endif

#if defined(__PLATFORM_MTK_SSC327DE__)
                            isNeedreboot = MainThread::Instance()->JudgeSteamParamNeedReboot(ch, (void *)Smobilestream, (void *)SmobilestreamBp, MENC_TYPE_MOBILESTREAM);
#endif
                        }
#ifdef _SUPPORT_STREAM_FOURTH_
                        else if (streamType == MENC_TYPE_FOURTHSTREAM)
                        {
                            if (rep.FindMember(ndFourthStreamEnable, nValue, &objChannel))
                            {
                                Sfourthstream[ch].VideoSwtich = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndResolution, nValue, &objChannel))
                            {
                                Sfourthstream[ch].Resolution = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndFps, nValue, &objChannel))
                            {
                                unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(ch,
                                                                                             (tvsystem_t)pstCameraParam[ch].FlickerCtrl,
                                                                                             (Resolution_E)Smobilestream[ch].Resolution);

                                if (nValue >= 1 && nValue <= u8MaxFps)
                                {
                                    Sfourthstream[ch].Fps = (RS_U8)nValue;

                                    for (RS_U8 i = 0; i < sizeof(Sfourthstream[ch].RoiParam) / sizeof(Sfourthstream[ch].RoiParam[0]); i++)
                                    {
                                        if ((RS_U8)nValue <= Sfourthstream[ch].RoiParam[i].ROIBgFrameRate)
                                        {
                                            Sfourthstream[ch].RoiParam[i].ROIBgFrameRate = (nValue - 1) == 0 ? 1 : (RS_U32)(nValue - 1);
                                        }
                                    }
                                }
                                else
                                {
                                    Transfer = "< " + (ndFps.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (rep.FindMember(ndVideoEncodeType, nValue, &objChannel))
                            {
                                Sfourthstream[ch].VideoType = (RS_U8)nValue;

                                if (pCMainThread()->m_pSysPara->getFuncSwitch()->VirtualIFrameEnable)
                                {
                                    if (Sfourthstream[ch].VideoType == VT_H264_PLUS || Sfourthstream[ch].VideoType == VT_H265_PLUS)
                                    {
#ifdef _SDK_SC338Q_64M_
                                        if (CHK_BIT_UNINT(&s32IntValue, E_INT_CONTROL_SMD))
                                        {
                                            mapMutualFunc[ch] |= 1 << E_INT_CONTROL_SMD;
                                        }
                                        else
                                        {
                                            if (s32AiValue > 0)
                                            {
                                                mapMutualParam[ch] |= 1 << 22;
                                            }
                                        }
#endif

#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC379G__) || \
    defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_NT9856X__)
                                        if (cpstFuncSwitch->SupportRoi && RoiSwitchJudge(ch, streamType))
                                        {
                                            mapMutualParam[ch] |= 1 << 28;
                                        }
#endif

                                        if (Sfourthstream[ch].VideoType == VT_H264_PLUS)
                                        {
                                            Sfourthstream[ch].VideoType = VT_H264;
                                            Sfourthstream[ch].UseVideoTypePlus = 1;
                                        }
                                        else if (Sfourthstream[ch].VideoType == VT_H265_PLUS)
                                        {
                                            Sfourthstream[ch].VideoType = VT_H265;
                                            Sfourthstream[ch].UseVideoTypePlus = 1;
                                        }
                                        else
                                        {
                                            Sfourthstream[ch].UseVideoTypePlus = 1;
                                        }
                                    }
                                    else
                                    {
                                        Sfourthstream[ch].UseVideoTypePlus = 0;
                                    }

#ifdef _SDK_SC338Q_64M_
                                    if (Sfourthstream->UseVideoTypePlus != SfourthstreamBp->UseVideoTypePlus)
                                    {
                                        isNeedreboot = RS_TRUE;
                                    }
#endif
                                }
                            }

                            if (rep.FindMember(ndVideoEncodeLevel, nValue, &objChannel))
                            {
                                Sfourthstream[ch].ProfileLevel = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndBitrateControl, nValue, &objChannel))
                            {
                                Sfourthstream[ch].BitrateType = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndVideoQuality, nValue, &objChannel))
                            {
                                Sfourthstream[ch].VideoQuality = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndBitrateMode, nValue, &objChannel))
                            {
                                Sfourthstream[ch].BitrateMode = (RS_U8)nValue;
                            }

                            int min = -1, max = -1;
                            vcBitrate.clear();
                            string strBitrate;
                            UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
                            for (RS_S32 k = 0; k < SUB_BITRATE_MAX; k++)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, k);
                            }
#else
                            for (RS_S32 k = 0; k < 20; k++)
                            {
                                SET_BIT_UNINT(&bitrateUseFlag, k);
                            }
#endif

                            for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                            {
                                if (bitrateUseFlag & (0x1 << k))
                                {
                                    strBitrate += strBitrateList[k] + ",";
                                }
                            }

                            if (strBitrate.length() > 0)
                            {
                                vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                            }

                            if (rep.FindMember(ndBitrate, nValue, &objChannel))
                            {
                                bool bFindBit = false;
                                vector<string> vcCurBitrate;

                                if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                                {
                                    for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                                    {
                                        if (boost::lexical_cast<int>(vcCurBitrate[k]) == nValue)
                                        {
                                            for (RS_U32 j = 0; j < strBitrateList.size() && j < 32; j++)
                                            {
                                                if (strBitrateList[j] == vcCurBitrate[k])
                                                {
                                                    Sfourthstream[ch].Bitrate = j;
                                                    bFindBit = true;
                                                    break;
                                                }
                                            }
                                        }

                                        if (bFindBit)
                                        {
                                            break;
                                        }
                                    }

                                    min = boost::lexical_cast<int>(vcCurBitrate[0]);
                                    max = boost::lexical_cast<int>(vcCurBitrate[vcCurBitrate.size() - 1]);
                                }

                                if (!bFindBit)
                                {
                                    Transfer = "< " + (ndBitrate.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            if (rep.FindMember(ndCustBitrate, nValue, &objChannel))
                            {
                                if (nValue >= min && nValue <= max)
                                {
                                    Sfourthstream[ch].CustomBitrate = nValue;
                                }
                                else
                                {
                                    Transfer = "< " + (ndCustBitrate.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }

                            
                                if (rep.FindMember(ndAudio, nValue, &objChannel))
                                {
                                    Sfourthstream[ch].AudioSwitch = nValue;
                                }
                            

                            if (rep.FindMember(ndIFrameInterval, nValue, &objChannel))
                            {
                                Sfourthstream[ch].IFrameInterval = nValue;
                            }

                            if (Sfourthstream[ch].IFrameInterval > (Sfourthstream[ch].Fps * 4))
                            {
                                return rep.SetRespond(0, "IFrameInterval must be less than Fps * 4!", "param_error", 400);
                            }

                            if (Sfourthstream[ch].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
                            {
                                stVolumeParam.AudioSwitch = 1;
                                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
                            }

                            

                            // 327
#if defined(__PLATFORM_MTK_SSC327DE__)
                            isNeedreboot = MainThread::Instance()->JudgeSteamParamNeedReboot(ch, (void *)Sfourthstream, (void *)SfourthstreamBp, MENC_TYPE_FOURTHSTREAM);
#endif
                        }
#endif
                    }
                }
            }

            
            if (mapMutualFunc.size())
            {
                CIntelligent::Instance()->CloseMutualAi(E_INT_CONTROL_MAX);
            }

            if (mapMutualParam.size())
            {
                return rep.SetRespondForMutualFunc(ndChannel, 0, "Illegal Operation, aganist the intelligent mutual exclusion !", "part_failed", "illegal_operation", mapMutualParam, false, 400);
            }

            if (memcmp(Smainstream, SmainstreamBp, sizeof(Smainstream)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, SmainstreamBp, Smainstream, u32ChnParamBit);
            }

            if (memcmp(Ssubstream, SsubstreamBp, sizeof(Ssubstream)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, Ssubstream, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, SsubstreamBp, Ssubstream, u32ChnParamBit);

                for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
                {
                    if (CHK_BIT_UNINT(&u32ChnParamBit, s32Chn))
                    {
                        if (Ssubstream[s32Chn].Resolution != SsubstreamBp[s32Chn].Resolution &&
                            (Ssubstream[s32Chn].Resolution == RES_QVGA || SsubstreamBp[s32Chn].Resolution == RES_QVGA))
                        {
                            std::vector<std::string> vesubsUrl;
                            std::string subsUrl = "ChannelConfig/ImageControl/Get";
                            if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                            {
                                vesubsUrl.push_back(subsUrl);
                            }
                            ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vesubsUrl);
                        }
                    }
                }
            }

            if (memcmp(Smobilestream, SmobilestreamBp, sizeof(Smobilestream)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, Smobilestream, u32ChnParamBit, true);
                for (int ch = 0; ch < GetMaxChnNum(); ch++)
                {
                    if (CHK_BIT_BYTE(&u32ChnParamBit, ch) != 0)
                    {
                        std::vector<std::string> vesubsUrl;

                        if (Smobilestream[ch].VideoSwtich != SmobilestreamBp[ch].VideoSwtich) 
                        {
                            ALARM_INFO_S stAlarmInfo;
                            rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
                            stAlarmInfo.AlarmType = STREAM_STATUS_CHANGE;
                            stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
                            stAlarmInfo.RebootResCode = REBOOT_CODE_UNDEF;
                            newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);

                            if (Smobilestream[ch].Resolution == RES_QVGA)
                            {
                                std::string subsUrl = "ChannelConfig/ImageControl/Get";
                                if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                                {
                                    vesubsUrl.push_back(subsUrl);
                                }
                            }
                        }

                        if ((Smobilestream[ch].Resolution != SmobilestreamBp[ch].Resolution) &&
                            (Smobilestream[ch].Resolution == RES_QVGA || SmobilestreamBp[ch].Resolution == RES_QVGA))
                        {
                            std::string subsUrl = "ChannelConfig/ImageControl/Get";
                            if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                            {
                                vesubsUrl.push_back(subsUrl);
                            }
                        }
                        ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vesubsUrl);
                    }
                }

                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, SmobilestreamBp, Smobilestream, u32ChnParamBit, false);
            }

#ifdef _SUPPORT_STREAM_FOURTH_
            if (memcmp(Sfourthstream, SfourthstreamBp, sizeof(Sfourthstream)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, Sfourthstream, u32ChnParamBit, true);
                if (Sfourthstream[ch].VideoSwtich != SfourthstreamBp[ch].VideoSwtich) 
                {
                    ALARM_INFO_S stAlarmInfo;
                    rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
                    stAlarmInfo.AlarmType = STREAM_STATUS_CHANGE;
                    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
                    stAlarmInfo.RebootResCode = REBOOT_CODE_UNDEF;
                    newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
                }
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_FOURTH, SfourthstreamBp, Sfourthstream, u32ChnParamBit);
            }
#endif

            if (isNeedreboot)
            {
                MainThread::Instance()->DelayRebootSystem(2);
                return rep.SetRespond(1);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeMainStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_MainStreamConfig);
    }

    void action_getMainStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_MainStreamConfig);
    }

    void action_setMainStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_MainStreamConfig);
    }

    void action_rangeSubStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_SubStreamConfig);
    }

    void action_getSubStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_SubStreamConfig);
    }

    void action_setSubStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_SubStreamConfig);
    }

    void action_rangeMobileStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_MobileStreamConfig);
    }

    void action_getMobileStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_MobileStreamConfig);
    }

    void action_setMobileStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_MobileStreamConfig);
    }

#ifdef _SUPPORT_STREAM_FOURTH_
    void action_rangeFourthStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_FourthStreamConfig);
    }

    void action_getFourthStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_FourthStreamConfig);
    }

    void action_setFourthStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_FourthStreamConfig);
    }
#endif

    void action_eventstreamConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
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

        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        const IpcSysJsonPara::CameraParam_t *pstCameraParam = NULL;
        GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");

        Size_t size = {0};
        RS_S8 ResStr[16] = {0};
        bool bFind = false;
        string Transfer;
        int nValue = 0;
        RS_U8 Func_Shield_H265 = 0;
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);

        ApiArrayNode ndStreamInfo("streaminfo", 0, 4); /** Full_Frame_Rate info **/
        ApiObjectNode ndStreamInfoItem("");

        ApiNode<bool> ndETRSwitch("amr_switch"); 
        ApiRangeNode<int> ndFps("fps", 1, MAX_STREAM_FPS);
        ApiFixedNode<string, 8> ndResolution("resolution");
        ApiFixedNode<string, 5> ndVideoEncodeType("video_encode_type");
        ndVideoEncodeType.AddValue("H.264", 0);
#ifdef _SUPPORT_CUSTOM_CONFIG_
        Func_Shield_H265 = cpstFuncSwitch->Func_Shield_H265;
#endif

        if (!Func_Shield_H265)
        {
            ndVideoEncodeType.AddValue("H.265", 1);
        }

        if (cpstFuncSwitch->VirtualIFrameEnable)
        {
            ndVideoEncodeType.AddValue("H.264+", 3);
            ndVideoEncodeType.AddValue("H.265+", 4);
        }

        ApiFixedNode<string, 3> ndVideoEncodeLevel("video_encode_level");
        ndVideoEncodeLevel.AddValue("Baseline", 0);
        ndVideoEncodeLevel.AddValue("MainProfile", 1);
        ndVideoEncodeLevel.AddValue("HighProfile", 2);
        ApiFixedNode<string, 1> ndVideoEncodeResRange("video_encode_type_resolution_range");
        ApiFixedNode<string, 1> ndH265EncodeLevel("video_encode_level", list_of("MainProfile"), false, 0);
        ApiFixedNode<string, 3> ndH264EncodeLevel("video_encode_level", list_of("Baseline")("MainProfile")("HighProfile"), false, 0);
        ApiFixedNode<string, 1> ndMJPEGEncodeLevel("video_encode_level", list_of(""), false, 0);
        ApiFixedNode<string, 2> ndBitrateControl("bitrate_control", list_of("CBR")("VBR"), false, 0);
        ApiFixedNode<string, 6> ndVideoQuality("video_quality", list_of("Lowest")("Lower")("Low")("Medium")("Higher")("Highest"), false, 0);
        ApiFixedNode<string, 2> ndBitrateMode("bitrate_mode", list_of("Predefined")("UserDefined"), false, 0);

        vector<string> strBitrateList;
        strBitrateList = GetMainStreamBitrateList();

        ApiRangeNode<int> ndBitrate("bitrate", 8, 100000);
        ApiRangeNode<int> ndCustBitrate("custom_bitrate", 8, 100000);
        ApiObjectNode ndBitrateDefaultValInfo("bitrate_default");
        ApiNode<bool> ndAudio("audio");
        ApiRangeNode<int> ndIFrameInterval("i_frame_interval", 1, MAX_STREAM_FPS * 4);
		ApiFixedNode<string, 1> ndOperType("oper_type", list_of("get_default_data"), false, 0);

        RS_S8 const *EncodeStr[] = {"H.264", "H.265", "MJPEG", "H.264+", "H.265+"};
        int minfps[RES_MAX] = {0}, maxfps[RES_MAX] = {0};
        vector<string> vcBitrate;
        RS_S32 MaxBitrateRange = MAIN_BITRATE_8192k;

        if (type == ACTION_RANGE)
        {
            hl::json::Value objChannel(hl::json::kObjectType);
            rep.AddMember(ndMaxChannel, GetMaxChnNum());

            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
            if (!bFind)
            {
                hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);

                if (retValue != rep.GetData())
                {
                    pChannelInfo = &retValue;
                }
            }

            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[s32Chn], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);
                hl::json::Value &streamInfop = rep.AddItemsMemberRange(ndStreamInfo, &channelItem);
                hl::json::Value &streamItem = rep.AddItemsMemberRange(ndStreamInfoItem, &streamInfop);
                ndResolution.Clear();
                ConfigResFpsRange(minfps, maxfps, MENC_TYPE_BIGSTREAM, ndResolution, s32Chn);
                rep.AddMemberRange(ndResolution, &streamItem);

                hl::json::Value &retFps = rep.AddMemberRange(ndFps, &streamItem, "Each range {min,max} corresponds to one resolution.", "", AutoReply::MODE_RW, false);

                std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(s32Chn, MENC_TYPE_BIGSTREAM);

                for (const auto &pair : vResList)
                {
                    hl::json::Value jvFpsArr(rapidjson::kArrayType);

                    for (int i = minfps[pair]; i <= maxfps[pair]; ++i)
                    {
                        jvFpsArr.PushBack(i, rep.GetDoc().GetAllocator());
                    }

                    rep.AddMemberValueRange(ndFps, jvFpsArr, &retFps);
                }

                vcBitrate.clear();

                for (RS_S32 j = 0; j < vResList.size() && j < 8; ++j)
                {
                    string strBitrate;
                    UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
#if defined(_SDK_SC339G_128M_) || defined(__PLATFORM_MTK_SSC379G__)
                    for (RS_S32 k = MAIN_BITRATE_256k; k <= MAIN_BITRATE_12288k; ++k)
                    {
                        SET_BIT_UNINT(&bitrateUseFlag, k);
                    }
#else
                    for (RS_S32 k = MAIN_BITRATE_256k; k <= MAIN_BITRATE_8192k; ++k)
                    {
                        SET_BIT_UNINT(&bitrateUseFlag, k);
                    }
#endif
#else /* not _SUPPORT_URMET_BITRATE_ */
                    if ((cpstFuncSwitch->FishEyeEnable || cpstFuncSwitch->IPC4KEnable))
                    {
                        pSessionManage()->setUserIntData(sid, MAIN_BITRATE_16384k, SUDT_STREAM_maxBitrate, s32Chn);
                    }
                    else
                    {
                        SET_BIT_UNINT(&bitrateUseFlag, MAIN_BITRATE_3072k);
                    }

#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_)
                    pSessionManage()->setUserIntData(sid, MAIN_BITRATE_4096k, SUDT_STREAM_maxBitrate, s32Chn);
#endif

                    pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate, s32Chn);

                    for (RS_S32 k = MAIN_BITRATE_256k; k <= MaxBitrateRange; ++k)
                    {
                        SET_BIT_UNINT(&bitrateUseFlag, k);
                    }
#endif

                    for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                    {
#ifdef _SUPPORT_URMET_BITRATE_
                        strBitrate += strBitrateList[k] + ",";
#else
                        if (28 < strBitrateList.size())
                        {
                            if (k == 22 && (bitrateUseFlag & (0x1 << 28)))
                            {
                                strBitrate += strBitrateList[28] + ",";
                            }

                            if (k == 25 && (bitrateUseFlag & (0x1 << 30)))
                            {
                                strBitrate += strBitrateList[30] + ",";
                            }
                        }

                        if (k != 28 && k != 30 && bitrateUseFlag & (0x1 << k))
                        {
                            strBitrate += strBitrateList[k] + ",";
                        }
#endif
                    }

                    if (strBitrate.length() > 0)
                    {
                        vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                    }
                }

                 
                hl::json::Value &BitrateDefaultValItem = rep.AddMemberRange(ndBitrateDefaultValInfo, &streamItem);

                for (const auto &pair : SensorManage::Instance()->GetResList(s32Chn, MENC_TYPE_BIGSTREAM))
                {
                    Resolution_E res = pair;

                    size = GetImageSize(res);

                    rs_memset_s(ResStr, sizeof(ResStr), 0, sizeof(ResStr));
                    rs_sprintf_s(ResStr, sizeof(ResStr), "%d x %d", size.w, size.h);

                    Transfer = ResStr;

                    ApiObjectNode ndBitrateResInfo(Transfer);
                    hl::json::Value &BitrateResItem = rep.AddItemsMemberRange(ndBitrateResInfo, &BitrateDefaultValItem);

#ifndef _SUPPORT_URMET_BITRATE_
                    RS_S32 BitrateData[MAX_STREAM_FPS] = {0};
                    GetBitrateData(s32Chn, (MENC_STREAM_TYPE_E)MENC_TYPE_BIGSTREAM, res, cpstFuncSwitch->FishEyeResolutionEnable, BitrateData);
#else
                    RS_S32 UrmetBitrateData[VT_MAX][MAX_STREAM_FPS] = {0};
                    GetBitrateData((MENC_STREAM_TYPE_E)MENC_TYPE_BIGSTREAM, res, cpstFuncSwitch->FishEyeResolutionEnable, UrmetBitrateData);
#endif

                    for (RS_S32 t = minfps[res] - 1; t < maxfps[res]; t++) 
                    {
                        RS_S8 FpsStr[8] = {0};
                        rs_memset_s(FpsStr, sizeof(FpsStr), 0, sizeof(FpsStr));
                        rs_sprintf_s(FpsStr, sizeof(FpsStr), "%d", t + 1); 
                        Transfer = FpsStr;

#ifndef _SUPPORT_URMET_BITRATE_
                        ApiRangeNode<int> ndBitrateFpsInfo(Transfer, 8, 100000);
                        ndBitrateFpsInfo.SetDefaultValue(BitrateData[t]);
                        rep.AddItemsMemberRange(ndBitrateFpsInfo, &BitrateResItem, "", "", AutoReply::MODE_R, true, true);
#else
                        ApiObjectNode ndUrmetBitrateFpsInfo(Transfer);
                        hl::json::Value &BitrateFpsItem = rep.AddItemsMemberRange(ndUrmetBitrateFpsInfo, &BitrateResItem);

                        for (int m = 0; m < ndVideoEncodeType.GetUseCount(); m++)
                        {
                            ndVideoEncodeType.GetDstValueByIndex(m, Transfer);
                            ApiRangeNode<int> ndBitrateVideoEncodeInfo(Transfer, 8, 100000);
                            ndBitrateVideoEncodeInfo.SetDefaultValue(UrmetBitrateData[m][t]);
                            rep.AddItemsMemberRange(ndBitrateVideoEncodeInfo, &BitrateFpsItem, "", "", AutoReply::MODE_R, true, true);
                        }
#endif
                    }
                }

                hl::json::Value &retBitrate = rep.AddMemberRange(ndBitrate, &streamItem, "Each range corresponds to one resolution.", "", AutoReply::MODE_RW, false);
                ndCustBitrate.SetDefaultValue(4096);
                hl::json::Value &retCustBitrate = rep.AddMemberRange(ndCustBitrate, &streamItem, "Each range {min,max} corresponds to one resolution.", "", AutoReply::MODE_RW, false, true);

                for (RS_S32 s = 0; s != ndResolution.GetUseCount(); ++s)
                {
                    hl::json::Value objectArray(rapidjson::kArrayType);
                    int min = -1, max = -1;
                    vector<string> vcCurBitrate;
                    if (stringSplit(vcCurBitrate, vcBitrate[s], ",") != 0)
                    {
                        for (RS_U32 k = 0; k < vcCurBitrate.size(); k++)
                        {
                            objectArray.PushBack(boost::lexical_cast<int>(vcCurBitrate[k]), rep.GetDoc().GetAllocator());
                            if (min == -1)
                            {
                                min = boost::lexical_cast<int>(vcCurBitrate[k]);
                            }

                            max = boost::lexical_cast<int>(vcCurBitrate[k]);
                        }
                    }
                    rep.AddMemberValueRange(ndBitrate, objectArray, &retBitrate);

                    if (min == -1)
                    {
                        max = min = 0;
                    }

                    if (max < min)
                    {
                        max = min;
                    }

                    rep.AddMemberValueRange(ndCustBitrate, min, max, &retCustBitrate, true);
                }

                rep.AddItemsMemberRange(ndVideoEncodeType, &channelItem);

                hl::json::Value &retEncodeLevel = rep.AddItemsMemberRange(ndVideoEncodeLevel, &channelItem, "Each range corresponds to one encodetype.", "", AutoReply::MODE_RW, false);
                hl::json::document::AllocatorType &allocator = rep.GetDoc().GetAllocator();

#define ADD_RANGE_ENCODELEVEL(apiNode)                                             \
    do                                                                             \
    {                                                                              \
        hl::json::Value objectArray(rapidjson::kArrayType);                        \
        for (int i = 0; i < apiNode.GetUseCount(); ++i)                            \
        {                                                                          \
            string dstValue;                                                       \
            if (apiNode.GetDstValueByIndex(i, dstValue))                           \
            {                                                                      \
                hl::json::Value strValue(rapidjson::kStringType);                  \
                string str = boost::lexical_cast<string>(dstValue);                \
                strValue.SetString(str.c_str(), str.length(), allocator);          \
                objectArray.PushBack(strValue, allocator);                         \
            }                                                                      \
        }                                                                          \
        rep.AddMemberValueRange(ndVideoEncodeLevel, objectArray, &retEncodeLevel); \
    } while (0);

                ADD_RANGE_ENCODELEVEL(ndH264EncodeLevel);
                ADD_RANGE_ENCODELEVEL(ndH265EncodeLevel);

                if (cpstFuncSwitch->VirtualIFrameEnable)
                {
                    ADD_RANGE_ENCODELEVEL(ndH264EncodeLevel);
                    ADD_RANGE_ENCODELEVEL(ndH265EncodeLevel);
                }

                hl::json::Value &retEncodeResRange = rep.AddItemsMemberRange(ndVideoEncodeResRange, &channelItem, "Each range corresponds to one encodetype.", "", AutoReply::MODE_RW, false);
                for (int m = 0; m < ndVideoEncodeType.GetUseCount(); m++)
                {
                    hl::json::Value objectArray(rapidjson::kArrayType);
                    for (int i = 0; i < ndResolution.GetUseCount(); ++i)
                    {
#if defined(_SDK_NT98525_)
                        int resValue, encodeTypeValue;
                        ndResolution.GetSrcValueByIndex(i, resValue);
                        ndVideoEncodeType.GetSrcValueByIndex(m, encodeTypeValue);
                        if (resValue == RES_WQHD_5M && (encodeTypeValue == 0 || encodeTypeValue == 3)) 
                        {
                            continue;
                        }
#endif
                        string dstValue;
                        if (ndResolution.GetDstValueByIndex(i, dstValue))
                        {
                            hl::json::Value strValue(rapidjson::kStringType);
                            string str = boost::lexical_cast<string>(dstValue);
                            strValue.SetString(str.c_str(), str.length(), allocator);
                            objectArray.PushBack(strValue, allocator);
                        }
                    }
                    rep.AddMemberValueRange(ndVideoEncodeResRange, objectArray, &retEncodeResRange);
                }

                rep.AddItemsMemberRange(ndBitrateControl, &channelItem);
                rep.AddItemsMemberRange(ndVideoQuality, &channelItem);
                rep.AddItemsMemberRange(ndBitrateMode, &channelItem);

                if (cpstFuncSwitch->AudioShowFlag)
                {
                    
                     rep.AddItemsMemberRange(ndAudio, &channelItem);
                    
                }

                ApiObjectNode ndIFrame_Info("i_frame_interval");
                hl::json::Value &ndIFrame_Item = rep.AddItemsMemberRange(ndIFrame_Info, &channelItem);

                for (RS_S32 s = 0; s != VT_MJPEG; s++) 
                {
                    Transfer.clear();
                    Transfer = EncodeStr[s];
                    ApiRangeNode<int> ndIFrame_Inter(Transfer, 1, MAX_STREAM_FPS * 4);
                    rep.AddItemsMemberRange(ndIFrame_Inter, &ndIFrame_Item, "", "", AutoReply::MODE_R, true, false);
                }

                rep.AddItemsMemberRange(ndETRSwitch, &channelItem);
            }
        }
        else if (type == ACTION_GET)
        {
			for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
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

				std::string sTransfer;
                int opertype = -1;
                if (rep.FindMember(ndOperType, sTransfer))
                {
                    if (sTransfer == "get_default_data")
                    {
                        opertype = 0;
                    }
                }
				hl::json::Value objChannel(hl::json::kObjectType);

				if(opertype == 0)
				{
					IpcSysJsonPara::MainStreamParam_t pstAlarmDefStream[MAX_CHN_NUM];
					GetStructDefParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, pstAlarmDefStream);
				
					rep.AddMember(ndETRSwitch, pstAlarmDefStream[s32Chn].ETRSwitch, &objChannel);
					ndResolution.Clear();
					ConfigResFpsRange(minfps, maxfps, MENC_TYPE_BIGSTREAM, ndResolution, s32Chn);
					rep.AddMember(ndResolution, pstAlarmDefStream[s32Chn].Resolution, &objChannel);
					rep.AddMember(ndFps, pstAlarmDefStream[s32Chn].Fps, &objChannel);

					vcBitrate.clear();
					string strBitrate;
					UINT bitrateUseFlag = 0;

	#ifdef _SUPPORT_URMET_BITRATE_
	#if defined(_SDK_SC339G_128M_)
					for (RS_S32 k = 0; k < MAIN_BITRATE_MAX; k++)
					{
						SET_BIT_UNINT(&bitrateUseFlag, k);
					}
	#else
					for (RS_S32 k = 0; k < MAIN_BITRATE_10240k; k++)
					{
						SET_BIT_UNINT(&bitrateUseFlag, k);
					}
	#endif
	#else // no _SUPPORT_URMET_BITRATE_
					SET_BIT_UNINT(&bitrateUseFlag, 28);

					pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate, s32Chn);

					for (RS_S32 k = 9; k <= MaxBitrateRange; k++)
					{
						SET_BIT_UNINT(&bitrateUseFlag, k);
					}
	#endif

					for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
					{
	#ifdef _SUPPORT_URMET_BITRATE_
						strBitrate += strBitrateList[k] + ",";
	#else
						if (28 < strBitrateList.size())
						{
							if (k == 22 && (bitrateUseFlag & (0x1 << 28)))
							{
								strBitrate += strBitrateList[28] + ",";
							}

							if (k == 25 && (bitrateUseFlag & (0x1 << 30)))
							{
								strBitrate += strBitrateList[30] + ",";
							}
						}

						if (k != 28 && k != 30 && bitrateUseFlag & (0x1 << k))
						{
							strBitrate += strBitrateList[k] + ",";
						}
	#endif
					}

					if (strBitrate.length() > 0)
					{
						vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
					}

					RS_U8 bit = pstAlarmDefStream[s32Chn].Bitrate;
					bool bFindBit = false;
					vector<string> vcCurBitrate;

					if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
					{
						for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
						{
							if (vcCurBitrate[k] == strBitrateList[bit])
							{
								rep.AddMember(ndBitrate, boost::lexical_cast<int>(strBitrateList[bit]), &objChannel);
								bFindBit = true;
								break;
							}
						}

						if (!bFindBit)
						{
							rep.AddMember(ndBitrate, boost::lexical_cast<int>(vcCurBitrate[0]), &objChannel);
						}
					}

					rep.AddMember(ndBitrateMode, pstAlarmDefStream[s32Chn].BitrateMode, &objChannel);
					rep.AddMember(ndCustBitrate, pstAlarmDefStream[s32Chn].CustomBitrate, &objChannel);

					if (cpstFuncSwitch->VirtualIFrameEnable)
					{
						if (pstAlarmDefStream[s32Chn].UseVideoTypePlus == 1)
						{
							if (pstAlarmDefStream[s32Chn].VideoType == VT_H264 || pstAlarmDefStream[s32Chn].VideoType == VT_H265)
							{
								rep.AddMember(ndVideoEncodeType, pstAlarmDefStream[s32Chn].VideoType + 3, &objChannel);
							}
						}
						else
						{
							rep.AddMember(ndVideoEncodeType, pstAlarmDefStream[s32Chn].VideoType, &objChannel);
						}
					}
					else
					{
						rep.AddMember(ndVideoEncodeType, pstAlarmDefStream[s32Chn].VideoType, &objChannel);
					}

					rep.AddMember(ndVideoEncodeLevel, pstAlarmDefStream[s32Chn].ProfileLevel, &objChannel);
					rep.AddMember(ndBitrateControl, pstAlarmDefStream[s32Chn].BitrateType, &objChannel);
					rep.AddMember(ndVideoQuality, pstAlarmDefStream[s32Chn].VideoQuality, &objChannel);

					if (cpstFuncSwitch->AudioShowFlag &&
						(cpstFuncSwitch->IECustomer != CUSTOMER_HD_PRO_NORMAL && cpstFuncSwitch->IECustomer != CUSTOMER_BNI && cpstFuncSwitch->IECustomer != CUSTOMER_UHDPRO))
					{
						rep.AddMember(ndAudio, pstAlarmDefStream[s32Chn].AudioSwitch, &objChannel);
					}

					rep.AddMember(ndIFrameInterval, pstAlarmDefStream[s32Chn].IFrameInterval, &objChannel);
					rep.AddMember(vcNdChannel[s32Chn], objChannel, pChannelInfo);
				}
				else
				{
					const IpcSysJsonPara::MainStreamParam_t *pstAlarmStream = NULL;
					GetStructPtrM(pstAlarmStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_ALARM);

					rep.AddMember(ndETRSwitch, pstAlarmStream[s32Chn].ETRSwitch, &objChannel);
					ndResolution.Clear();
					ConfigResFpsRange(minfps, maxfps, MENC_TYPE_BIGSTREAM, ndResolution, s32Chn);
					rep.AddMember(ndResolution, pstAlarmStream[s32Chn].Resolution, &objChannel);
					rep.AddMember(ndFps, pstAlarmStream[s32Chn].Fps, &objChannel);

					vcBitrate.clear();
					string strBitrate;
					UINT bitrateUseFlag = 0;

	#ifdef _SUPPORT_URMET_BITRATE_
	#if defined(_SDK_SC339G_128M_)
					for (RS_S32 k = 0; k < MAIN_BITRATE_MAX; k++)
					{
						SET_BIT_UNINT(&bitrateUseFlag, k);
					}
	#else
					for (RS_S32 k = 0; k < MAIN_BITRATE_10240k; k++)
					{
						SET_BIT_UNINT(&bitrateUseFlag, k);
					}
	#endif
	#else // no _SUPPORT_URMET_BITRATE_
					SET_BIT_UNINT(&bitrateUseFlag, 28);

					pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate, s32Chn);

					for (RS_S32 k = 9; k <= MaxBitrateRange; k++)
					{
						SET_BIT_UNINT(&bitrateUseFlag, k);
					}
	#endif

					for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
					{
	#ifdef _SUPPORT_URMET_BITRATE_
						strBitrate += strBitrateList[k] + ",";
	#else
						if (28 < strBitrateList.size())
						{
							if (k == 22 && (bitrateUseFlag & (0x1 << 28)))
							{
								strBitrate += strBitrateList[28] + ",";
							}

							if (k == 25 && (bitrateUseFlag & (0x1 << 30)))
							{
								strBitrate += strBitrateList[30] + ",";
							}
						}

						if (k != 28 && k != 30 && bitrateUseFlag & (0x1 << k))
						{
							strBitrate += strBitrateList[k] + ",";
						}
	#endif
					}

					if (strBitrate.length() > 0)
					{
						vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
					}

					RS_U8 bit = pstAlarmStream[s32Chn].Bitrate;
					bool bFindBit = false;
					vector<string> vcCurBitrate;

					if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
					{
						for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
						{
							if (vcCurBitrate[k] == strBitrateList[bit])
							{
								rep.AddMember(ndBitrate, boost::lexical_cast<int>(strBitrateList[bit]), &objChannel);
								bFindBit = true;
								break;
							}
						}

						if (!bFindBit)
						{
							rep.AddMember(ndBitrate, boost::lexical_cast<int>(vcCurBitrate[0]), &objChannel);
						}
					}

					rep.AddMember(ndBitrateMode, pstAlarmStream[s32Chn].BitrateMode, &objChannel);
					rep.AddMember(ndCustBitrate, pstAlarmStream[s32Chn].CustomBitrate, &objChannel);

					if (cpstFuncSwitch->VirtualIFrameEnable)
					{
						if (pstAlarmStream[s32Chn].UseVideoTypePlus == 1)
						{
							if (pstAlarmStream[s32Chn].VideoType == VT_H264 || pstAlarmStream[s32Chn].VideoType == VT_H265)
							{
								rep.AddMember(ndVideoEncodeType, pstAlarmStream[s32Chn].VideoType + 3, &objChannel);
							}
						}
						else
						{
							rep.AddMember(ndVideoEncodeType, pstAlarmStream[s32Chn].VideoType, &objChannel);
						}
					}
					else
					{
						rep.AddMember(ndVideoEncodeType, pstAlarmStream[s32Chn].VideoType, &objChannel);
					}

					rep.AddMember(ndVideoEncodeLevel, pstAlarmStream[s32Chn].ProfileLevel, &objChannel);
					rep.AddMember(ndBitrateControl, pstAlarmStream[s32Chn].BitrateType, &objChannel);
					rep.AddMember(ndVideoQuality, pstAlarmStream[s32Chn].VideoQuality, &objChannel);

                	if (cpstFuncSwitch->AudioShowFlag )
					{
						rep.AddMember(ndAudio, pstAlarmStream[s32Chn].AudioSwitch, &objChannel);
					}

					rep.AddMember(ndIFrameInterval, pstAlarmStream[s32Chn].IFrameInterval, &objChannel);
					rep.AddMember(vcNdChannel[s32Chn], objChannel, pChannelInfo);
				}
			}
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::MainStreamParam_t stAlarmStream[MAX_CHN_NUM]{}, stAlarmStreamBp[MAX_CHN_NUM]{};
            IpcSysJsonPara::VolumeParam_t stVolumeParam{}, stVolumeParamBp{};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
            rs_memcpy_s(stAlarmStreamBp, sizeof(stAlarmStreamBp), stAlarmStream, sizeof(stAlarmStream));
            rs_memcpy_s(&stVolumeParamBp, sizeof(stVolumeParamBp), &stVolumeParam, sizeof(stVolumeParam));
            const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
			GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);

            unsigned int u32ChnParamBit = 0;

            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[s32Chn], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);

                        if (rep.FindMember(ndETRSwitch, nValue, &objChannel))
                        {
                            stAlarmStream[s32Chn].ETRSwitch = (RS_U8)nValue;
                        }

                        ndResolution.Clear();
                        ConfigResFpsRange(minfps, maxfps, MENC_TYPE_BIGSTREAM, ndResolution, s32Chn);
#ifdef _SDK_NT98525_
                        char buf[32]{};
                        string Transfer;
                        Resolution_E res = SensorManage::Instance()->GetMaxRes(s32Chn, MENC_TYPE_BIGSTREAM);
                        Size_t size = GetImageSize(res);
                        rs_sprintf_s(buf, sizeof(buf), "%d x %d", size.w, size.h);
                        Transfer = buf;
                        ndResolution.AddValue(Transfer, res);
#endif

                        if (rep.FindMember(ndResolution, nValue, &objChannel))
                        {
                            stAlarmStream[s32Chn].Resolution = (RS_U8)nValue;
                        }

                        if (rep.FindMember(ndFps, nValue, &objChannel))
                        {
                            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(s32Chn,
                                                                                         (tvsystem_t)pstCameraParam[s32Chn].FlickerCtrl,
                                                                                         (Resolution_E)stAlarmStream[s32Chn].Resolution);

                            if (nValue >= 1 && nValue <= u8MaxFps)
                            {
                                stAlarmStream[s32Chn].Fps = (RS_U8)nValue;

                                for (RS_U8 i = 0; i < sizeof(stAlarmStream[s32Chn].RoiParam) / sizeof(stAlarmStream[s32Chn].RoiParam[0]); i++)
                                {
                                    if ((RS_U8)nValue <= stAlarmStream[s32Chn].RoiParam[i].ROIBgFrameRate)
                                    {
                                        stAlarmStream[s32Chn].RoiParam[i].ROIBgFrameRate = (nValue - 1) == 0 ? 1 : (RS_U32)(nValue - 1);
                                    }
                                }
                            }
                            else
                            {
                                Transfer = "< " + (ndFps.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                rep.AddInValidMember(Transfer);
                            }
                        }

                        if (rep.FindMember(ndVideoEncodeType, nValue, &objChannel))
                        {
                            stAlarmStream[s32Chn].VideoType = (RS_U8)nValue;
#if defined(_SDK_NT98525_)
                            if ((stAlarmStream[s32Chn].VideoType == VT_H264 || stAlarmStream[s32Chn].VideoType == VT_H264_PLUS) &&
                                (stAlarmStream[s32Chn].Resolution == RES_WQHD_5M))
                            {
                                std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(chn, MENC_TYPE_BIGSTREAM);
                                stAlarmStream[s32Chn].Resolution = vResList[vResList.size() - 2];
                            }
#endif

                            if (cpstFuncSwitch->VirtualIFrameEnable)
                            {
                                if (stAlarmStream[s32Chn].VideoType == VT_H264_PLUS || stAlarmStream[s32Chn].VideoType == VT_H265_PLUS)
                                {
                                    if (stAlarmStream[s32Chn].VideoType == VT_H264_PLUS)
                                    {
                                        stAlarmStream[s32Chn].VideoType = VT_H264;
                                        stAlarmStream[s32Chn].UseVideoTypePlus = 1;
                                    }
                                    else if (stAlarmStream[s32Chn].VideoType == VT_H265_PLUS)
                                    {
                                        stAlarmStream[s32Chn].VideoType = VT_H265;
                                        stAlarmStream[s32Chn].UseVideoTypePlus = 1;
                                    }
                                    else
                                    {
                                        stAlarmStream[s32Chn].UseVideoTypePlus = 1;
                                    }
                                }
                                else
                                {
                                    stAlarmStream[s32Chn].UseVideoTypePlus = 0;
                                }
                            }
                        }

                        if (rep.FindMember(ndVideoEncodeLevel, nValue, &objChannel))
                        {
                            stAlarmStream[s32Chn].ProfileLevel = (RS_U8)nValue;
                        }

                        if (rep.FindMember(ndBitrateControl, nValue, &objChannel))
                        {
                            stAlarmStream[s32Chn].BitrateType = (RS_U8)nValue;
                        }

                        if (rep.FindMember(ndVideoQuality, nValue, &objChannel))
                        {
                            stAlarmStream[s32Chn].VideoQuality = (RS_U8)nValue;
                        }

                        if (rep.FindMember(ndBitrateMode, nValue, &objChannel))
                        {
                            stAlarmStream[s32Chn].BitrateMode = (RS_U8)nValue;
                        }

                        int min = -1, max = -1;
                        vcBitrate.clear();
                        string strBitrate;
                        UINT bitrateUseFlag = 0;

#ifdef _SUPPORT_URMET_BITRATE_
#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__)
                        for (RS_S32 k = 0; k < MAIN_BITRATE_MAX; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#else
                        for (RS_S32 k = 0; k < MAIN_BITRATE_10240k; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif
#else // no _SUPPORT_URMET_BITRATE_
                        SET_BIT_UNINT(&bitrateUseFlag, 28);

                        pSessionManage()->getUserIntData(sid, MaxBitrateRange, MAIN_BITRATE_8192k, SUDT_STREAM_maxBitrate, s32Chn);

                        for (RS_S32 k = 9; k <= MaxBitrateRange; k++)
                        {
                            SET_BIT_UNINT(&bitrateUseFlag, k);
                        }
#endif

                        for (RS_U32 k = 0; k < strBitrateList.size() && k < 32; k++)
                        {
                            if (28 < strBitrateList.size())
                            {
                                if (k == 22 && (bitrateUseFlag & (0x1 << 28)))
                                {
                                    strBitrate += strBitrateList[28] + ",";
                                }

                                if (k == 25 && (bitrateUseFlag & (0x1 << 30)))
                                {
                                    strBitrate += strBitrateList[30] + ",";
                                }
                            }

                            if (k != 28 && k != 30 && bitrateUseFlag & (0x1 << k))
                            {
                                strBitrate += strBitrateList[k] + ",";
                            }
                        }

                        if (strBitrate.length() > 0)
                        {
                            vcBitrate.push_back(strBitrate.erase(strBitrate.length() - 1, 1));
                        }

                        if (rep.FindMember(ndBitrate, nValue, &objChannel))
                        {
                            bool bFindBit = false;
                            vector<string> vcCurBitrate;

                            if (stringSplit(vcCurBitrate, vcBitrate[0], ",") != 0)
                            {
                                for (RS_U32 k = 0; k < vcCurBitrate.size() && k < 32; k++)
                                {
                                    if (boost::lexical_cast<int>(vcCurBitrate[k]) == nValue)
                                    {
                                        for (RS_U32 j = 0; j < strBitrateList.size() && j < 32; j++)
                                        {
                                            if (strBitrateList[j] == vcCurBitrate[k])
                                            {
                                                stAlarmStream[s32Chn].Bitrate = j;
                                                bFindBit = true;
                                                break;
                                            }
                                        }
                                    }

                                    if (bFindBit)
                                    {
                                        break;
                                    }
                                }

                                min = boost::lexical_cast<int>(vcCurBitrate[0]);
                                max = boost::lexical_cast<int>(vcCurBitrate[vcCurBitrate.size() - 1]);
                            }

                            if (!bFindBit)
                            {
                                Transfer = "< " + (ndBitrate.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                rep.AddInValidMember(Transfer);
                            }
                        }

                        if (rep.FindMember(ndCustBitrate, nValue, &objChannel))
                        {
                            if (nValue >= min && nValue <= max)
                            {
                                stAlarmStream[s32Chn].CustomBitrate = nValue;
                            }
                            else
                            {
                                Transfer = "< " + (ndCustBitrate.ObjName() + " [" + boost::lexical_cast<string>(nValue) + "] out of range >,");
                                rep.AddInValidMember(Transfer);
                            }
                        }

                        
                            if (cpstFuncSwitch->AudioShowFlag)
                            {
                                if (rep.FindMember(ndAudio, nValue, &objChannel))
                                {
                                    stAlarmStream[s32Chn].AudioSwitch = nValue;
                                }
                            }
                        

                        if (rep.FindMember(ndIFrameInterval, nValue, &objChannel))
                        {
                            stAlarmStream[s32Chn].IFrameInterval = nValue;
                        }

                        if (stAlarmStream[s32Chn].IFrameInterval > (pstMainStream[s32Chn].Fps * 4))
                        {
                            return rep.SetRespond(0, "IFrameInterval must be less than Fps * 4!", "param_error", 400);
                        }

                        if (rep.HasInValidMember())
                        {
                            return rep.SetRespond(0, "The request data error!");
                        }
                    }
                }
            }

            bool bStreamAudioSwitch = false;
            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                if (stAlarmStream[s32Chn].AudioSwitch)
                {
                    bStreamAudioSwitch = true;
                    break;
                }
            }
            if (bStreamAudioSwitch && stVolumeParam.AudioSwitch == 0)
            {
                stVolumeParam.AudioSwitch = 1;
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
            }

            if (memcmp(stAlarmStream, stAlarmStreamBp, sizeof(stAlarmStream)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream, u32ChnParamBit, true);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeEventStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_EventStreamConfig);
    }

    void action_getEventStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_EventStreamConfig);
    }

    void action_setEventStreamConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_EventStreamConfig);
    }

#ifdef _SUPPORT_SDCAPTURE_
    void action_captureConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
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

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);

        ApiNode<bool> ndAutoCapture("auto_capture");
        ApiFixedNode<int, 7> ndNormalInterval("normal_interval", list_of(5)(10)(30)(60)(600)(1800)(3600), false, 0);
        ApiFixedNode<int, 7> ndAlarmInterval("alarm_interval", list_of(5)(10)(30)(60)(600)(1800)(3600), false, 0);
#ifdef __PLATFORM_MTK_SSC369G__
        ApiNode<bool> ndSupportCopy("support_copy");
        ApiFixedNode<string, 1> ndCopyChn("copy_ch", list_of("all"), false, 0);
#endif
        ApiRangeNode<int> ndAutoCaptureMaxOpenNum("auto_capture_max_openNum", 0, MAX_CHN_NUM);

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
#ifdef __PLATFORM_MTK_SSC369G__
            rep.AddMember(ndSupportCopy, true);
#endif

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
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

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);
                rep.AddItemsMemberRange(ndAutoCapture, &channelItem);
                rep.AddItemsMemberRange(ndNormalInterval, &channelItem, "", "second");
                rep.AddItemsMemberRange(ndAlarmInterval, &channelItem, "", "second");
#ifdef __PLATFORM_MTK_SSC369G__
                rep.AddItemsMemberRange(ndCopyChn, &channelItem);
#endif
            }

            rep.AddMember(ndAutoCaptureMaxOpenNum, GetMaxChnNum());
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::CaptureParam_t *pstCaptrueParam = NULL;
            GetStructPtrM(pstCaptrueParam, IpcSysJsonPara::CaptureParam_t, IpcSysJsonPara::TYPE_RECORD_CAPTURE);

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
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
                rep.AddMember(ndAutoCapture, pstCaptrueParam[ch].ChnSwitch, &objChannel);
                rep.AddMember(ndNormalInterval, pstCaptrueParam[ch].NormalCapInterval, &objChannel);
                rep.AddMember(ndAlarmInterval, pstCaptrueParam[ch].AlarmCapInterval, &objChannel);
#ifdef __PLATFORM_MTK_SSC369G__
                rep.AddMember(ndCopyChn, 0, &objChannel);
#endif
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            int nValue = 0;
            unsigned int u32ChnParamBit = 0;
            IpcSysJsonPara::CaptureParam_t stCaptureParam[MAX_CHN_NUM], stCaptureParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_CAPTURE, stCaptureParam);
            rs_memcpy_s(stCaptureParamBp, sizeof(stCaptureParamBp), stCaptureParam, sizeof(stCaptureParam));

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                bool bFind = false;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                httpoptlog::WebEventOptLog optlog(NET_CLT_CAPTURE, atoi(user_name.c_str()), remoteip, "Capture Param");
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, ch);

                        if (rep.FindMember(ndAutoCapture, nValue, &objChannel))
                            stCaptureParam[ch].ChnSwitch = nValue;
                        if (rep.FindMember(ndNormalInterval, nValue, &objChannel))
                            stCaptureParam[ch].NormalCapInterval = nValue;
                        if (rep.FindMember(ndAlarmInterval, nValue, &objChannel))
                            stCaptureParam[ch].AlarmCapInterval = nValue;
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(stCaptureParam, stCaptureParamBp, sizeof(stCaptureParam)) != 0)
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_CAPTURE, stCaptureParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_CAPTURE, stCaptureParamBp, stCaptureParam, u32ChnParamBit);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeCaptureConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Capture);
    }

    void action_getCaptureConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Capture);
    }

    void action_setCaptureConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Capture);
    }
#endif

    void action_StreamUrlConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        ApiArrayNode ndChannelInfo("channel_info", 0, 1);
        ApiObjectNode ndChannelInfoItem("");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<string> ndMainstream("mainstream_url", 0, 256);
        ApiRangeNode<string> ndSubstream("substream_url", 0, 256);
        ApiRangeNode<string> ndMobilestream("mobile_stream_url", 0, 256);

        string Transfer;
        char buf[64];
        RS_U8 u8IpAddr[4] = {0};
        NetInterface::Instance()->GetNetworkState(NULL, NULL, u8IpAddr, NULL, NULL, "eth0");
        const IpcSysJsonPara::NetGeneralParam_t *pNetGenParam = NULL;
        GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
        for (int ch = ndChannelInfo.GetMinSize(); ch != ndChannelInfo.GetMaxSize(); ++ch)
        {
            hl::json::Value objChannel(hl::json::kObjectType);
            rep.AddMember(ndChannel, ch, &objChannel);
            {
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                rs_sprintf_s(buf, sizeof(buf), "rtsp://%d.%d.%d.%d:%d/rtsp/streaming?channel=%d&subtype=0", u8IpAddr[0],
                             u8IpAddr[1],
                             u8IpAddr[2],
                             u8IpAddr[3],
                             pNetGenParam->u16RtspPortEx, ch);
                Transfer = buf;
                rep.AddMember(ndMainstream, Transfer, &objChannel);
            }

            {
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                rs_sprintf_s(buf, sizeof(buf), "rtsp://%d.%d.%d.%d:%d/rtsp/streaming?channel=%d&subtype=1", u8IpAddr[0],
                             u8IpAddr[1],
                             u8IpAddr[2],
                             u8IpAddr[3],
                             pNetGenParam->u16RtspPortEx, ch);
                Transfer = buf;
                rep.AddMember(ndSubstream, Transfer, &objChannel);
            }

            {
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                rs_sprintf_s(buf, sizeof(buf), "rtsp://%d.%d.%d.%d:%d/rtsp/streaming?channel=%d&subtype=2", u8IpAddr[0],
                             u8IpAddr[1],
                             u8IpAddr[2],
                             u8IpAddr[3],
                             pNetGenParam->u16RtspPortEx, ch);
                Transfer = buf;
                rep.AddMember(ndMobilestream, Transfer, &objChannel);
            }
            rep.AddMember(ndChannelInfo, ndChannelInfoItem, objChannel);
        }

        return rep.SetRespond(1);
    }

    void action_getStreamUrlConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        action_StreamUrlConfig(*v, handle, user_name, remoteip, ACTION_GET);
    }
}
