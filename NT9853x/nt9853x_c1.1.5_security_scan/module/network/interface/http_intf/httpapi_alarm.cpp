#include "lightsiren_manager.h"
#include "alarmlist.h"
#include "rsprivate.h"
#include "usermanage.h"
#include "httpapi_optlog.h"
#include "httpapi_common.h"
#include "httpapi_alarm.h"
#include "httpapi_session.h"
#ifdef _SUPPORT_EVENTPUSH_
#include "rskeyagreement.h"
#endif
#include "systimemanage.h"
#include "hddmanage.h"
#if defined(_SUPPORT_COLLECTVOICE_)
#include "collect_voice.h"
#include <iostream>
#include <fstream>
#include "base64.h"
#endif
#include "disarmmanage.h"
#include "rsapplyparams.h"
#ifdef _SUPPORT_INT_V3_
#include "int_analyse.h"
#endif
#include "alarmmanage.h"
#include "alarmio.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_cloud.h"
#endif
#include "cmder.h"
#include "upgrade.h"
#include <random>
#include "product_category_manage.h"

#define MAX_COMBINEDALARM_NUM 16

namespace mini_http
{
    static void UpdateRecFgList(std::list<AlarmUpRecordInfo> &chRecodEveFg, RS_S32 s32Channel, RecordFlag_E eRecFG, RS_S32 s32RecordStatus, bool bEndType)
    {
        if (eRecFG == NONE_RECORD_FG_E)
        {
            return;
        }

        
        if (bEndType && (s32RecordStatus == 0))
        {
            for (auto it = chRecodEveFg.begin(); it != chRecodEveFg.end(); it++)
            {
                if (((*it).recordFg == eRecFG) && ((*it).channel == s32Channel))
                {
                    chRecodEveFg.erase(it);
                    break;
                }
            }
        }
        else if (bEndType == false)
        {
            AlarmUpRecordInfo stAlarmUpRecordInfo;
            stAlarmUpRecordInfo.recordFg = eRecFG;
            stAlarmUpRecordInfo.isRecord = s32RecordStatus ? RS_TRUE : RS_FALSE;
            stAlarmUpRecordInfo.channel = s32Channel;

            bool bNeedPush = true;
            for (auto it = chRecodEveFg.begin(); it != chRecodEveFg.end(); it++)
            {
                if (((*it).recordFg == eRecFG) && ((*it).channel == s32Channel))
                {
                    
                    if ((*it).isRecord != s32RecordStatus)
                    {
                        chRecodEveFg.erase(it);
                        chRecodEveFg.push_back(stAlarmUpRecordInfo);
                    }

                    bNeedPush = false;
                    break;
                }
            }

            if (bNeedPush)
            {
                
                chRecodEveFg.push_back(stAlarmUpRecordInfo);
            }
        }
    }

    static void UpRecordFg(std::list<AlarmUpRecordInfo> &listRecodEveFg, int channel, AutoReply &rep, hl::json::Value &objRecordFg)
    {
        bool prewHddStateOK = false;
        vector<PrewHddStateFlag> all_hddinfo = getPreviewHddState();

        if (all_hddinfo.end() != find(all_hddinfo.begin(), all_hddinfo.end(), PHSF_OK))
        {
            prewHddStateOK = true;
        }

        ApiFixedNode<string, 2> ndRecFlagM("m", list_of("R")("G"), false, 0);   
        ApiFixedNode<string, 2> ndRecFlagI("i", list_of("R")("G"), false, 0);   
        ApiFixedNode<string, 2> ndRecFlagP("p", list_of("R")("G"), false, 0);   
        ApiFixedNode<string, 2> ndRecFlagS("s", list_of("R")("G"), false, 0);   
        ApiFixedNode<string, 2> ndRecFlagR("r", list_of("SR")("MR"), false, 0); 
        ApiFixedNode<string, 2> ndRecFlagH("h", list_of("R"), false, 0);        
        ApiFixedNode<string, 2> ndRecFlagC("c", list_of("R")("G"), false, 0);   //

        ApiFixedNode<string, 2> intbuf[] = {ndRecFlagR, ndRecFlagR, ndRecFlagM, ndRecFlagI,
                                            ndRecFlagP, ndRecFlagS, ndRecFlagH};
        std::vector<ApiFixedNode<string, 2>> vNode(intbuf, intbuf + 7);
        bool isSupportRec = pIpcJParmManage().getFuncSwitch()->RecToFileEnable ? true : false;

        if (!listRecodEveFg.empty())
        {
            for (std::list<AlarmUpRecordInfo>::iterator it = listRecodEveFg.begin(); it != listRecodEveFg.end(); ++it)
            {
                if (channel != (*it).channel)
                {
                    continue;
                }

                int reFg = (*it).recordFg;

                if (reFg > 0)
                {
                    if (isSupportRec && prewHddStateOK)
                    {
                        if ((reFg == PLAN_NORMAL_RECORD_FG_E || reFg == MANUAL_NORMAL_RECORD_FG_E))
                        {
                            rep.AddMember(vNode[reFg - 1], reFg == PLAN_NORMAL_RECORD_FG_E ? 0 : 1, &objRecordFg);
                        }
                        else
                        {
                            rep.AddMember(vNode[reFg - 1], (*it).isRecord == RS_TRUE ? 0 : 1, &objRecordFg);
                            if ((*it).isRecord)
                            {
                                rep.AddMember(vNode[PLAN_NORMAL_RECORD_FG_E - 1], 0, &objRecordFg);
                            }
                        }
                    }
                    else if (isSupportRec && !prewHddStateOK)
                    {
                        if (reFg == HARD_DOSK_RECORD_FG_E)
                        {
                            rep.AddMember(vNode[reFg - 1], 0, &objRecordFg);
                        }
                        else if (reFg != PLAN_NORMAL_RECORD_FG_E && reFg != MANUAL_NORMAL_RECORD_FG_E)
                        {
                            rep.AddMember(vNode[reFg - 1], (*it).isRecord == RS_TRUE ? 0 : 1, &objRecordFg);
                        }
                    }
                    else
                    {
                        rep.AddMember(vNode[reFg - 1], (*it).isRecord == RS_TRUE ? 0 : 1, &objRecordFg);
                    }
                }
            }
        }
    }

     
    void getIntAlarmSubTypeInfoMap(std::map<int, INT_ALARM_STAT_INFO_t> &tsubtypemap)
    {
        INT_ALARM_STAT_INFO_t alarmStatInfo{};

        alarmStatInfo.alarmType = ALARM_OSC;
        alarmStatInfo.jsonStr = "sod";
        tsubtypemap[INT_STAT_OSC] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_PEALINE;
        alarmStatInfo.jsonStr = "lcd";
        tsubtypemap[INT_STAT_LCD] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_PEAAREA;
        alarmStatInfo.jsonStr = "pid";
        tsubtypemap[INT_STAT_PID] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_PD;
        alarmStatInfo.jsonStr = "pd_vd";
        tsubtypemap[INT_STAT_PD] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_MULTITYPE;
        alarmStatInfo.jsonStr = "multitype";
        tsubtypemap[INT_STAT_MULTITYPE] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_FD;
        alarmStatInfo.jsonStr = "fd";
        tsubtypemap[INT_STAT_FD] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_CC;
        alarmStatInfo.jsonStr = "cc";
        tsubtypemap[INT_STAT_CC] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_FD_ATRRIBUTE;
        alarmStatInfo.jsonStr = "ad";
        tsubtypemap[INT_STAT_AD] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_CD;
        alarmStatInfo.jsonStr = "cd";
        tsubtypemap[INT_STAT_CD] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_QD;
        alarmStatInfo.jsonStr = "qd";
        tsubtypemap[INT_STAT_QD] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_LPD;
        alarmStatInfo.jsonStr = "lpd";
        tsubtypemap[INT_STAT_LPD] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_RSD;
        alarmStatInfo.jsonStr = "rsd";
        tsubtypemap[INT_STAT_RSD] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_FIREDETECTION;
        alarmStatInfo.jsonStr = "fireDetect";
        tsubtypemap[INT_STAT_FIREDETECTION] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_MEASURE;
        alarmStatInfo.jsonStr = "measure";
        tsubtypemap[INT_STAT_MEASURE] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_INTRUSION;
        alarmStatInfo.jsonStr = "intrusion";
        tsubtypemap[INT_STAT_INTRUSION] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_REGIONENTRANCE;
        alarmStatInfo.jsonStr = "region_entrance";
        tsubtypemap[INT_STAT_REGIONENTRANCE] = alarmStatInfo;

        alarmStatInfo.alarmType = ALARM_REGIONEXITING;
        alarmStatInfo.jsonStr = "region_exiting";
        tsubtypemap[INT_STAT_REGIONEXITING] = alarmStatInfo;
    }

    /**
     * @brief	GetAlarmTimeStr
 
 
 
     * @description
 
     */
    std::string GetAlarmTimeStr(const std::string sTimeFormat, ALARM_INFO_S &stAlarmInfo)
    {
        char s8Time[64]{};

        if (sTimeFormat == "%02d/%02d/%04d %02d:%02d:%02d")
        {
            rs_sprintf_s(s8Time, sizeof(s8Time), sTimeFormat.c_str(),
                         stAlarmInfo.AlarmTime.month, stAlarmInfo.AlarmTime.day, stAlarmInfo.AlarmTime.year,
                         stAlarmInfo.AlarmTime.hour, stAlarmInfo.AlarmTime.minute, stAlarmInfo.AlarmTime.second);
        }
        else if (sTimeFormat == "%04d-%02d-%02dT%02d:%02d:%02dZ%s")
        {
            std::string sTimeZone;

            switch (stAlarmInfo.AlarmTimeZone)
            {
            case GMT_N_12_00:
                sTimeZone = "-12:00";
                break;
            case GMT_N_11_00:
                sTimeZone = "-11:00";
                break;
            case GMT_N_10_00:
                sTimeZone = "-10:00";
                break;
            case GMT_N_9_00:
                sTimeZone = "-09:00";
                break;
            case GMT_N_8_00:
                sTimeZone = "-08:00";
                break;
            case GMT_N_7_00:
                sTimeZone = "-07:00";
                break;
            case GMT_N_6_00:
                sTimeZone = "-06:00";
                break;
            case GMT_N_5_00:
                sTimeZone = "-05:00";
                break;
            case GMT_N_4_30:
                sTimeZone = "-04:30";
                break;
            case GMT_N_4_00:
                sTimeZone = "-04:00";
                break;
            case GMT_N_3_30:
                sTimeZone = "-03:30";
                break;
            case GMT_N_3_00:
                sTimeZone = "-03:00";
                break;
            case GMT_N_2_00:
                sTimeZone = "-02:00";
                break;
            case GMT_N_1_00:
                sTimeZone = "-01:00";
                break;
            case GMT:
                sTimeZone = "+00:00";
                break;
            case GMT_P_1_00:
                sTimeZone = "+01:00";
                break;
            case GMT_P_2_00:
                sTimeZone = "+02:00";
                break;
            case GMT_P_3_00:
                sTimeZone = "+03:00";
                break;
            case GMT_P_3_30:
                sTimeZone = "+03:30";
                break;
            case GMT_P_4_00:
                sTimeZone = "+04:00";
                break;
            case GMT_P_4_30:
                sTimeZone = "+04:30";
                break;
            case GMT_P_5_00:
                sTimeZone = "+05:00";
                break;
            case GMT_P_5_30:
                sTimeZone = "+05:30";
                break;
            case GMT_P_5_45:
                sTimeZone = "+05:45";
                break;
            case GMT_P_6_00:
                sTimeZone = "+06:00";
                break;
            case GMT_P_6_30:
                sTimeZone = "+06:30";
                break;
            case GMT_P_7_00:
                sTimeZone = "+07:00";
                break;
            case GMT_P_8_00:
                sTimeZone = "+08:00";
                break;
            case GMT_P_9_00:
                sTimeZone = "+09:00";
                break;
            case GMT_P_9_30:
                sTimeZone = "+09:30";
                break;
            case GMT_P_10_00:
                sTimeZone = "+10:00";
                break;
            case GMT_P_11_00:
                sTimeZone = "+11:00";
                break;
            case GMT_P_12_00:
                sTimeZone = "+12:00";
                break;
            case GMT_P_13_00:
                sTimeZone = "+13:00";
                break;
            default:
            {
                sTimeZone = "+00:00";
            }
            break;
            }

            DateTime_t stAlarmTime{};
            rs_memcpy_s(&stAlarmTime, sizeof(stAlarmTime), &(stAlarmInfo.AlarmTime), sizeof(stAlarmInfo.AlarmTime));
            stAlarmTime.year -= 2000;
            unsigned long long u64DataTime = DateTimeToU64(stAlarmTime);
            u64DataTime -= ((unsigned long long)TimeZoneOffsetSec[stAlarmInfo.AlarmTimeZone] * 1000000);
            U64ToDateTime(u64DataTime, &stAlarmTime);

            rs_sprintf_s(s8Time, sizeof(s8Time), sTimeFormat.c_str(),
                         stAlarmTime.year + 2000, stAlarmTime.month, stAlarmTime.day,
                         stAlarmTime.hour, stAlarmTime.minute, stAlarmTime.second,
                         sTimeZone.c_str());
        }

        return s8Time;
    }

    void eventchkpublic(AutoReply &rep, const std::string &sid, ALARM_INFO_S &AlarmInfo, int &type, hl::json::Value &arrAlarmList, int SnapId = 0, bool SnapFlag = false)
    {
        MainThread *pMainThread = MainThread::Instance();

        ApiObjectNode ndAlarmObj("");

        ApiArrayNode ndNotifyApi("notify_api", 0, 10);
        ApiFixedNode<string, 10> ndNotifyItem("");

        ApiFixedNode<string, 1> ndHeatAlarm("heat_alarm", list_of("heat_alarm"), false, 0);
        ApiRangeNode<string> ndTime("time", 0, 36); // MM/DD/YYYY hh:mm:ss

        // system alarm
        ApiArrayNode ndSystemAlarm("system_alarm", 0, MAX_ALARMLIST_COUNT);
        ApiRangeNode<string> ndDeviceName("device_name", 0, 36);
        ApiObjectNode ndHdd("hdd");
        ApiFixedNode<string, 2> ndHddType("hdd_alarm_type", list_of("Error")("Ok"), false, 0);
        ApiFixedNode<string, 7> ndHddInfo("hdd_alarm_info", list_of("")("Full")("Bad")("Unformat")("Readonly")("Warning")("NoDisk"),
                                          list_of(PHSF_OK)(PHSF_FULL)(PHSF_BAD)(PHSF_UNFORMAT)(PHSF_RDONLY)(PHSF_WARNING)(PHSF_NoDisk)); 
        // channel alarm
        ApiArrayNode ndChannelAlarm("channel_alarm", 0, MAX_ALARMLIST_COUNT);
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        ApiNode<bool> ndMotionAlarm("motion_alarm");
        ApiNode<bool> ndVideolossAlarm("videoloss");

        ApiObjectNode ndRecordFlag("record_flag"); 
        ApiObjectNode ndCameraConnectStatus("camera_connect_status");
        ApiFixedNode<string, 5> ndConnectStatus("connect_status", list_of("NotConfigured")("Online")("Offline")("Sleep")("Privacy_Mode"), list_of(0)(1)(2)(3)(4));
        ApiNode<bool> ndIOAlarm("io_alarm");
        ApiObjectNode ndIntAlarm("int_alarm");
        ApiArrayNode ndIntAlarmEX("int_alarm_ex", 0, 5);
        ApiObjectNode ndIntAlarmEXItem("");
        ApiNode<bool> ndPirAlarm("pir_alarm");
        ApiObjectNode ndMotionSmartAlarm("motion_smart_alarm");
        ApiRangeNode<string> ndMdTime("MDtime", 0, 36);
        ApiArrayNode ndMdState("MDState", 0, 18);
        ApiRangeNode<string> ndMDAlarmItem("", 0, 50);

        ApiObjectNode ndFloodLightAudioAlarm("Floodlight_AudioAlarm");
        ApiNode<bool> ndLightEnable("floodlight_switch");
        ApiRangeNode<int> ndLightMode("floodlight_mode", 0, 1);
        ApiRangeNode<int> ndLightValue("floodlight_value", 1, 100);
        ApiRangeNode<int> ndLightValueRange("floodlight_value_range", 1, 100);
        ApiRangeNode<int> ndStrobeFrequency("floodlight_strobe_frequency", 0, 2);

        ApiNode<bool> ndSirenAlarmEnable("audioAlarm_switch");
        ApiRangeNode<string> ndSirenAlarmType("audioAlarm_trigger", 0, 36);
        ApiRangeNode<int> ndSirenValue("audioAlarm_value", 1, 10);
        ApiRangeNode<int> ndSirenValueRange("audioAlarm_value_range", 1, 10);

        ApiNode<bool> ndEnforcerLightSwitch("redBlueLight_switch");

        ApiNode<bool> ndMainSound("Mainstream");
        ApiNode<bool> ndSubSound("Substream");
        ApiNode<bool> ndMobSound("Mobilestream");
        ApiObjectNode ndsoundDisable("live_sound_disable");

        ApiRangeNode<int> ndtakeSnap("take_alarm_snap", 0, 1000); 

        // report alarm
        ApiArrayNode ndReportAlarm("report_alarm", 0, MAX_ALARMLIST_COUNT);
        ApiObjectNode ndMotionReport("motion_report");
        ApiFixedNode<string, 1> ndAlarmType("alarm_type", list_of("smd"), false, 0);
        ApiNode<bool> ndAlarmState("alarm_state");

		ApiArrayNode ndCombinedAlarm("combination_alarm", 0, MAX_COMBINEDALARM_NUM);
		ApiRangeNode<string> ndCombinedNameRange("combination_alarm_name", 1, 64);
		ApiNode<bool> ndCombinedAlarmState("alarm_val");

		//preview control btn
		ApiObjectNode ndPreviewControlBtn("preview_control_btn");
		ApiNode<bool> ndPrivacyProtection("privacy_protection");
		ApiNode<bool> ndPreviewPermission("preview_permission");
		
        ApiRangeNode<string> ndChannelName("channel_name", 0, 31);

        ApiRangeNode<int> ndReboottime("countdown_time", 0, 200);
        ApiRangeNode<string> ndRebootreason("reason", 0, 31);

        std::shared_ptr<AlarmRecList> spReclist;
        if (!newEventManage::instance().GetRecList(sid, spReclist))
        {
            CDEBUG(DBG_COLOR_RED, "GetRecList falid");
            return rep.SetRespond(0, "GetRecList info failure!", "server_error");
        }

        string Transfer;
        int nValue = 0;
        bool prewHddStateOK = false;
        static bool bFirstGetAlarmInfo = false; 
        vector<PrewHddStateFlag> all_hddinfo(MAX_REC_HDD_NUM, PHSF_NoDisk);
        if (ApiSessionManage::instanc()->GetHddFmtStatus() != 1) 
        {
            all_hddinfo = getPreviewHddState();
        }
        if (all_hddinfo.end() != find(all_hddinfo.begin(), all_hddinfo.end(), PHSF_OK))
        {
            prewHddStateOK = true;
        }

        hl::json::Value obj(hl::json::kObjectType);
        hl::json::Value arrSysAlarm(hl::json::kArrayType);
        hl::json::Value arrChnAlarm(hl::json::kArrayType);
        hl::json::Value arrReportAlarm(hl::json::kArrayType);
        int countSysAlarm = 0, countChnAlarm = 0, countReportAlarm = 0;

        string fmtTime;
        if (rep.isSubscribe()) 
        {
            fmtTime = "%04d-%02d-%02dT%02d:%02d:%02dZ%s";
        }
        else 
        {
            fmtTime = "%02d/%02d/%04d %02d:%02d:%02d";
        }

        string Time = GetAlarmTimeStr(fmtTime, AlarmInfo);
        rep.AddMember(ndTime, Time, &obj);

        if (type == DEVPARAM_CHANGE || type == HDDSTATUS_ALARM_E || type == DEVSTATUS_REPORT_E ||
            type == ADMINUSER_INFO_CHANGE_E || type == COMBINED_ALARM_E || type ==CLOUD_CONNET_STATE || type == SIGN_INFO_ALARM_E)
        {
            hl::json::Value objSysAlarm(hl::json::kObjectType);
            if (type == DEVPARAM_CHANGE)
            {
                std::map<std::string, std::vector<std::string>>::iterator iter;
                iter = ApiSessionManage::instanc()->m_NotifyApi.find(sid);
                if (iter != ApiSessionManage::instanc()->m_NotifyApi.end())
                {
                    int apiNum = 0;
                    std::vector<std::string> vdNotifyApi = iter->second;
                    std::vector<std::string>::iterator it;
                    for (it = vdNotifyApi.begin(); it != vdNotifyApi.end(); it++)
                    {
                        ndNotifyItem.AddValue(*it, apiNum);
                        apiNum++;
                    }

                    hl::json::Value arrApi(hl::json::kArrayType);
                    for (int i = 0; i < apiNum; i++)
                    {
                        rep.AddMember(ndNotifyItem, i, &arrApi);
                    }
                    rep.AddMember(ndNotifyApi, arrApi);
                }
            }
            else if (type == HDDSTATUS_ALARM_E)
            {
                hl::json::Value objHdd(hl::json::kObjectType);
                const IpcSysJsonPara::KeyParam_t *pkeyParam = NULL;
                GetStructPtrM(pkeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
                if (NULL != pkeyParam)
                {
                    Transfer = pkeyParam->DeviceName;
                    rep.AddMember(ndDeviceName, Transfer, &objSysAlarm);
                }
                if (prewHddStateOK)
                {
                    rep.AddMember(ndHddType, 1, &objHdd);
                    rep.AddMember(ndHddInfo, PHSF_OK, &objHdd);
                    rep.AddMember(ndHdd, objHdd, &objSysAlarm);
                }
                else
                {
                    for (auto it = all_hddinfo.begin(); it != all_hddinfo.end(); ++it)
                    {
                        hl::json::Value objHdd(hl::json::kObjectType);
                        rep.AddMember(ndHddType, 0, &objHdd);
                        rep.AddMember(ndHddInfo, *it, &objHdd);
                        rep.AddMember(ndHdd, objHdd, &objSysAlarm);
                    }
                }
            }
            else if (type == DEVSTATUS_REPORT_E)
            {
                unsigned int ttimeout = 60;
                pMainThread->GetRebootTimeout((int)AlarmInfo.RebootResCode, ttimeout);
                return rep.SetRespond4Event(0, "", "device_reboot", 400, ttimeout); 
            }
            else if (type == SIGN_INFO_ALARM_E)
            {
                CDEBUG(DBG_COLOR_RED, "check upgrade sign info error\n");
                unsigned int ttimeout = 60;
                pMainThread->GetRebootTimeout((int)AlarmInfo.RebootResCode, ttimeout);
                string Transfer = "sign_info_error";
                rep.AddMember(ndRebootreason, Transfer, &objSysAlarm);
                rep.AddMember(ndReboottime, ttimeout, &objSysAlarm);
                rep.AddMember(ndAlarmObj, objSysAlarm, &arrAlarmList);
                
                return rep.SetRespond(0, "", "device_reboot_withReason", 400); 
            }
            else if (type == ADMINUSER_INFO_CHANGE_E)
            {
                if (rep.GetUserId() == AlarmInfo.GeneralAlarm.UserInfoChangeId)
                {
                    return rep.SetRespond(0, "admin user info changed", "user_expired", 400);
                }
            }
			else if(type == COMBINED_ALARM_E)
			{
				const IpcSysJsonPara::CombinationAlarm_Param_t *pstCombinationAlarmParam = NULL;
				GetStructPtrM(pstCombinationAlarmParam, IpcSysJsonPara::CombinationAlarm_Param_t, IpcSysJsonPara::TYPE_ALARM_COMBINED);
				if((rep.isEventPush() && pstCombinationAlarmParam[AlarmInfo.CombinedAlarm.groupid].EventPushSwitch) || !rep.isEventPush())
				{
					hl::json::Value combinedAlarmArry(hl::json::kArrayType);
					hl::json::Value combinedAlarmObj(hl::json::kObjectType);
					string combined_name = AlarmInfo.CombinedAlarm.customizedAlarmName;
					rep.AddMember(ndCombinedNameRange, combined_name, &combinedAlarmObj);
					rep.AddMember(ndCombinedAlarmState, AlarmInfo.CombinedAlarm.s32Status, &combinedAlarmObj);
					rep.AddMember(ndAlarmObj, combinedAlarmObj, &combinedAlarmArry);
					rep.AddMember(ndCombinedAlarm, combinedAlarmArry, &objSysAlarm);
				}
			}
		#ifdef _SUPPORT_RS_CLOUD_
            else if(type == CLOUD_CONNET_STATE && ProductCategoryManage::Instance()->IsSupportCloud()) 
            {
                ApiRangeNode<string> ndCloudId("cloud_id", 1, 32);
                ApiFixedNode<string, 3> ndCloudState("cloud_state", list_of("connecting")("online")("disconnected"),false,0);
                ApiNode<bool> ndCloudIsBound("cloud_is_bound");
                ReadOnlyparam_t stReadOnlyparam;
                if (pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam) == RS_TRUE)
                {
                    hl::json::Value CloudAlarmObj(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = stReadOnlyparam.CloudId;
                    rep.AddMember(ndCloudId, Transfer,&objSysAlarm);

                    unsigned int u32CodeLifespan = 0;
                    int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
                    if (s32CodeStatus == RsCloud::DynamicQRCode_S::Bound_E)
                    {
                        rep.AddMember(ndCloudIsBound, true,&objSysAlarm);
                    }
                    else
                    {
                        rep.AddMember(ndCloudIsBound, false,&objSysAlarm);
                    }

                    int state = RsCloud::Instance()->GetConnectState();
                    rep.AddMember(ndCloudState, state,&objSysAlarm);

                }
            }
		#endif
            hl::json::Value tmparrSysAlarm(hl::json::kArrayType);
            rep.AddMember(ndAlarmObj, objSysAlarm, &tmparrSysAlarm);
            arrSysAlarm = tmparrSysAlarm;
            countSysAlarm = arrSysAlarm.Size();
            if (countSysAlarm > 0)
            {
                rep.AddMember(ndSystemAlarm, ndAlarmObj, arrSysAlarm, &obj);
            }
        }

        if (type == REPORT_HDD_STATUS)
        {
            if (0 == AlarmInfo.HddStatusAlarm.HddStatus)
                rep.ReportMsg("Block user operations", "disk_changed", "cancel");
            else if (1 == AlarmInfo.HddStatusAlarm.HddStatus)
                rep.ReportMsg("Block user operations", "disk_changed", "offline");
            else if (2 == AlarmInfo.HddStatusAlarm.HddStatus)
                rep.ReportMsg("Block user operations", "disk_changed", "changed");
        }
        else
        {
            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                if (RECORDSTATUS_ALARM_E == type)
                {
                    if (!CHK_BIT_UNINT(&AlarmInfo.RecordStatusAlarm.ChannelNum, s32Chn))
                    {
                        continue;
                    }

                    hl::json::Value objChannel(hl::json::kObjectType);
                    hl::json::Value objRecordFg(hl::json::kObjectType);

                    RecordFlag_E eRecFG = NONE_RECORD_FG_E;
                    bool bEndType = false;
                    int s32RecordStatus = AlarmInfo.RecordStatusAlarm.RecordStatus;
                    rep.AddMember(ndChannel, s32Chn, &objChannel);

                    switch (AlarmInfo.RecordStatusAlarm.RecordAlarmType)
                    {
                    case RECORDSTATUSTYPE_NORMAL:
                        eRecFG = PLAN_NORMAL_RECORD_FG_E;
                        bEndType = s32RecordStatus ? false : true; 
                        break;
                    case RECORDSTATUSTYPE_MOTION:
                        eRecFG = MOTION_RECORD_FG_E;
                        break;
                    case RECORDSTATUSTYPE_MOTION_END:
                        eRecFG = MOTION_RECORD_FG_E;
                        bEndType = true;
                        break;
                    case RECORDSTATUSTYPE_PIR:
                        eRecFG = MOTION_PIR_RECORD_FG_E;
                        break;
                    case RECORDSTATUSTYPE_PIR_END:
                        eRecFG = MOTION_PIR_RECORD_FG_E;
                        bEndType = true;
                        break;
                    case RECORDSTATUSTYPE_IO:
                        eRecFG = IO_RECORD_FG_E;
                        break;
                    case RECORDSTATUSTYPE_IO_END:
                        eRecFG = IO_RECORD_FG_E;
                        bEndType = true;
                        break;
                    case RECORDSTATUSTYPE_SOUND:
                    case RECORDSTATUSTYPE_SMART:
                        eRecFG = INT_RECORD_FG_E;
                        break;
                    case RECORDSTATUSTYPE_SOUND_END:
                    case RECORDSTATUSTYPE_SMART_END:
                        eRecFG = INT_RECORD_FG_E;
                        bEndType = true;
                        break;
                    default:
                        break;
                    }

                    UpdateRecFgList(*(spReclist.get()), s32Chn, eRecFG, s32RecordStatus, bEndType);
                    UpRecordFg(*(spReclist.get()), s32Chn, rep, objRecordFg);
                    rep.AddMember(ndRecordFlag, objRecordFg, &objChannel);
                    rep.AddMember(ndAlarmObj, objChannel, &arrChnAlarm);
                }
                else if (HDDSTATUS_ALARM_E == type)
                {
                    if (AlarmInfo.HddStatusAlarm.HddStatus != HDDS_OK)
                    {
                        bool bNeedPush = true;
                        for (auto it = spReclist->begin(); it != spReclist->end(); it++)
                        {
                            if (((*it).recordFg == HARD_DOSK_RECORD_FG_E) && ((*it).channel == s32Chn))
                            {
                                bNeedPush = false;
                                break;
                            }
                        }

                        if (bNeedPush)
                        {
                            AlarmUpRecordInfo stAlarmUpRecordInfo;
                            stAlarmUpRecordInfo.recordFg = HARD_DOSK_RECORD_FG_E;
                            stAlarmUpRecordInfo.isRecord = RS_FALSE;
                            stAlarmUpRecordInfo.channel = s32Chn;
                            spReclist->push_back(stAlarmUpRecordInfo);
                        }
                    }
                    else if (AlarmInfo.HddStatusAlarm.HddStatus == HDDS_OK)
                    {
                        for (auto it = spReclist->begin(); it != spReclist->end(); it++)
                        {
                            if (((*it).recordFg == HARD_DOSK_RECORD_FG_E) && ((*it).channel == s32Chn))
                            {
                                spReclist->erase(it);
                                break;
                            }
                        }
                    }

                    hl::json::Value objChannel(hl::json::kObjectType);
                    hl::json::Value objRecordFg(hl::json::kObjectType);

                    UpRecordFg(*(spReclist.get()), s32Chn, rep, objRecordFg);
                    rep.AddMember(ndChannel, s32Chn, &objChannel);
                    rep.AddMember(ndRecordFlag, objRecordFg, &objChannel);
                    rep.AddMember(ndAlarmObj, objChannel, &arrChnAlarm);
                }
                else if (PREVIEW_CONFIG_E == type)
                {
                    if (AlarmInfo.PreviewAlarm.chn != s32Chn)
                    {
                        continue;
                    }

                    hl::json::Value objChannel(hl::json::kObjectType);
                    hl::json::Value objLightAudiofg(hl::json::kObjectType);
                    rep.AddMember(ndChannel, s32Chn, &objChannel);
                    rep.AddMember(ndSirenAlarmEnable, AlarmInfo.PreviewAlarm.AudioAlarmSwitch, &objLightAudiofg);
                    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
                    {
                        static std::map<int, std::string> mapAudioAlarmName;
                        if(mapAudioAlarmName.empty()) {
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_MOTION_E, "Motion"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_IO_E, "IO"));              
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_LCD_E, "LineCrossing"));                
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_SOD_E, "ObjectDetection"));          
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_PD_E, "PedestrianVehicle"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_FD_E, "FaceDetection"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_CC_E, "CrossCounting"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_CD_E, "CrowdDensity"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_QD_E, "QueueLength"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_LPD_E, "LicensePlate"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_RSD_E, "RareSound"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_VT_E, "VideoTampering"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_INTRUSION_E, "Intrusion"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_REGIONENTRANCE_E, "RegionEntrance"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_REGIONEXITING_E, "RegionExiting"));
                            #ifdef _SUPPORT_THERMAL_
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_FIRE_E, "FireDetection"));
                            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_MEASURE_E, "TempMeas"));
                            #endif
                        }
                        
                        RS_S32 s32SirenStatus = LightSiren_Manager::Instance()->remote_check_siren_status();
                        hl::json::Value AlarmTypeArr(hl::json::kArrayType);
                        //DEBUG("s32SirenStatus =%d check =%d", s32SirenStatus, (!(CHK_BIT_UNINT(&s32SirenStatus, LightSiren_Manager::LSM_MAX))));
                        if(!(CHK_BIT_UNINT(&s32SirenStatus, LightSiren_Manager::LSM_MAX)))
                        {
                            if (s32SirenStatus == 0)
                            { 
                                AlarmTypeArr.PushBack("Manual", rep.GetDoc().GetAllocator());
                            }
                            else
                            {
                                
                                for (int i = (int)LightSiren_Manager::LSM_MOTION_E; i < (int)LightSiren_Manager::LSM_MAX; i++)
                                {
                                    if (CHK_BIT_UNINT(&s32SirenStatus, i) && (mapAudioAlarmName.end() != mapAudioAlarmName.find(i)))
                                    {
                                        rapidjson::Value vData(rapidjson::kStringType);
                                        vData.SetString(mapAudioAlarmName[i].c_str(), mapAudioAlarmName[i].length(), rep.GetDoc().GetAllocator());
                                        AlarmTypeArr.PushBack(vData, rep.GetDoc().GetAllocator());
                                    }
                                }
                            }
                        }
                        else
                        {
                            AlarmTypeArr.PushBack("", rep.GetDoc().GetAllocator());
                        }
                        rep.AddMember(ndSirenAlarmType, AlarmTypeArr, &objLightAudiofg);
                    }

                    rep.AddMember(ndLightEnable, AlarmInfo.PreviewAlarm.FloodLightMode, &objLightAudiofg);

                    if (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode == RS_FALSE)
                    {
                        rep.AddMember(ndLightValue, AlarmInfo.PreviewAlarm.FloodLightValue, &objLightAudiofg);
                    }

                    rep.AddMember(ndSirenValue, AlarmInfo.PreviewAlarm.LineOutVolume, &objLightAudiofg);
                    rep.AddMember(ndEnforcerLightSwitch, AlarmInfo.PreviewAlarm.EnforcerLightSwitch, &objLightAudiofg);
                    rep.AddMember(ndFloodLightAudioAlarm, objLightAudiofg, &objChannel);
                    rep.AddMember(ndAlarmObj, objChannel, &arrChnAlarm);
                }
                else if ((MOTION_ALARM_E == type) || (IO_ALARM_E == type) || (MOTION_PIR_ALARM_E == type) ||
                         (VIDEO_HIDE_ALARM_E == type) || (SOUND_DETECTION_E == type) ||
                         (INT_MANAGE_ALARM_E == type))
                {
                    if (!CHK_BIT_UNINT(&AlarmInfo.GeneralAlarm.u32ChannelBit, s32Chn))
                    {
                        continue;
                    }

                    RS_U32 SmartType = AlarmInfo.GeneralAlarm.u32SmartType;
                    nValue = AlarmInfo.GeneralAlarm.s32Status == ALARM_STOP ? 0 : 1;
                    RecordFlag_E eRecFG = NONE_RECORD_FG_E;

                    hl::json::Value objChannel(hl::json::kObjectType);
                    hl::json::Value objRecordFg(hl::json::kObjectType);

                    switch (type)
                    {
                    case MOTION_ALARM_E:
                    {
                    	hl::json::Value objectArray(hl::json::kArrayType);
						std::string temp_str="motion";
						ApiNode<bool> valNode("alarm_val");
                        ApiRangeNode<string> subtypeNode("int_subtype", 0, 64);
						ApiArrayNode ndNewDetectionType("int_objtype", 0, 3);
						ApiFixedNode<string, 2> ndDetectionTypeItem("", list_of("Pedestrian")("Motor Vehicle"), list_of(0)(1));

						rep.AddMember(ndChannel, s32Chn, &objChannel);
                        rep.AddMember(ndMotionAlarm, nValue, &objChannel);
                        eRecFG = MOTION_RECORD_FG_E;
                        if (SnapFlag)
                        {
                            rep.AddMember(ndtakeSnap, SnapId, &objChannel);
                        }

						unsigned int u32IntObjType = AlarmManage::Instance()->GetCurAlarmSubType(ALARM_MOTION, s32Chn);
						if(u32IntObjType > 0)
						{
						   hl::json::Value objIntAlarmEx(hl::json::kObjectType);
						   rep.AddMember(valNode, 1, &objIntAlarmEx);
						  
						   hl::json::Value arrType(hl::json::kArrayType);
						   for(int s32SubType = SUB_ALARM_PERSON; s32SubType < SUB_ALARM_MAX; s32SubType++)
						   {
							   if(CHK_BIT(&u32IntObjType, s32SubType))
							   {
								   rep.AddMember(ndDetectionTypeItem, s32SubType, &arrType);
							   }
						   }
						   rep.AddMember(ndNewDetectionType, arrType, &objIntAlarmEx);
						   rep.AddMember(subtypeNode, temp_str, &objIntAlarmEx);
						   if(SnapFlag)
						   {  
							   rep.AddMember(ndtakeSnap, SnapId, &objIntAlarmEx);
						   }
						   rep.AddMember(ndIntAlarmEXItem, objIntAlarmEx, &objectArray);
						   rep.AddMember(ndIntAlarmEX, objectArray, &objChannel);
						}
                        break;
                    }
                    case IO_ALARM_E:
                    {
                        rep.AddMember(ndChannel, s32Chn, &objChannel);
                        rep.AddMember(ndIOAlarm, nValue, &objChannel);
                        eRecFG = IO_RECORD_FG_E;
                        if (SnapFlag)
                        {
                            rep.AddMember(ndtakeSnap, SnapId, &objChannel);
                        }
                        break;
                    }
                    case MOTION_PIR_ALARM_E:
                    {
                        rep.AddMember(ndChannel, s32Chn, &objChannel);
                        rep.AddMember(ndPirAlarm, nValue, &objChannel);
                        eRecFG = MOTION_PIR_RECORD_FG_E;
                        if (SnapFlag)
                        {
                            rep.AddMember(ndtakeSnap, SnapId, &objChannel);
                        }
                        break;
                    }
                    case VIDEO_HIDE_ALARM_E:
                    case INT_MANAGE_ALARM_E:
                    case SOUND_DETECTION_E:
                    {
                        std::map<int, INT_ALARM_STAT_INFO_t> tsubtypemap;
                        std::map<int, INT_ALARM_STAT_INFO_t>::iterator it;
                        std::string temp_str = "unknow";
                        int IntAlarmFlag = 0;

                         
                        getIntAlarmSubTypeInfoMap(tsubtypemap);

                        hl::json::Value objIntAlarm(hl::json::kObjectType);
                        hl::json::Value objectArray(hl::json::kArrayType);
                        ApiNode<bool> valNode("alarm_val");
                        ApiRangeNode<string> subtypeNode("int_subtype", 0, 64);
						ApiArrayNode ndNewDetectionType("int_objtype", 0, 3);
						ApiFixedNode<string, 3> ndDetectionTypeItem("", list_of("Pedestrian")("Motor Vehicle")("Non-motorized Vehicle"), list_of(0)(1)(2));
                        if (SmartType != 0)
                        {
                            if (CHK_BIT_UNINT(&SmartType, INT_STAT_AD) && CHK_BIT_UNINT(&SmartType, INT_STAT_FD)) 
                            {
                                 
                                if (nValue != 0)
                                {
                                    it = tsubtypemap.find(INT_STAT_AD);

                                    if (it != tsubtypemap.end())
                                    {
                                        
                                        
                                        if (false == AlarmManage::Instance()->CheckInAlarm(it->second.alarmType, s32Chn))
                                        {
                                            continue;
                                        }

                                        temp_str = it->second.jsonStr;
                                    }

                                    if (IntAlarmFlag == 0)
                                    {
                                        rep.AddMember(valNode, nValue, &objIntAlarm);
                                        rep.AddMember(subtypeNode, temp_str, &objIntAlarm);
                                        IntAlarmFlag++;
                                    }

                                    hl::json::Value objIntAlarmEx(hl::json::kObjectType);
                                    rep.AddMember(valNode, nValue, &objIntAlarmEx);
                                    rep.AddMember(subtypeNode, temp_str, &objIntAlarmEx);
                                    if (SnapFlag)
                                    {
                                        rep.AddMember(ndtakeSnap, SnapId, &objIntAlarmEx);
                                    }
                                    rep.AddMember(ndIntAlarmEXItem, objIntAlarmEx, &objectArray);
                                }
                            }
                            else
                            {
                                for (unsigned int j = 0; j < 32; ++j)
                                {
                                    if (CHK_BIT_UNINT(&SmartType, j))
                                    {
                                         
                                        if (nValue != 0)
                                        {
                                            it = tsubtypemap.find(j);

                                            if (it != tsubtypemap.end())
                                            {
                                                
                                                
                                                if (false == AlarmManage::Instance()->CheckInAlarm(it->second.alarmType, s32Chn))
                                                {
                                                    continue;
                                                }

                                                temp_str = it->second.jsonStr;
                                            }

                                            if (IntAlarmFlag == 0)
                                            {
                                                rep.AddMember(valNode, nValue, &objIntAlarm);
                                                rep.AddMember(subtypeNode, temp_str, &objIntAlarm);
                                                IntAlarmFlag++;
                                            }

                                            hl::json::Value objIntAlarmEx(hl::json::kObjectType);
                                            rep.AddMember(valNode, nValue, &objIntAlarmEx);

											if (it != tsubtypemap.end())
											{
												unsigned int u32IntObjType = AlarmManage::Instance()->GetCurAlarmSubType(it->second.alarmType, s32Chn);
												if(u32IntObjType > 0)
												{
													hl::json::Value arrType(hl::json::kArrayType);
													for(int s32SubType = SUB_ALARM_PERSON; s32SubType < SUB_ALARM_MAX; s32SubType++)
													{
														if(CHK_BIT(&u32IntObjType, s32SubType))
														{
															rep.AddMember(ndDetectionTypeItem, s32SubType, &arrType);
														}
													}

													rep.AddMember(ndNewDetectionType, arrType, &objIntAlarmEx);
												}
											}
											rep.AddMember(subtypeNode, temp_str, &objIntAlarmEx);
                                            if (SnapFlag)
                                            {
                                                rep.AddMember(ndtakeSnap, SnapId, &objIntAlarmEx);
                                            }
                                            rep.AddMember(ndIntAlarmEXItem, objIntAlarmEx, &objectArray);
                                        }
                                        else{
                                            it = tsubtypemap.find(j);

                                            if (it != tsubtypemap.end())
                                            {
                                                temp_str = it->second.jsonStr;
                                            }

                                            if (IntAlarmFlag == 0)
                                            {
                                                rep.AddMember(valNode, nValue, &objIntAlarm);
                                                rep.AddMember(subtypeNode, temp_str, &objIntAlarm);
                                                IntAlarmFlag++;
                                            }

                                            hl::json::Value objIntAlarmEx(hl::json::kObjectType);
                                            rep.AddMember(valNode, nValue, &objIntAlarmEx);
											rep.AddMember(subtypeNode, temp_str, &objIntAlarmEx);
                                            rep.AddMember(ndIntAlarmEXItem, objIntAlarmEx, &objectArray);
                                        }
                                    }
                                }
                            }
                        }

                        
                        
                        if (true == AlarmManage::Instance()->CheckInAlarm(ALARM_OD, s32Chn))
                        {
                            if(nValue != 0)
                            {
                                temp_str = "video_tamper";
                                if (IntAlarmFlag == 0)
                                {
                                    rep.AddMember(valNode, nValue, &objIntAlarm);
                                    rep.AddMember(subtypeNode, temp_str, &objIntAlarm);
                                    IntAlarmFlag++;
                                }

                                hl::json::Value objIntAlarmEx(hl::json::kObjectType);
                                rep.AddMember(valNode, nValue, &objIntAlarmEx);
                                rep.AddMember(subtypeNode, temp_str, &objIntAlarmEx);
                                if (SnapFlag)
                                {
                                    rep.AddMember(ndtakeSnap, SnapId, &objIntAlarmEx);
                                }
                                rep.AddMember(ndIntAlarmEXItem, objIntAlarmEx, &objectArray);
                            }
                            else
                            {
                                temp_str = "video_tamper";
                                if (IntAlarmFlag == 0)
                                {
                                    rep.AddMember(valNode, nValue, &objIntAlarm);
                                    rep.AddMember(subtypeNode, temp_str, &objIntAlarm);
                                    IntAlarmFlag++;
                                }
                                hl::json::Value objIntAlarmEx(hl::json::kObjectType);
                                rep.AddMember(valNode, nValue, &objIntAlarmEx);
                                rep.AddMember(subtypeNode, temp_str, &objIntAlarmEx);
                                rep.AddMember(ndIntAlarmEXItem, objIntAlarmEx, &objectArray);
                            }
                        }

                        
                        
                        if (true == AlarmManage::Instance()->CheckInAlarm(ALARM_SOUND_DETECTION))
                        {
                            if(nValue != 0)
                            {
                                temp_str = "sound";
                                if (IntAlarmFlag == 0)
                                {
                                    rep.AddMember(valNode, nValue, &objIntAlarm);
                                    rep.AddMember(subtypeNode, temp_str, &objIntAlarm);
                                    IntAlarmFlag++;
                                }

                                hl::json::Value objIntAlarmEx(hl::json::kObjectType);
                                rep.AddMember(valNode, nValue, &objIntAlarmEx);
                                rep.AddMember(subtypeNode, temp_str, &objIntAlarmEx);
                                if (SnapFlag)
                                {
                                    rep.AddMember(ndtakeSnap, SnapId, &objIntAlarmEx);
                                }
                                rep.AddMember(ndIntAlarmEXItem, objIntAlarmEx, &objectArray);
                            }
                            else
                            {
                                temp_str = "sound";
                                if (IntAlarmFlag == 0)
                                {
                                    rep.AddMember(valNode, nValue, &objIntAlarm);
                                    rep.AddMember(subtypeNode, temp_str, &objIntAlarm);
                                    IntAlarmFlag++;
                                }   
                                hl::json::Value objIntAlarmEx(hl::json::kObjectType);
                                rep.AddMember(valNode, nValue, &objIntAlarmEx);
                                rep.AddMember(subtypeNode, temp_str, &objIntAlarmEx);
                                rep.AddMember(ndIntAlarmEXItem, objIntAlarmEx, &objectArray);
                            }
                        }

                        rep.AddMember(ndIntAlarm, objIntAlarm, &objChannel);
                        rep.AddMember(ndIntAlarmEX, objectArray, &objChannel);
                        rep.AddMember(ndChannel, s32Chn, &objChannel);
                        eRecFG = INT_RECORD_FG_E;
                        break;
                    }
                    default:
                        break;
                    }

                    RS_S32 s32RecordStatus = AlarmInfo.GeneralAlarm.s8RecState ? 1 : 0;
                    bool bEndType = AlarmInfo.GeneralAlarm.s32Status ? false : true;

                    UpdateRecFgList(*(spReclist.get()), s32Chn, eRecFG, s32RecordStatus, bEndType);
                    UpRecordFg(*(spReclist.get()), s32Chn, rep, objRecordFg);

                    rep.AddMember(ndRecordFlag, objRecordFg, &objChannel);
                    rep.AddMember(ndAlarmObj, objChannel, &arrChnAlarm);
                }
                else if (STREAM_STATUS_CHANGE == type || ALARM_AUDIO_PLAY_E == type)
                {
                	const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
       				GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
                    hl::json::Value objChannel(hl::json::kObjectType);
                    hl::json::Value objConnectState(hl::json::kObjectType);
#ifdef _SUPPORT_PIC_PRIVACY_
					if(pstOsdParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
					{
                        rep.AddMember(ndConnectStatus, 4, &objConnectState);
					}
					else
#endif
					{
                   		rep.AddMember(ndConnectStatus, 1, &objConnectState);
					}
                    GetChannelAbility(s32Chn, rep, objConnectState);
                    rep.AddMember(ndChannel, s32Chn, &objChannel);
                    rep.AddMember(ndCameraConnectStatus, objConnectState, &objChannel);
                    rep.AddMember(ndAlarmObj, objChannel, &arrChnAlarm);
                }
                else if (type == MOTION_SEARCH_ALARM_E)
                {
                    if (AlarmInfo.MotionSearchAlarm.s32Channel != s32Chn)
                    {
                        continue;
                    }

                    hl::json::Value objChannel(hl::json::kObjectType);
                    hl::json::Value objMotionSmartAlarm(hl::json::kObjectType);
                    hl::json::Value arrMdState(hl::json::kArrayType);
                    char Statebuf[50] = {0};
                    Time = GetAlarmTimeStr(fmtTime, AlarmInfo);
                    rep.AddMember(ndMdTime, Time, &objMotionSmartAlarm);
                    for (int i = 0; i < 18; i++)
                    {
                        rs_sprintf_s(Statebuf, sizeof(Statebuf), "%u", AlarmInfo.MotionSearchAlarm.MDState[i]);
                        Transfer = Statebuf;
                        rep.AddMember(ndMDAlarmItem, Transfer, &arrMdState);
                    }

                    rep.AddMember(ndMdState, arrMdState, &objMotionSmartAlarm);
                    rep.AddMember(ndChannel, s32Chn, &objChannel);
                    rep.AddMember(ndMotionSmartAlarm, objMotionSmartAlarm, &objChannel);
                    rep.AddMember(ndAlarmObj, objChannel, &arrChnAlarm);
                }
                else if (REPORT_MOTION == type)
                {
                    if (!CHK_BIT_UNINT(&AlarmInfo.GeneralAlarm.u32ChannelBit, s32Chn))
                    {
                        continue;
                    }

                    hl::json::Value objReport(hl::json::kObjectType);
                    nValue = AlarmInfo.GeneralAlarm.s32Status == ALARM_STOP ? 0 : 1;
                    rep.AddMember(ndChannel, s32Chn, &objReport);
                    rep.AddMember(ndMotionAlarm, nValue, &objReport);
                    if (SnapFlag)
                    {
                        rep.AddMember(ndtakeSnap, SnapId, &objReport);
                    }

                    rep.AddMember(ndAlarmObj, objReport, &arrReportAlarm);
                    countReportAlarm = arrReportAlarm.Size();
                    if (countReportAlarm > 0)
                    {
                        rep.AddMember(ndReportAlarm, ndAlarmObj, arrReportAlarm, &obj);
                        rep.AddMember(ndAlarmObj, obj, &arrAlarmList);
                    }
                }
				else if (PREVIEW_CONTROL_BTN_E == type || USER_INFO_CHANGE_E == type)
                {
                    if (AlarmInfo.PreviewAlarm.chn != s32Chn)
                    {
                        continue;
                    }

					const IpcSysJsonPara::UserParam_t *pUserParam = NULL;
		            GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);

                    hl::json::Value objChannel(hl::json::kObjectType);
                    hl::json::Value objPreviewControlBtn(hl::json::kObjectType);
                    rep.AddMember(ndChannel, s32Chn, &objChannel);
                    rep.AddMember(ndPrivacyProtection, AlarmInfo.PreviewAlarm.PrivacyProtectionSwitch, &objPreviewControlBtn);
					rep.AddMember(ndPreviewPermission, pUserParam[rep.GetUserId()].UserPreview, &objPreviewControlBtn);

                    rep.AddMember(ndPreviewControlBtn, objPreviewControlBtn, &objChannel);
                    rep.AddMember(ndAlarmObj, objChannel, &arrChnAlarm);
                }
                else if(CHNNAME_CHANGE_E == type)
                {
                    if (AlarmInfo.ChnNameChangeAlarm.chn != s32Chn)
                    {
                        continue;
                    }
                    
                    hl::json::Value objChannel(hl::json::kObjectType);
                    rep.AddMember(ndChannel, AlarmInfo.ChnNameChangeAlarm.chn, &objChannel);
                    string Transfer = AlarmInfo.ChnNameChangeAlarm.ChnName;
                    rep.AddMember(ndChannelName, Transfer, &objChannel);
                    rep.AddMember(ndAlarmObj, objChannel, &arrChnAlarm);  
                }
            }
        }

        countChnAlarm = arrChnAlarm.Size();

        if (countChnAlarm > 0)
        {
            rep.AddMember(ndChannelAlarm, ndAlarmObj, arrChnAlarm, &obj);
        }

        if ((countSysAlarm > 0) || (countChnAlarm > 0))
        {
            rep.AddMember(ndAlarmObj, obj, &arrAlarmList);
        }
    }

    void action_NewEventCheck(AutoReply &rep, const std::string &sid, std::vector<std::shared_ptr<newAlarmBase>> &eventV, bool isPushImg)
    {
        ApiArrayNode ndAlarmList("alarm_list", 0, MAX_ALARMLIST_COUNT);
        ApiArrayNode ndSnapData("alarm_snap_data", 0, MAX_ALARMLIST_COUNT);
        ApiObjectNode ndAlarmObj("");
        ApiArrayNode ndChannelAlarm("channel_alarm", 0, MAX_ALARMLIST_COUNT);

        ApiFixedNode<string, 1> ndHeatAlarm("heat_alarm", list_of("heat_alarm"), false, 0);

        
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        ApiRangeNode<int> ndImageTime("img_time", 0, 0x7fffffff);
        ApiRangeNode<string> ndImageEncode("img_encode", 0, 128);
        ApiRangeNode<string> ndImageFormat("img_format", 0, 128);
        ApiRangeNode<string> ndImageData("img_data");
        ApiNode<int> ndtakeSnap("take_alarm_snap");
        ApiRangeNode<int> ndImgId("img_id", 0, 1000);

        
        ApiArrayNode ndccCountList("ccCount", 0, MAX_ALARMLIST_COUNT);
        ApiRangeNode<string> ndCCData("cc_data");
        ApiRangeNode<int> ndCCtype("cc_type", 0, 128);
        ApiRangeNode<int> ndCCobjNum("cc_objNum", 0, 0x7fffffff);
        ApiRangeNode<int> ndCCversion("cc_version", 0, 128);
        ApiRangeNode<int> ndCCinNum("ccin_num", 0, 0x7fffffff);
        ApiRangeNode<int> ndCCoutNum("ccout_num", 0, 0x7fffffff);
        ApiRangeNode<int> ndCCinSumNum("cc_in_sum_num", 0, 0x7fffffff);
        ApiRangeNode<int> ndCCoutSumNum("cc_out_sum_num", 0, 0x7fffffff);

        // hm
        ApiArrayNode ndhmList("hmlist", 0, MAX_ALARMLIST_COUNT);
        ApiRangeNode<int> ndHmtype("hm_type", 0, 128);
        ApiRangeNode<int> ndmapNum("map_num", 0, 0x7fffffff);
        ApiRangeNode<int> ndHmWidth("hm_width", 0, 0x7fffffff);
        ApiRangeNode<int> ndHmheight("hm_height", 0, 0x7fffffff);
        ApiRangeNode<int> ndMaplens("map_lens", 0, 0x7fffffff);
        ApiRangeNode<int> ndHmversion("hm_version", 0, 128);
        ApiRangeNode<int> ndHmdataType("hm_datatype", 0, 128);
        ApiRangeNode<int> ndObjNum("hm_objNum", 0, 0x7fffffff);
        ApiRangeNode<string> ndhmImageData("hm_img");

        ApiObjectNode ndHeatMap("HM");
        ApiRangeNode<string> ndHMData("hm_data");

        ApiObjectNode ndAiSnap("ai_snap_picture");
        ApiObjectNode ndlogcollect("log_collect");
        ApiRangeNode<string> ndfilename("file_name", 0, 128);
        ApiRangeNode<string> nddate("dir_name", 0, 128);

		ApiRangeNode<string> curVerNode("cur_version", 0, 64);
		ApiRangeNode<string> newVerNode("new_version", 0, 64);
		ApiObjectNode ndFtpChkUpgrade("devInfo_ftp_check_update");
		ApiObjectNode ndLangStrs("lang_strs");
        ApiNode<bool> ndStorageDiskRefresh("storage_disk_refresh");
		
        subscribe_info_t SBinfo{};

        bool prewHddStateOK = false;
        static bool bFirstGetAlarmInfo = false; 
        vector<PrewHddStateFlag> all_hddinfo(MAX_REC_HDD_NUM, PHSF_NoDisk);
        if (ApiSessionManage::instanc()->GetHddFmtStatus() != 1) 
        {
            all_hddinfo = getPreviewHddState();
        }
        if (all_hddinfo.end() != find(all_hddinfo.begin(), all_hddinfo.end(), PHSF_OK))
        {
            prewHddStateOK = true;
        }

        if (eventV.empty())
        {
            rep.AddMember(ndHeatAlarm, 0);
        }
        hl::json::Value arrAlarmList(hl::json::kArrayType);
        hl::json::Value arrSnapList(hl::json::kArrayType);
        hl::json::Value arrccList(hl::json::kArrayType);
        hl::json::Value arrhmList(hl::json::kArrayType);

        bool haveSnapFlag[MAX_CHN_NUM] {};
		SnapManager::Image img[MAX_CHN_NUM] {};
        int s32SnapId[MAX_CHN_NUM] {};
		
        struct timespec t;
        clock_gettime(CLOCK_MONOTONIC, &t);
        
        int s32Id = t.tv_nsec%999; 
        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            s32SnapId[s32Chn] = s32Id + s32Chn;
        }

        bool onlyOneEvent = eventV.size() == 1 ? true : false;
        while (!eventV.empty())
        {
            ALARM_INFO_S AlarmInfo;
            std::shared_ptr<newAlarmBase> AlarmBase = eventV[0];
            eventV.erase(eventV.begin());

            hl::json::Value arrSysAlarm(hl::json::kArrayType);
            hl::json::Value arrChnAlarm(hl::json::kArrayType);
            int countSysAlarm = 0, countChnAlarm = 0; //, countParamAlarm = 0;
            hl::json::Value obj(hl::json::kObjectType);
            if (AlarmBase->getAlarmType() == ALARMEVENT)
            {
                std::shared_ptr<newAlarmEvent> newAlarmEventInfo = std::dynamic_pointer_cast<newAlarmEvent>(AlarmBase);
                AlarmInfo = *(newAlarmEventInfo->getEventInfo());
                const IpcSysJsonPara::EventMotionParam_t *pstEventParam = NULL;
                GetStructPtrM(pstEventParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
                if (rep.isEventPush() && !pstEventParam->AlarmPrecise && AlarmInfo.GeneralAlarm.s32Status == ALARM_STOP) 
                {
                    if (onlyOneEvent)
                        rep.EventPushNodata = true;
                    continue;
                }

                
                do
                {
                    int type = AlarmInfo.AlarmType;

                    
                    if ((MOTION_ALARM_E == type) || (IO_ALARM_E == type) || (MOTION_PIR_ALARM_E == type) ||
                        (VIDEO_HIDE_ALARM_E == type) || (SOUND_DETECTION_E == type) ||
                        (INT_MANAGE_ALARM_E == type) || (REPORT_MOTION == type))
                    {
                        if (AlarmInfo.GeneralAlarm.s32Status == ALARM_START && newAlarmEventInfo->getSnapImg().Data.data() && isPushImg)
                        {
                            if (!haveSnapFlag[AlarmInfo.GeneralAlarm.s32Channel])
                                img[AlarmInfo.GeneralAlarm.s32Channel] = newAlarmEventInfo->getSnapImg();
                            haveSnapFlag[AlarmInfo.GeneralAlarm.s32Channel] = true;
                            eventchkpublic(rep, sid, AlarmInfo, type, arrAlarmList, s32SnapId[AlarmInfo.GeneralAlarm.s32Channel], true);
                        }
                        else
                        {
                            eventchkpublic(rep, sid, AlarmInfo, type, arrAlarmList);
                        }
                    }
                    else if (type == LOG_COLLECTION_E) 
                    {
                        hl::json::Value objlog(hl::json::kObjectType);
                        std::string tmp_date = AlarmInfo.LogCollectionAlarm.date;
                        std::string tmpfilename = AlarmInfo.LogCollectionAlarm.filename;
                        rep.AddMember(nddate, tmp_date, &objlog);
                        rep.AddMember(ndfilename, tmpfilename, &objlog);
                        rep.AddMember(ndlogcollect, objlog);
                    }
					else if (type == FTP_CHECK_UPDATE_E) 
					{
	                    hl::json::Value ObjChkUpgrade(hl::json::kObjectType);
						if (Upgrade::Instance()->m_serverHaveNewVersion)
						{
							if (Upgrade::Instance()->m_newGrade == 2)
							{
								rep.AddMember(curVerNode, Upgrade::Instance()->m_curVer, &ObjChkUpgrade);
								rep.AddMember(newVerNode, Upgrade::Instance()->m_newVer, &ObjChkUpgrade);
								
								std::map<std::string, std::string> mapLangTips = Upgrade::Instance()->m_mapLangTips;
								if (mapLangTips.size() > 0)
								{
									hl::json::Value objLangStr(hl::json::kObjectType);
									for (auto it = mapLangTips.begin(); it != mapLangTips.end(); it++)
									{
										ApiRangeNode<string> ndLang(it->first, 0, 256);
										rep.AddMember(ndLang, it->second, &objLangStr);
									}
									rep.AddMember(ndLangStrs, objLangStr, &ObjChkUpgrade);
								}
							}
							rep.AddMember(ndFtpChkUpgrade, ObjChkUpgrade);
                        }
                    }
                    else if (type == STORAGE_DISK_REFRESH_E) 
                    {
                        RS_U32 u32HddStatus[MAX_REC_HDD_NUM] = {0};
                        CHddManage::Instance()->GetHddState((HDD_STATE_E *)u32HddStatus);
                        for (int i = 0; i < MAX_REC_HDD_NUM; i++)
                        {
                            if (u32HddStatus[i] == HDDS_FORMATTING)
                            {
                                rep.AddMember(ndStorageDiskRefresh, true);
                                break;
                            }
                            else if (i == MAX_REC_HDD_NUM - 1)
                            {
                                rep.AddMember(ndStorageDiskRefresh, false);
                            }
						}	
					}
                    else
                    {
                        eventchkpublic(rep, sid, AlarmInfo, type, arrAlarmList);
                    }
                } while (0);
            }
             else if((AlarmBase->getAlarmType() == AIFACE || AlarmBase->getAlarmType() == AIOBJ || AlarmBase->getAlarmType() == AIPLATE))
	        {
	        	if(!isPushImg && rep.isEventPush())
	        	{
					if(onlyOneEvent)
						rep.EventPushNodata = true;
					continue;
				}

                AiTools::SDocument d(boost::make_shared<AiTools::Document>());
                AlarmBase->toJson(d);
                hl::json::Value &mData = *d;
                rep.AddMember(ndAiSnap, mData);
                rep.SetAiPushSnap(d); 
            }
#ifdef _SUPPORT_INT_V3_
            else if (AlarmBase->getAlarmType() == CCALARM)
            {
                hl::json::Value obj(hl::json::kObjectType);
                std::shared_ptr<ccAlarmInfo> CcInfo = std::dynamic_pointer_cast<ccAlarmInfo>(AlarmBase);
                std::vector<char> ccData = *(CcInfo->getData());
                rsCrossHeadInf *pCrossHeadInfo = (rsCrossHeadInf *)ccData.data();
                rsCrossObjInf *pCrossObjInfo = (rsCrossObjInf *)(ccData.data() + sizeof(rsCrossHeadInf));
                rep.AddMember(ndChannel, 0, &obj);
                rep.AddMember(ndCCtype, pCrossObjInfo->objType, &obj);
                rep.AddMember(ndCCobjNum, pCrossHeadInfo->objNum, &obj);
                rep.AddMember(ndCCversion, pCrossHeadInfo->version, &obj);
                rep.AddMember(ndCCinNum, pCrossObjInfo->inNum, &obj);
                rep.AddMember(ndCCoutNum, pCrossObjInfo->outNum, &obj);
                rep.AddMember(ndCCinSumNum, pCrossObjInfo->inSumNum, &obj);
                rep.AddMember(ndCCoutSumNum, pCrossObjInfo->outSumNum, &obj);
                rep.AddMember(ndAlarmObj, obj, &arrccList);
            }
            else if (AlarmBase->getAlarmType() == HMALARM)
            {
                hl::json::Value obj(hl::json::kObjectType);
                std::shared_ptr<hmAlarmInfo> hmInfo = std::dynamic_pointer_cast<hmAlarmInfo>(AlarmBase);
                std::vector<char> hmData = *(hmInfo->getData());

                rsHeatHeadInf *pstHeatHeadInf = (rsHeatHeadInf *)hmData.data();
                rsHeatMapInf *pstHeatMapInf = (rsHeatMapInf *)(hmData.data() + sizeof(rsHeatHeadInf));

                SnapBuffer buff;
                buff.resize((pstHeatMapInf->mapLens / 3 + 3) * 4);
                base64_bits_to_64((unsigned char *)buff.data(), (unsigned char *)hmData.data() + sizeof(rsHeatHeadInf) + sizeof(rsHeatMapInf), pstHeatMapInf->mapLens);

                hl::json::Value strImgData(rapidjson::kStringType);
                strImgData.SetString(buff.data(), strlen(buff.data()), rep.GetDoc().GetAllocator());

                rep.AddMember(ndChannel, 0, &obj);
                rep.AddMember(ndHmtype, pstHeatMapInf->objType, &obj);
                rep.AddMember(ndmapNum, pstHeatHeadInf->mapNum, &obj);
                rep.AddMember(ndHmWidth, pstHeatMapInf->mapSize.w, &obj);
                rep.AddMember(ndHmheight, pstHeatMapInf->mapSize.h, &obj);
                rep.AddMember(ndMaplens, pstHeatMapInf->mapLens, &obj);
                rep.AddMember(ndHmversion, pstHeatHeadInf->version, &obj);
                rep.AddMember(ndHmdataType, pstHeatMapInf->dataType, &obj);
                rep.AddMember(ndObjNum, pstHeatMapInf->objNum, &obj);
                rep.AddMember(ndhmImageData, strImgData, &obj);
                rep.AddMember(ndAlarmObj, obj, &arrhmList);
            }
#endif
            countChnAlarm = arrChnAlarm.Size();

            if (countChnAlarm > 0)
            {
                rep.AddMember(ndChannelAlarm, ndAlarmObj, arrChnAlarm, &obj);
            }

            if ((countSysAlarm > 0) || (countChnAlarm > 0))
            {
                rep.AddMember(ndAlarmObj, obj, &arrAlarmList);
            }
        }

        if (arrAlarmList.Size() > 0)
        {
            rep.AddMember(ndAlarmList, ndAlarmObj, arrAlarmList);
        }

        if (arrccList.Size() > 0)
        {
            rep.AddMember(ndccCountList, ndAlarmObj, arrccList);
        }

        if (arrhmList.Size() > 0)
        {
            rep.AddMember(ndhmList, ndAlarmObj, arrhmList);
        }

        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
        	if (haveSnapFlag[s32Chn] && isPushImg)
            {
                hl::json::Value objSnap(hl::json::kObjectType);
                rep.AddMember(ndChannel, s32Chn, &objSnap);
                rep.AddMember(ndImgId, s32SnapId[s32Chn], &objSnap);
	            SnapBuffer buff;
	            buff.resize((img[s32Chn].Data.size() / 3 + 3) * 4);
	            base64_bits_to_64((unsigned char *)buff.data(), (unsigned char *)img[s32Chn].Data.data(), img[s32Chn].Data.size());

	            rep.AddMember(ndImageTime, (int)img[s32Chn].FrameHead.Time, &objSnap);
                std::string image_encode = "base64";
                rep.AddMember(ndImageEncode, image_encode, &objSnap);
                std::string image_format = "image/jpeg";
                rep.AddMember(ndImageFormat, image_format, &objSnap);

                hl::json::Value strImgData(rapidjson::kStringType);
            	strImgData.SetString(buff.data(), strlen(buff.data()), rep.GetDoc().GetAllocator());
                rep.AddMember(ndImageData, strImgData, &objSnap);
                rep.AddMember(ndAlarmObj, objSnap, &arrSnapList);
            }
        }

        if (arrSnapList.Size() > 0)
        {
            rep.AddMember(ndSnapData, ndAlarmObj, arrSnapList);
        }

        bFirstGetAlarmInfo = false;
    }

    void firstRequest(AutoReply& rep)
    {
        ApiRangeNode<string> ndTime("time", 19, 19); // MM/DD/YYYY hh:mm:ss
        // system alarm
        ApiArrayNode ndSystemAlarm("system_alarm", 0, MAX_ALARMLIST_COUNT);
        ApiRangeNode<string> ndDeviceName("device_name", 0, 36);
        ApiObjectNode ndHdd("hdd");
        ApiFixedNode<string, 2> ndHddType("hdd_alarm_type", list_of("Error")("Ok"), false, 0);
        ApiFixedNode<string, 7> ndHddInfo("hdd_alarm_info", list_of("")("Full")("Bad")("Unformat")("Readonly")("Warning")("NoDisk"),
                                          list_of(PHSF_OK)(PHSF_FULL)(PHSF_BAD)(PHSF_UNFORMAT)(PHSF_RDONLY)(PHSF_WARNING)(PHSF_NoDisk)); 

        ApiArrayNode ndAlarmList("alarm_list", 0, MAX_ALARMLIST_COUNT);
        ApiObjectNode ndAlarmObj("");
        char fmtTime[64] = "%02d/%02d/%04d %02d:%02d:%02d";

        bool prewHddStateOK = false;
        static bool bFirstGetAlarmInfo = false; 
        vector<PrewHddStateFlag> all_hddinfo(MAX_REC_HDD_NUM, PHSF_NoDisk);
        if (ApiSessionManage::instanc()->GetHddFmtStatus() != 1) 
        {
            all_hddinfo = getPreviewHddState();
        }
        if (all_hddinfo.end() != find(all_hddinfo.begin(), all_hddinfo.end(), PHSF_OK))
        {
            prewHddStateOK = true;
        }

        string Transfer;
		hl::json::Value arrAlarmList(hl::json::kArrayType);
		hl::json::Value arrSysAlarm(hl::json::kArrayType);
		hl::json::Value arrChnAlarm(hl::json::kArrayType);
		
        char buf[32] = {0};
        DateTime_t stDateTime = SysTimeManage::GetSysTime();
		rs_sprintf_s(buf, sizeof(buf), fmtTime, stDateTime.month, stDateTime.day, stDateTime.year,
						stDateTime.hour, stDateTime.minute, stDateTime.second);
		Transfer = buf;

		hl::json::Value obj(hl::json::kObjectType);
		rep.AddMember(ndTime, Transfer, &obj);

		hl::json::Value objSysAlarm(hl::json::kObjectType);

		do
		{
			//system alarm
			//device name
			const IpcSysJsonPara::KeyParam_t* pkeyParam = NULL;
        	GetStructPtrM(pkeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

			if(NULL != pkeyParam)
            {
                Transfer = pkeyParam->DeviceName;
                rep.AddMember(ndDeviceName, Transfer, &objSysAlarm);
            }

			//hdd
			hl::json::Value objHdd(hl::json::kObjectType);
			
			if(prewHddStateOK)
			{
				rep.AddMember(ndHddType, 1, &objHdd);
				rep.AddMember(ndHddInfo, PHSF_OK, &objHdd);
				rep.AddMember(ndHdd, objHdd, &objSysAlarm);
			}
			else
			{
				for(auto it = all_hddinfo.begin(); it != all_hddinfo.end(); ++it)
				{
					hl::json::Value objHdd(hl::json::kObjectType);
					rep.AddMember(ndHddType, 0, &objHdd);
					rep.AddMember(ndHddInfo, *it, &objHdd);
					rep.AddMember(ndHdd, objHdd, &objSysAlarm); 
				}
			}
			
			rep.AddMember(ndAlarmObj, objSysAlarm, &arrSysAlarm);
		}while(0);

		if(arrSysAlarm.Size() > 0)
		{
			rep.AddMember(ndSystemAlarm, ndAlarmObj, arrSysAlarm, &obj);
		}

		rep.AddMember(ndAlarmObj, obj, &arrAlarmList);

		if(arrAlarmList.Size() > 0)
		{
			rep.AddMember(ndAlarmList, ndAlarmObj, arrAlarmList);
		}

	}

	void action_eventCheck(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid)
	{
		HTTP_API_CALL_DBG
		
		ApiRangeNode<unsigned int> ndSubscribeId("subscribe_id", 1, 0xFFFFFFFF);
		ApiRangeNode<unsigned int> ndDataPos("data_pos", 0, 0xFFFFFFFF);
	    ApiObjectNode ndExtData("ext_data");
	    ApiArrayNode ndSubscribeType("subscribe_type");
	    ApiArrayNode ndUnSubscribeType("unsubscribe_type");
	    ApiFixedNode<string, 3> ndSnapResolution("snap_resolution",list_of("no_snapshot")("640x480")("1280x720"),list_of(NO_SNAP)(SNAP_VGA)(SNAP_720P));
		ApiArrayNode ndEvent("event",0,SUBS_MAX_NUM);
		ApiFixedNode<string, 7> ndEventItem("", list_of("motion")("io")("videoloss")("videohide")("int")("sound_dectet")("all"), 
												list_of(SUBS_MOTION)(SUBS_IO)(SUBS_MOTION_PIR)(SUBS_VIDEO_HIDE)(SUBS_INT_MANAGE)(SUBS_SOUND_DETECTION)(SUBS_EVENT_ALL));
		ApiArrayNode ndAipush("aipushpic",0,SUBS_MAX_NUM);
		ApiFixedNode<string, 7> ndAipushItem("",list_of("all"),list_of(SUBS_AI_PUSH));

		ApiRangeNode<unsigned int> ndReaderID("reader_id", 1, 0xFFFFFFFF);
		ApiRangeNode<unsigned int> ndSequence("sequence", 0, 0xFFFFFFFF);
		ApiRangeNode<unsigned int> ndLapNumber("lap_number", 0, 0xFFFFFFFF);

        AutoReply rep(v, handle, user_name, remoteip);

        if (!pSessionManage()->getDevReboot() && !rep.IsValid(user_name))
        {
            sleep(1);
            return;
        }

        unsigned int u32ReadIndex = 0, u32ReadPos = 0;
        int ret = 0;
        bool hasReadId = false;
        if (rep.FindMember(ndReaderID, u32ReadIndex))
        {
            hasReadId = true;
        }
        rep.FindMember(ndSequence, u32ReadPos);
        ApiRangeNode<string> ndPlusEventCHK("plus_eventchk"); 
        bool newEventFlag = false;
        string plus_eventchk;
        rep.FindMember(ndPlusEventCHK, newEventFlag);
        if (rep.FindMember(ndPlusEventCHK, plus_eventchk))
        {
            newEventFlag = true;
        }
        int value;
        if (newEventFlag)
        {
            rep.setSubscribePush(true);
            
            RS_S32 imgWidth = 0;
            RS_S32 imgHeight = 0;
            bool bFind = false;
            string Transfer;
            int nValue;
            std::bitset<SUBS_MAX_NUM> subscribe_type;
            Subs_Snap_res_t SnapRes = NO_SNAP;
            bool unsubscribeflag = false; 
            bool isNeedImag = false;
            const hl::json::Value &extInfo = rep.FindMember(ndExtData, bFind);
            if (bFind && extInfo.IsObject())
            {
                const hl::json::Value &subsArray = rep.FindMember(ndSubscribeType, bFind, &extInfo); 

                if (bFind && subsArray.IsArray())
                {
                    for (int i = 0; i < subsArray.Size(); i++)
                    {
                        const hl::json::Value &subsArrayobj = subsArray[i];

                        std::list<int> subscribelist;
                        if (rep.FindMember(ndEvent, ndEventItem, subscribelist, &subsArrayobj))
                        {
                            for (BOOST_AUTO(ptr, subscribelist.begin()); ptr != subscribelist.end(); ptr++)
                            {
                                subscribe_type[*ptr] = 1;
                            }
                        }
                        if (rep.FindMember(ndAipush, ndAipushItem, subscribelist, &subsArrayobj))
                        {
                            for (BOOST_AUTO(ptr, subscribelist.begin()); ptr != subscribelist.end(); ptr++)
                            {
                                subscribe_type[*ptr] = 1;
                            }
                        }
                    }
                }

                const hl::json::Value &unsubsArray = rep.FindMember(ndUnSubscribeType, bFind, &extInfo); 
                if (bFind && unsubsArray.IsArray())
                {
                    unsubscribeflag = true;
                    for (int i = 0; i < unsubsArray.Size(); i++)
                    {
                        const hl::json::Value &unsubsArrayobj = unsubsArray[i];
                        std::list<int> unsubscribelist;
                        if (rep.FindMember(ndEvent, ndEventItem, unsubscribelist, &unsubsArrayobj))
                        {
                            for (BOOST_AUTO(ptr, unsubscribelist.begin()); ptr != unsubscribelist.end(); ptr++)
                            {
                                subscribe_type[*ptr] = 1;
                            }
                        }
                        if (rep.FindMember(ndAipush, ndAipushItem, unsubscribelist, &unsubsArrayobj))
                        {
                            for (BOOST_AUTO(ptr, unsubscribelist.begin()); ptr != unsubscribelist.end(); ptr++)
                            {
                                subscribe_type[*ptr] = 1;
                            }
                        }
                    }
                }
		        if(rep.FindMember(ndSnapResolution,value,&extInfo))
		        {
		        	isNeedImag = true;
		            if(value == 0)
		            {
		            	isNeedImag = false;
						SnapRes = NO_SNAP;
					}
					else if(value == 1)
		            {
						SnapRes = SNAP_VGA;
					}
					else if(value == 2)
		            {
						SnapRes = SNAP_720P;
					}
					else
					{
						SnapRes = SNAP_VGA;
					}
					#ifdef __PLATFORM_NT9856X__ 
					SnapRes = SNAP_VGA;
					#endif
		        }
                if (!unsubscribeflag)
                {
                    subscribe_type[SUBS_OTHERS] = 1; 
                }
                bool retValue = newEventManage::instance().subscribe(sid, u32ReadIndex, u32ReadPos, subscribe_type, SnapRes, unsubscribeflag); 
                if (false == retValue)
                {
                    CDEBUG(DBG_COLOR_RED, "Not found reader");
                    return rep.SetRespond(0, "Not found reader", "readerID_invalid");
                }
            }

            
            std::vector<std::shared_ptr<newAlarmBase>> eventV = newEventManage::instance().takeAlarm(sid, u32ReadIndex, u32ReadPos, ret, 8000);
            if (ret == -1)
            {
                CDEBUG(DBG_COLOR_RED, "Not found reader");
                return rep.SetRespond(0, "Not found reader", "readerID_invalid");
            }
            if (!hasReadId) 
            {
                firstRequest(rep);

                u32ReadPos = 0;
            }
            else
            {
				action_NewEventCheck(rep,sid,eventV,isNeedImag);
            }
            rep.AddMember(ndReaderID, u32ReadIndex);
            rep.AddMember(ndSequence, u32ReadPos);
        }
        else
        {
            if (u32ReadIndex)
            {
                std::vector<std::shared_ptr<newAlarmBase>> eventV = newEventManage::instance().takeAlarm(sid, u32ReadIndex, u32ReadPos, ret, 8000);
                action_NewEventCheck(rep, sid, eventV, false); 
                if (ret == -1)                                 
                {
                    std::bitset<SUBS_MAX_NUM> subscribe_type;
                    subscribe_type[SUBS_EVENT_ALL] = 1;
                    newEventManage::instance().subscribe(sid, u32ReadIndex, u32ReadPos, subscribe_type, NO_SNAP, false, 120); 
                }
            }
            else 
            {
                firstRequest(rep);
                std::bitset<SUBS_MAX_NUM> subscribe_type;
                subscribe_type[SUBS_EVENT_ALL] = 1;
                newEventManage::instance().subscribe(sid, u32ReadIndex, u32ReadPos, subscribe_type, NO_SNAP, false, 120); 
            }
            rep.AddMember(ndReaderID, u32ReadIndex);
            rep.AddMember(ndSequence, u32ReadPos);
            rep.AddMember(ndLapNumber, 0);
        }
    }

    //-----------------------------------Event Check---------------------------------------------------------------------------
    void action_alarmReport(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
        std::string sid = info->session_id;

        pSessionManage()->pushAlarmEventList(*v, handle, user_name, remoteip, sid);
    }

    void action_IOAlarmConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string& sid, ACTION_TYPE type)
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

        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        ApiFixedNode<string, 255> ndChannel("channel");
        initChannelNode(ndChannel, 0, pstFuncSwitch->u8IOAlarmInNum);

        ApiObjectNode ndItem("");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, pstFuncSwitch->u8IOAlarmInNum);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, pstFuncSwitch->u8IOAlarmInNum);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdLocalIn;
        initLocalNode(vcNdLocalIn, 0, pstFuncSwitch->u8IOAlarmInNum);
        ApiFixedNode<string, 2> ndAlarm_type("alarm_type", list_of("Normally-Open")("Normally-Close"), false, 0);
        ApiFixedNode<string, 2> ndAlarmSetting("alarm_settings", list_of("Disable")("Input"), false, 0);
        
        ApiArrayNode NdTriggerOut("alarm_out", 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, MAX_CHN_NUM> ndTriggerOutItem("");
        initLocalNode(ndTriggerOutItem, 0, pstFuncSwitch->u8IOAlarmOutNum);

        ApiNode<bool> ndSendEmail("send_email");
        ApiFixedNode<string, 5> ndRecordDelayTime("post_recording", list_of("0")("5")("10")("20")("30"), list_of(254)(0)(1)(2)(3));

        ApiArrayNode ndRecordChannel("channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndRecordChannelItem("");
        initChannelNode(ndRecordChannelItem, 0, GetMaxChnNum());

        ApiArrayNode ndFtpPicUploadChannel("ftp_picture_upload_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndFtpPicUploadChannelItem("");
        initChannelNode(ndFtpPicUploadChannelItem, 0, GetMaxChnNum());

        ApiArrayNode ndCloudPicUploadChannel("picture_cloud_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndCloudPicUploadChannelItem("");
        initChannelNode(ndCloudPicUploadChannelItem, 0, GetMaxChnNum());
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiArrayNode ndFtpVdUploadChannel("ftp_video_upload_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndFtpVdUploadChannelItem("");
        initChannelNode(ndFtpVdUploadChannelItem, 0, GetMaxChnNum());

        ApiArrayNode ndCloudVdUploadChannel("video_cloud_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndCloudVdUploadChannelItem("");
        initChannelNode(ndCloudVdUploadChannelItem, 0, GetMaxChnNum());
#endif

        ApiNode<bool> ndRecordEnable("record_enable");
        ApiNode<bool> ndEnFtpPicUpload("ftp_picture_upload");
        ApiNode<bool> ndCloudPicSwitch("picture_to_cloud");
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiNode<bool> ndFtpVdSwitch("ftp_video_upload");
        ApiNode<bool> ndCloudVdSwitch("video_to_cloud");
#endif
        ApiNode<bool> ndFloodlightLinkage("light_linkage");
        ApiNode<bool> ndEnforcerLightLinkage("enforcerlight_linkage");
        ApiNode<bool> ndSirenLinkage("siren_linkage");

        ApiNode<bool> ndflame_detec("flame_detection"); 

#ifdef __PLATFORM_MTK_SSC369G__
        ApiNode<bool> ndSupportCopy("support_copy");
        ApiFixedNode<string, 1> ndCopyChn("copy_ch", list_of("all"), false, 0);
#endif

		bool isnewsche = pSessionManage()->getSessionScheType(sid); 
        ApiArrayNode ndCategory("schedule", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);
        ApiFixedNode<string, 16> ndType("schedule_type");

        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiFixedNode<string, 8> ndScheduleListItems("");
        initLocalNode(ndScheduleListItems, 0, 8);

        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24 * 60 - 1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24 * 60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);

        std::map<int, std::string> mapType;

        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        if (pstFuncSwitch->EmailEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_ELM_IO, "SendEmail"));
        }

        if (pstFuncSwitch->u8IOAlarmOutNum)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_ALM_IO, "AlarmOut"));
        }

        if (pstFuncSwitch->FtpEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FTP_IO, "FtpPicUpload"));
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_VDL_IO, "FtpVdUpload"));
            }
#endif
        }

        if (pstFuncSwitch->DropBoxEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_CLD_IO, "CloudPicUpload"));
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_CDV_IO, "CloudVdUpload"));
            }
#endif
        }

        if (pstFuncSwitch->RecToFileEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_REC_IO, "Record"));
        }

        if (pstFuncSwitch->AudioAlarmFlag)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_SRN_IO, "Siren"));
        }

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, pstFuncSwitch->u8IOAlarmInNum);

#ifdef __PLATFORM_MTK_SSC369G__
            rep.AddMember(ndSupportCopy, true);
#endif

            for (int s32Index = 0; s32Index < pstFuncSwitch->u8IOAlarmInNum; s32Index++)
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

                hl::json::Value &alarmIOItem = rep.AddItemsMemberRange(vcNdLocalIn[s32Index], pChannelInfo);
                rep.AddItemsMemberRange(ndAlarm_type, &alarmIOItem);
                rep.AddItemsMemberRange(ndAlarmSetting, &alarmIOItem);
                if(pstFuncSwitch->u8IOAlarmOutNum > 0)
                {
                    rep.AddItemsMemberRange(NdTriggerOut, ndTriggerOutItem, &alarmIOItem);
                }

                if (pstFuncSwitch->RecToFileEnable)
                {
                    if (GetMaxChnNum() > 1)
                        rep.AddItemsMemberRange(ndRecordChannel, ndRecordChannelItem, &alarmIOItem);
                    else
                        rep.AddItemsMemberRange(ndRecordEnable, &alarmIOItem);

                    rep.AddItemsMemberRange(ndRecordDelayTime, &alarmIOItem);
                }

                if (pstFuncSwitch->EmailEnable)
                {
                    rep.AddItemsMemberRange(ndSendEmail, &alarmIOItem);
                }

                if (pstFuncSwitch->FtpEnable)
                {
                    if (GetMaxChnNum() > 1)
                    {
                        rep.AddItemsMemberRange(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, &alarmIOItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        rep.AddItemsMemberRange(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, &alarmIOItem);
#endif
                    }

                    rep.AddItemsMemberRange(ndEnFtpPicUpload, &alarmIOItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    rep.AddItemsMemberRange(ndFtpVdSwitch, &alarmIOItem);
#endif
                }

                if (pstFuncSwitch->DropBoxEnable)
                {
                    if (GetMaxChnNum() > 1)
                    {
                        rep.AddItemsMemberRange(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, &alarmIOItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddItemsMemberRange(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, &alarmIOItem);
                        }
#endif
                    }
                    else
                    {
                        rep.AddItemsMemberRange(ndCloudPicSwitch, &alarmIOItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddItemsMemberRange(ndCloudVdSwitch, &alarmIOItem);
                        }
#endif
                    }
                }

                if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                {
                    mapType.erase(IpcSysJsonPara::JST_FLT_IO); 

                    
                    
#if defined(_SUPPORT_THERMAL_) || defined(__PLATFORM_NT9853X__)
                    if ((pstFuncSwitch->SupportFullColorMode == RS_FALSE) ||
                        (pCamera->ImageSetting != 0 && pCamera->ImageSetting != 3))
                    {
                        mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_IO, "FloodLight"));
                        rep.AddItemsMemberRange(ndFloodlightLinkage, &alarmIOItem);
                    }
#else
                    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
                    {
                        if ((pstFuncSwitch->SupportFullColorMode == RS_FALSE) ||
                            (pCamera[s32Chn].ImageSetting != 0 && pCamera[s32Chn].ImageSetting != 3))
                        {
                            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_IO, "FloodLight"));
                            rep.AddItemsMemberRange(ndFloodlightLinkage, &alarmIOItem);
                            break;
                        }
                    }
#endif
                }

                if (pstFuncSwitch->RedBlueLightEnable)
                {
                    mapType.erase(IpcSysJsonPara::JST_EFT_IO);  

                    
                    
#if defined(_SUPPORT_THERMAL_) || defined(__PLATFORM_NT9853X__)
                    mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_IO, "EnforcerLight"));
                    rep.AddItemsMemberRange(ndEnforcerLightLinkage, &alarmIOItem);
#else
                    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
                    {
                        mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_IO, "EnforcerLight"));
                        rep.AddItemsMemberRange(ndEnforcerLightLinkage, &alarmIOItem);
                        break;
                    }
#endif
                }

                if (pstFuncSwitch->AudioAlarmFlag)
                {
                    rep.AddItemsMemberRange(ndSirenLinkage, &alarmIOItem);
                }

#ifdef __PLATFORM_MTK_SSC369G__
                rep.AddItemsMemberRange(ndCopyChn, &alarmIOItem);
#endif

				if(!isnewsche)
				{
					hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &alarmIOItem);
	                hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
	                initScheduleType(mapType, ndType);
	                rep.AddMemberRange(ndType, &categoryItem);
	                hl::json::Value &week = rep.AddMemberRange(ndWeek, &categoryItem);
	                hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
	                rep.AddMemberRange(ndDay, &weekItem);
	                hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
	                rep.AddItemsMemberRange(ndTimeItem, &time);
				}
                else
                {
                    hl::json::Value &ScheduleList = rep.AddItemsMemberRange(ndScheduleList, ndScheduleListItems, &alarmIOItem);
                    hl::json::Value &ScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &ScheduleList);
                    rep.AddMemberRange(ndScheduleListItemEnable, &ScheduleListItems);
                    rep.AddMemberRange(ndStartTime, &ScheduleListItems);
                    rep.AddMemberRange(ndEndTime, &ScheduleListItems);
                    hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &ScheduleListItems);
                    rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);
                }
					
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::IOParam_t *pstIOParam = NULL;
            GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
            const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
            GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);

            for (int s32Index = 0; s32Index < pstFuncSwitch->u8IOAlarmInNum; s32Index++)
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
                rep.AddMember(ndAlarm_type, pstIOParam[s32Index].IoAlarmSet, &objChannel);
                rep.AddMember(ndAlarmSetting, pstIOParam[s32Index].AlarmSetting, &objChannel);

                if(pstFuncSwitch->u8IOAlarmOutNum)
                {
                    hl::json::Value jvAlarmoutArray(hl::json::kArrayType);
                    for (int i = 0; i < pstFuncSwitch->u8IOAlarmOutNum; i++)
                    {
                        if (CHK_BIT(&pstIOParam[s32Index].AlarmOutManager, i))
                            rep.AddMember(ndTriggerOutItem, i, &jvAlarmoutArray);
                    }
                    rep.AddMember(NdTriggerOut, ndTriggerOutItem, jvAlarmoutArray, &objChannel);
                }

                if (pstFuncSwitch->RecToFileEnable)
                {
                    rep.AddMember(ndRecordDelayTime, pstIOParam[s32Index].RecordDelayTime, &objChannel);

                    if (GetMaxChnNum() > 1)
                    {
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < GetMaxChnNum(); j++)
                        {
                            if (CHK_BIT(&pstIOParam[s32Index].RecordLink, j))
                                rep.AddMember(ndRecordChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndRecordChannel, ndRecordChannelItem, jvChnArray, &objChannel);
                    }
                    else
                    {
                        rep.AddMember(ndRecordEnable, pstIOParam[s32Index].RecordSwitch ? true : false, &objChannel);
                    }
                }

                if (pstFuncSwitch->EmailEnable)
                {
                    rep.AddMember(ndSendEmail, pstIOParam[s32Index].EmailLink ? true : false, &objChannel);
                }

                if (pstFuncSwitch->FtpEnable)
                {
                    if (GetMaxChnNum() > 1)
                    {
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < GetMaxChnNum(); j++)
                        {
                            if (CHK_BIT(&pstIOParam[s32Index].FtpPicLinkChn, j))
                                rep.AddMember(ndFtpPicUploadChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, jvChnArray, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        hl::json::Value jvChnArray1(hl::json::kArrayType);
                        for (int j = 0; j < GetMaxChnNum(); j++)
                        {
                            if (CHK_BIT(&pstIOParam[s32Index].FtpVideoLinkChn, j))
                                rep.AddMember(ndFtpVdUploadChannelItem, j, &jvChnArray1);
                        }
                        rep.AddMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, jvChnArray1, &objChannel);
#endif
                    }

                    rep.AddMember(ndEnFtpPicUpload, pstIOParam[s32Index].FtpUploadSwitch ? true : false, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    rep.AddMember(ndFtpVdSwitch, pstIOParam[s32Index].FtpVdUploadSwitch ? true : false, &objChannel);
#endif
                }

                if (pstFuncSwitch->DropBoxEnable)
                {
                    if (GetMaxChnNum() > 1)
                    {
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < GetMaxChnNum(); j++)
                        {
                            if (CHK_BIT(&pstIOParam[s32Index].CloudSwitch, j))
                                rep.AddMember(ndCloudPicUploadChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, jvChnArray, &objChannel);

#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            hl::json::Value jvChnArray1(hl::json::kArrayType);
                            for (int j = 0; j < GetMaxChnNum(); j++)
                            {
                                if (CHK_BIT(&pstIOParam[s32Index].CloudVdSwitch, j))
                                    rep.AddMember(ndCloudVdUploadChannelItem, j, &jvChnArray1);
                            }
                            rep.AddMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, jvChnArray1, &objChannel);
                        }
#endif
                    }
                    rep.AddMember(ndCloudPicSwitch, pstIOParam[s32Index].CloudSwitch ? true : false, &objChannel);

#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        rep.AddMember(ndCloudVdSwitch, pstIOParam[s32Index].CloudVdSwitch ? true : false, &objChannel);
                    }
#endif
                }

                if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                {
                    mapType.erase(IpcSysJsonPara::JST_FLT_IO);  

                    
                    
#if defined(_SUPPORT_THERMAL_) || defined(__PLATFORM_NT9853X__)
                    for (int s32Chn = 0; s32Chn < 1; s32Chn++)
#else
                    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
#endif
                    {
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[s32Chn].ImageSetting == 1)
                        {
                            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_IO, "FloodLight"));
                            rep.AddMember(ndFloodlightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[s32Index].FloodLightLinkSwitch, DETERRENCE_IO), &objChannel);
                            break;
                        }
                    }
                }

                if (pstFuncSwitch->AudioAlarmFlag)
                {
                    rep.AddMember(ndSirenLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[s32Index].SirenLinkSwitch, DETERRENCE_IO), &objChannel);
                }

                if (pstFuncSwitch->RedBlueLightEnable)
                {
                    mapType.erase(IpcSysJsonPara::JST_EFT_IO); 

                    
                    
#if defined(_SUPPORT_THERMAL_) || defined(__PLATFORM_NT9853X__)
                    for (int s32Chn = 0; s32Chn < 1; s32Chn++)
#else
                    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
#endif
                    {
                        mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_IO, "EnforcerLight"));
                        rep.AddMember(ndEnforcerLightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[s32Index].WarningLightLinkSwitch, DETERRENCE_IO), &objChannel);
                        break;
                    }
                }

                hl::json::Value arrMode(hl::json::kArrayType);

				if(!isnewsche)
				{
                    
					for (int n = 0; n != ndType.GetUseCount(); n++)
	                {
	                    int as32Type;
	                    hl::json::Value objMode(hl::json::kObjectType);

	                    if (ndType.GetSrcValueByIndex(n, as32Type))
	                    {
	                        unsigned char u8Schedule[8][48]{};
	                        pIpcJParmManage().GetScheduleParameter(as32Type, u8Schedule, s32Index);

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
                else
                {
                    unsigned int jschtype;
                    std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                    u8Schedule.clear();
                    pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_IO, u8Schedule, s32Index);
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
                            rep.AddMember(ndStartTime, it->_start_time, &jvScheduleListItemObj);
                            rep.AddMember(ndEndTime, it->_end_time, &jvScheduleListItemObj);
                            rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                        }
                        rep.AddMember(ndScheduleList, jvScheduleListArr, &objChannel);
                    }
                }

                rep.AddMember(vcNdLocalIn[s32Index], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::IOParam_t stIOParam[MAX_ALARMIO_GROUPNUM], stIOParamBp[MAX_ALARMIO_GROUPNUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam);
            rs_memcpy_s(stIOParamBp, sizeof(stIOParamBp), stIOParam, sizeof(stIOParam));

            IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam[MAX_CHN_NUM], stDeterrenceParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
            rs_memcpy_s(stDeterrenceParamBp, sizeof(stDeterrenceParamBp), stDeterrenceParam, sizeof(stDeterrenceParam));

            unsigned int u32IndexBit = 0;
            int nValue;
            bool bFind = false;
			httpoptlog::WebEventOptLog optlog(NET_CLT_IPCIOALARM, atoi(user_name.c_str()), remoteip, "Alarm Input");

            for (int s32Index = 0; s32Index < pstFuncSwitch->u8IOAlarmInNum; s32Index++)
            {
                SET_BIT_UNINT(&u32IndexBit, s32Index);

                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdLocalIn[s32Index], bFind, &objChannelInfo);
                    if (bFind && objChannelInfo.IsObject())
                    {
                        if (rep.FindMember(ndAlarm_type, nValue, &objChannel))
                        {
                            stIOParam[s32Index].IoAlarmSet = (RS_U8)nValue;
                        }
                        if (rep.FindMember(ndAlarmSetting, nValue, &objChannel))
                        {
                            stIOParam[s32Index].AlarmSetting = (RS_U8)nValue;
                        }

                        if (pstFuncSwitch->u8IOAlarmOutNum)
                        {
                            std::list<int> listAlarmoutChannel;
                            if (rep.FindMember(NdTriggerOut, ndTriggerOutItem, listAlarmoutChannel, &objChannel))
                            {
                                DEBUG("listAlarmoutChannel.size:%d", listAlarmoutChannel.size());
                                stIOParam[s32Index].AlarmOutManager = 0;
                                for (BOOST_AUTO(ptr, listAlarmoutChannel.begin()); ptr != listAlarmoutChannel.end(); ptr++)
                                {
                                    SET_BIT(&stIOParam[s32Index].AlarmOutManager, *ptr);
                                }
                            }
                        }

                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            if (rep.FindMember(ndRecordDelayTime, nValue, &objChannel))
                            {
                                stIOParam[s32Index].RecordDelayTime = (RS_U8)nValue;
                            }

                            if (GetMaxChnNum() > 1)
                            {
                                std::list<int> lstRecordChannel;
                                if (rep.FindMember(ndRecordChannel, ndRecordChannelItem, lstRecordChannel, &objChannel))
                                {
                                    stIOParam[s32Index].RecordLink = 0;
                                    for (BOOST_AUTO(ptr, lstRecordChannel.begin()); ptr != lstRecordChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stIOParam[s32Index].RecordLink, *ptr);
                                    }
                                }
                                if (stIOParam[s32Index].RecordLink != 0)
                                {
                                    stIOParam[s32Index].RecordSwitch = true;
                                }
                                else
                                {
                                    stIOParam[s32Index].RecordSwitch = false;
                                }
                            }

                            if (rep.FindMember(ndRecordEnable, nValue, &objChannel))
                            {
                                stIOParam[s32Index].RecordSwitch = (RS_U8)nValue;
                            }
                        }

                        if (pstFuncSwitch->EmailEnable && rep.FindMember(ndSendEmail, nValue, &objChannel))
                        {
                            stIOParam[s32Index].EmailLink = (RS_U8)nValue;
                        }

                        if (pstFuncSwitch->DropBoxEnable)
                        {
                            if (GetMaxChnNum() > 1)
                            {
                                std::list<int> lstCloudPicChannel;
                                if (rep.FindMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, lstCloudPicChannel, &objChannel))
                                {
                                    stIOParam[s32Index].CloudSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstCloudPicChannel.begin()); ptr != lstCloudPicChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stIOParam[s32Index].CloudSwitch, *ptr);
                                    }
                                }
                            }

                            if (rep.FindMember(ndCloudPicSwitch, nValue, &objChannel))
                            {
                                stIOParam[s32Index].CloudSwitch = (RS_U8)nValue;
                            }
                        }

                        if (pstFuncSwitch->FtpEnable)
                        {
                            if (GetMaxChnNum() > 1)
                            {
                                std::list<int> lstFtpUploadChannel;
                                if (rep.FindMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, lstFtpUploadChannel, &objChannel))
                                {
                                    stIOParam[s32Index].FtpPicLinkChn = 0;
                                    for (BOOST_AUTO(ptr, lstFtpUploadChannel.begin()); ptr != lstFtpUploadChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stIOParam[s32Index].FtpPicLinkChn, *ptr);
                                    }
                                }
                            }

                            if (rep.FindMember(ndEnFtpPicUpload, nValue, &objChannel))
                            {
                                stIOParam[s32Index].FtpUploadSwitch = (RS_U8)nValue;
                            }
                        }

#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable && pstFuncSwitch->DropBoxEnable)
                        {
                            if (GetMaxChnNum() > 1)
                            {
                                std::list<int> lstCloudVdChannel;
                                if (rep.FindMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, lstCloudVdChannel, &objChannel))
                                {
                                    stIOParam[s32Index].CloudVdSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstCloudVdChannel.begin()); ptr != lstCloudVdChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stIOParam[s32Index].CloudVdSwitch, *ptr);
                                    }
                                }
                            }

                            if (rep.FindMember(ndCloudVdSwitch, nValue, &objChannel))
                            {
                                stIOParam[s32Index].CloudVdSwitch = (RS_U8)nValue;
                            }
                        }

                        if (pstFuncSwitch->FtpEnable)
                        {
                            if (GetMaxChnNum() > 1)
                            {
                                std::list<int> lstFtpVdUploadChannel;
                                if (rep.FindMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, lstFtpVdUploadChannel, &objChannel))
                                {
                                    stIOParam[s32Index].FtpVideoLinkChn = 0;
                                    for (BOOST_AUTO(ptr, lstFtpVdUploadChannel.begin()); ptr != lstFtpVdUploadChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stIOParam[s32Index].FtpVideoLinkChn, *ptr);
                                    }
                                }
                            }

                            if (rep.FindMember(ndFtpVdSwitch, nValue, &objChannel))
                            {
                                stIOParam[s32Index].FtpVdUploadSwitch = (RS_U8)nValue;
                            }
                        }
#endif

                        if ((pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag) &&
                            rep.FindMember(ndFloodlightLinkage, nValue, &objChannel))
                        {
                            mapType.erase(IpcSysJsonPara::JST_FLT_IO);  

                            
                            
#if defined(_SUPPORT_THERMAL_) || defined(__PLATFORM_NT9853X__)
                            for (int s32Chn = 0; s32Chn < 1; s32Chn++)
#else
                            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
#endif
                            {
                                if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[s32Chn].ImageSetting == 1)
                                {
                                    if (nValue)
                                    {
                                        SET_BIT_UNINT(&stDeterrenceParam[s32Index].FloodLightLinkSwitch, DETERRENCE_IO);
                                    }
                                    else
                                    {
                                        CLR_BIT_UNINT(&stDeterrenceParam[s32Index].FloodLightLinkSwitch, DETERRENCE_IO);
                                    }

                                    mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_IO, "FloodLight"));
                                    break;
                                }
                            }
                        }

                        if (pstFuncSwitch->RedBlueLightEnable && rep.FindMember(ndEnforcerLightLinkage, nValue, &objChannel))
                        {
                            mapType.erase(IpcSysJsonPara::JST_EFT_IO);  

                            
                            
#if defined(_SUPPORT_THERMAL_) || defined(__PLATFORM_NT9853X__)
                            for (int s32Chn = 0; s32Chn < 1; s32Chn++)
#else
                            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
#endif
                            {
                                if (nValue)
                                {
                                    SET_BIT_UNINT(&stDeterrenceParam[s32Index].WarningLightLinkSwitch, DETERRENCE_IO);
                                }
                                else
                                {
                                    CLR_BIT_UNINT(&stDeterrenceParam[s32Index].WarningLightLinkSwitch, DETERRENCE_IO);
                                }

                                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_IO, "EnforcerLight"));
                                break;
                        }
                        }

                        if (pstFuncSwitch->AudioAlarmFlag && rep.FindMember(ndSirenLinkage, nValue, &objChannel))
                        {
                            if (nValue)
                            {
                                SET_BIT_UNINT(&stDeterrenceParam[s32Index].SirenLinkSwitch, DETERRENCE_IO);
                            }
                            else
                            {
                                CLR_BIT_UNINT(&stDeterrenceParam[s32Index].SirenLinkSwitch, DETERRENCE_IO);
                            }
                        }

						if(!isnewsche)
						{
	                        initScheduleType(mapType, ndType);
	                        const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);
	                        if (bFind && categoryArray.IsArray())
	                        {
	                            for (unsigned int k = 0; k < categoryArray.Size(); k++)
	                            {
	                                int as32Type = 0;
	                                unsigned char u8Schedule[8][48]{};
                                    unsigned char u8ScheduleBp[8][48]{};
	                                const hl::json::Value &objCategory = categoryArray[k];

	                                if (rep.FindMember(ndType, nValue, &objCategory))
	                                {
	                                    as32Type = nValue;
	                                }

	                                const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objCategory);

	                                if (bFind && weekArray.IsArray() && (weekArray.Size() == 7))
	                                {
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
	                                }

	                                pIpcJParmManage().GetScheduleParameter(as32Type, u8ScheduleBp, s32Index);
                                    if(memcmp(u8Schedule, u8ScheduleBp, sizeof(u8Schedule)))
                                    {
                                        pIpcJParmManage().SetScheduleParameter(as32Type, u8Schedule, s32Index, true);
                                    }
	                            }
	                        }
						}
                        else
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

                                    if (rep.FindMember(ndStartTime, nValue, &jvScheduleListItemObj))
                                    {
                                        tmp_data._start_time = nValue;
                                    }

                                    if (rep.FindMember(ndEndTime, nValue, &jvScheduleListItemObj))
                                    {
                                        tmp_data._end_time = nValue;
                                    }
                                    u8Schedule.push_back(tmp_data);
                                }

                                pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_IO, u8ScheduleBp, s32Index);
                                if(!(u8Schedule == u8ScheduleBp))
                                {
                                    pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FUN_IO, u8Schedule, s32Index, true);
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
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam, u32IndexBit, true);
            }

            if (memcmp(stIOParam, stIOParamBp, sizeof(stIOParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam, u32IndexBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_IO, stIOParamBp, stIOParam, u32IndexBit);
            }

             
            if (u32IndexBit)
            {
                if ((pstFuncSwitch->FloodLightFlag) ||
                    (pstFuncSwitch->RedBlueLightEnable) ||
                    (pstFuncSwitch->AudioAlarmFlag))
                {
                    LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_IO_E);
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeIOAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_IOAlarm);
    }

    void action_getIOAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_IOAlarm);
    }

    void action_setIOAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_IOAlarm);
	}

    void action_AlarmOutputConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid, ACTION_TYPE type)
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

        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        ApiFixedNode<string, 255> ndChannel("channel");
        initChannelNode(ndChannel, 0, pstFuncSwitch->u8IOAlarmOutNum);

        ApiObjectNode ndItem("");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, pstFuncSwitch->u8IOAlarmOutNum);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdLocalOut;
        char buf[32] = {0};
        string Transfer;
        for (int i = 0; i < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; ++i) // Local IO
        {
            rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
            rs_sprintf_s(buf, sizeof(buf), "Local->%d", i + 1);
            Transfer = buf;
            ApiObjectNode Local(Transfer);
            vcNdLocalOut.push_back(Local);
        }

        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiFixedNode<string, 8> ndScheduleListItems("");
        initLocalNode(ndScheduleListItems, 0, 8);
        ApiFixedNode<string, 4> ndAlarmOutTime("latch_time", list_of("5")("10")("20")("30"), false, 0);

        bool isnewsche = pSessionManage()->getSessionScheType(sid); 
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24 * 60 - 1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24 * 60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, pstFuncSwitch->u8IOAlarmOutNum);

            for (int s32Index = 0; s32Index < pstFuncSwitch->u8IOAlarmOutNum; s32Index++)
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

                hl::json::Value &alarmIOItem = rep.AddItemsMemberRange(vcNdLocalOut[s32Index], pChannelInfo);
                rep.AddItemsMemberRange(ndAlarmOutTime, &alarmIOItem);

                hl::json::Value &ScheduleList = rep.AddItemsMemberRange(ndScheduleList, ndScheduleListItems, &alarmIOItem);
                hl::json::Value &ScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &ScheduleList);
                rep.AddMemberRange(ndScheduleListItemEnable, &ScheduleListItems);
                rep.AddMemberRange(ndStartTime, &ScheduleListItems);
                rep.AddMemberRange(ndEndTime, &ScheduleListItems);
                hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &ScheduleListItems);
                rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::IOParam_t *pstIOParam = NULL;
            GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
            
            for (int s32Index = 0; s32Index < pstFuncSwitch->u8IOAlarmOutNum; s32Index++)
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
                rep.AddMember(ndAlarmOutTime, pstIOParam[s32Index].AlarmOutTime, &objChannel);
                if (isnewsche)
                {
                    unsigned int jschtype;
                    std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                    u8Schedule.clear();
                    pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_OUTPUT, u8Schedule, s32Index);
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
                            rep.AddMember(ndStartTime, it->_start_time, &jvScheduleListItemObj);
                            rep.AddMember(ndEndTime, it->_end_time, &jvScheduleListItemObj);
                            rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                        }
                        rep.AddMember(ndScheduleList, jvScheduleListArr, &objChannel);
                    }
                }

                rep.AddMember(vcNdLocalOut[s32Index], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::IOParam_t stIOParam[MAX_ALARMIO_GROUPNUM], stIOParamBp[MAX_ALARMIO_GROUPNUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam);
            rs_memcpy_s(stIOParamBp, sizeof(stIOParamBp), stIOParam, sizeof(stIOParam));
            httpoptlog::WebEventOptLog optlog(NET_CLT_IPCIOALARM, atoi(user_name.c_str()), remoteip, "Alarm Output");
            unsigned int u32IndexBit = 0;
            int nValue;
            bool bFind = false;
			
            for (int s32Index = 0; s32Index < pstFuncSwitch->u8IOAlarmOutNum; s32Index++)
            {
                SET_BIT_UNINT(&u32IndexBit, s32Index);

                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdLocalOut[s32Index], bFind, &objChannelInfo);
                    if (bFind && objChannelInfo.IsObject())
                    {
                        if (rep.FindMember(ndAlarmOutTime, nValue, &objChannel))
                        {
                            stIOParam[s32Index].AlarmOutTime = nValue;
                        }
                        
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

                                if (rep.FindMember(ndStartTime, nValue, &jvScheduleListItemObj))
                                {
                                    tmp_data._start_time = nValue;
                                }

                                if (rep.FindMember(ndEndTime, nValue, &jvScheduleListItemObj))
                                {
                                    tmp_data._end_time = nValue;
                                }
                                u8Schedule.push_back(tmp_data);
                            }
                            pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_OUTPUT, u8ScheduleBp, s32Index);
                            if(!(u8Schedule == u8ScheduleBp))
                            {
                                pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FUN_OUTPUT, u8Schedule, s32Index, true);
                            }
                        }

                        if (memcmp(stIOParam, stIOParamBp, sizeof(stIOParam)))
                        {
                            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam, u32IndexBit, true);
                            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_IO, stIOParamBp, stIOParam, u32IndexBit);
                        }
                    }
                }
            }
        }
        return rep.SetRespond(1);
    }

    void action_rangeAlarmOutputConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_AlarmOutput);
    }

    void action_getAlarmOutputConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_AlarmOutput);
    }

    void action_setAlarmOutputConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_AlarmOutput);
    }

    void action_motionAlarmConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string& sid, ACTION_TYPE type)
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

        string Transfer;
        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        bool isChannelPage = false, isAlarmlPage = false, isAllPage = false;
        ApiFixedNode<string, 3> ndPageType("page_type", list_of("ChannelConfig")("AlarmConfig")("AllConfig"), false, 0);
        if (!rep.FindMember(ndPageType, Transfer))
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (Transfer != "AlarmConfig" && Transfer != "ChannelConfig" && Transfer != "AllConfig")
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (Transfer == "ChannelConfig")
        {
            isChannelPage = true;
        }
        else if (Transfer == "AlarmConfig")
        {
            isAlarmlPage = true;
        }
        else if (Transfer == "AllConfig") 
        {
            isChannelPage = true;
            isAllPage = true;
        }

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);

        ApiFixedNode<string, 3> ndSwannMotionSwitch("switch", list_of("Disable")("Motion")("Motion & PIR"), list_of(0)(1)(2)); 
        ApiNode<bool> ndMotionSwitch("switch");

        ApiFixedNode<int, 8> ndSensitivity("sensitivity", list_of(8)(7)(6)(5)(4)(3)(2)(1), list_of(8)(7)(6)(5)(4)(3)(2)(1));
        ApiRangeNode<int> ndIntervals("intervals", 1, 256);
        ApiArrayNode ndAlarmOutManage("alarm_out", 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, MAX_ALARMIO_GROUPNUM> ndAlarmChnItem("");
        initLocalNode(ndAlarmChnItem, 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, 4> ndAlarmOutTime("latch_time", list_of("5")("10")("20")("30"), false, 0);
        ApiFixedNode<string, 5> ndRecordDelayTime("post_recording", list_of("0")("5")("10")("20")("30"), list_of(254)(0)(1)(2)(3));
        ApiArrayNode ndRegionSetting("region_setting", 0, 200 * 8);
        ApiRangeNode<int> ndRegionSettingItem("", 0, 1);
        ApiRangeNode<int> ndMbcol("mbcol", 1, 44);
        ApiRangeNode<int> ndMbrow("mbrow", 1, 36);
        ApiNode<bool> ndEmailLink("send_email");
        ApiNode<bool> ndSMDswitch("smart_moiton_detection");
        ApiFixedNode<string, 4> ndtargettype("target_type", list_of("Motion")("Pedestrian")("Vehicle")("Pedestrian & Vehicle"), list_of(0)(1)(2)(3));

#if (MAX_CHN_NUM > 1)
        ApiArrayNode ndRecordChannel("record_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndRecordChannelItem("");
        initChannelNode(ndRecordChannelItem, 0, MAX_CHN_NUM);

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
#else
        ApiNode<bool> ndRecordSwitch("record_enable");
        ApiNode<bool> ndEnFtpPicUpload("ftp_picture_upload");
        ApiNode<bool> ndCloudPicSwitch("picture_to_cloud");
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiNode<bool> ndFtpVdSwitch("ftp_video_upload");
        ApiNode<bool> ndCloudVdSwitch("video_to_cloud");
#endif
#endif

        ApiNode<bool> ndFloodlightLinkage("light_linkage");
        ApiNode<bool> ndEnforcerLightLinkage("enforcerlight_linkage");
        ApiNode<bool> ndSirenLinkage("siren_linkage");
#ifdef _SUPPORT_EVENTPUSH_
        ApiNode<bool> ndHttpListening("http_listening");
#endif
#ifdef __PLATFORM_MTK_SSC369G__
        ApiNode<bool> ndSupportCopy("support_copy");
        ApiFixedNode<string, 1> ndCopyChn("copy_ch", list_of("all"), false, 0);
#endif


        bool isnewsche = pSessionManage()->getSessionScheType(sid); 
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiObjectNode ndScheduleListItems("");
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24*60-1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24*60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);
  
        ApiArrayNode ndCategory("schedule", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);
        ApiFixedNode<string, 16> ndType("schedule_type");

        ApiArrayNode ndMutualExclusion("mutual_exclusion", 0, 14);
		ApiFixedNode<string, 15> ndMutualExclusionItems("", list_of("PID")("LCD")("SOD")("PD")("FD")("CC")("SMD")\
		("HEATMAP")("CD")("QD")("LPD")("OD")("INTRUSION")("REGIONENTRANCE")("REGIONEXITING"), list_of(E_INT_CONTROL_PID)(E_INT_CONTROL_LCD)(E_INT_CONTROL_SOD)\
            (E_INT_CONTROL_DLPD)(E_INT_CONTROL_DLFD)(E_INT_CONTROL_CC)(E_INT_CONTROL_SMD)(E_INT_CONTROL_HEATMAP)(E_INT_CONTROL_CD)(E_INT_CONTROL_QD)(E_INT_CONTROL_LPD)\
            (E_INT_CONTROL_OD)(E_INT_CONTROL_INTRUSION)(E_INT_CONTROL_REGIONENTRANCE)(E_INT_CONTROL_REGIONEXITING));

        std::map<int, std::string> mapType;
        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        if (pstFuncSwitch->EmailEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_ELM_MOTION, "SendEmail"));
        }

        if (pstFuncSwitch->u8IOAlarmOutNum)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_ALM_MOTION, "AlarmOut"));
        }

        if (pstFuncSwitch->FtpEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FTP_MOTION, "FtpPicUpload"));
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_VDL_MOTION, "FtpVdUpload"));
            }
#endif
        }

        if (pstFuncSwitch->DropBoxEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_CLD_MOTION, "CloudPicUpload"));
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_CDV_MOTION, "CloudVdUpload"));
            }
#endif
        }

        if (pstFuncSwitch->RecToFileEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_REC_MOTION, "Record"));
        }

        if (pstFuncSwitch->AudioAlarmFlag)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_SRN_MOTION, "Siren"));
        }

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, MAX_CHN_NUM);

#ifdef __PLATFORM_MTK_SSC369G__
            if (isAlarmlPage)
            {
                rep.AddMember(ndSupportCopy, true);
            }
#endif

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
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

                hl::json::Value &alarmMotionItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &alarmMotionItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);
                if (isChannelPage)
                {
                    rep.AddItemsMemberRange(ndMotionSwitch, &alarmMotionItem);

#ifdef _SUPPORT_INT_V3_
                    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_SMD))
                    {
                        rep.AddItemsMemberRange(ndtargettype, &alarmMotionItem, "", "", AutoReply::MODE_RW);
                    }
#endif

                    rep.AddItemsMemberRange(ndSensitivity, &alarmMotionItem);
                    rep.AddItemsMemberRange(ndRegionSetting, &alarmMotionItem);
                    rep.AddItemsMemberRange(ndMbcol, &alarmMotionItem, "", "", AutoReply::MODE_R);
                    rep.AddItemsMemberRange(ndMbrow, &alarmMotionItem, "", "", AutoReply::MODE_R);
                    rep.AddItemsMemberRange(ndAlarmOutManage, ndAlarmChnItem, &alarmMotionItem);

                    if (isAllPage)
                    {
                        
                            if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                            {
                                mapType.erase(IpcSysJsonPara::JST_FLT_MOTION); 

#ifdef _SUPPORT_THERMAL_ 
                                if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                                if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                                {
                                    mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_MOTION, "FloodLight"));
                                    rep.AddItemsMemberRange(ndFloodlightLinkage, &alarmMotionItem);
                                }
                            }

                            if (pstFuncSwitch->RedBlueLightEnable)
                            {
                                mapType.erase(IpcSysJsonPara::JST_EFT_MOTION); 
                                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_MOTION, "EnforcerLight"));
                                rep.AddItemsMemberRange(ndEnforcerLightLinkage, &alarmMotionItem);
                            }

                            if (pstFuncSwitch->AudioAlarmFlag)
                            {
                                rep.AddItemsMemberRange(ndSirenLinkage, &alarmMotionItem);
                            }
                        
                    }

					if(isnewsche)
                    {     
                        hl::json::Value &jvScheduleList = rep.AddItemsMemberRange(ndScheduleList, &alarmMotionItem);
                        hl::json::Value &jvScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &jvScheduleList);
                        rep.AddMemberRange(ndScheduleListItemEnable, &jvScheduleListItems);
                        rep.AddMemberRange(ndStartTime, &jvScheduleListItems);
                        rep.AddMemberRange(ndEndTime, &jvScheduleListItems);
                        hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &jvScheduleListItems);
                        rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);    
                    }

                }
                else if (isAlarmlPage)
                {
#ifdef __PLATFORM_MTK_SSC369G__
                    rep.AddItemsMemberRange(ndCopyChn, &alarmMotionItem);
#endif

                    if (pstFuncSwitch->u8IOAlarmOutNum)
                    {
                        rep.AddItemsMemberRange(ndAlarmOutTime, &alarmMotionItem);
#ifdef _SUPPORT_THERMAL_
                        if (pstFuncSwitch->u8IOAlarmOutNum == 1)
                        {
                            ndAlarmOutManage.SetSingleDefaultValue(true);
                            rep.AddItemsMemberRange(ndAlarmOutManage, ndAlarmChnItem, &alarmMotionItem, "", "", true, true); 
                        }
                        else
                        {
                            rep.AddItemsMemberRange(ndAlarmOutManage, ndAlarmChnItem, &alarmMotionItem);
                        }
#else
                        rep.AddItemsMemberRange(ndAlarmOutManage, ndAlarmChnItem, &alarmMotionItem);
#endif
                    }

                    if (pstFuncSwitch->RecToFileEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        rep.AddItemsMemberRange(ndRecordChannel, ndRecordChannelItem, &alarmMotionItem);
#else
                        rep.AddItemsMemberRange(ndRecordSwitch, &alarmMotionItem);
#endif
                        rep.AddItemsMemberRange(ndRecordDelayTime, &alarmMotionItem);
                    }

                    if (pstFuncSwitch->EmailEnable)
                    {
                        rep.AddItemsMemberRange(ndEmailLink, &alarmMotionItem);
                    }

                    if (pstFuncSwitch->FtpEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        rep.AddItemsMemberRange(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, &alarmMotionItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        rep.AddItemsMemberRange(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, &alarmMotionItem);
#endif
#else
                        rep.AddItemsMemberRange(ndEnFtpPicUpload, &alarmMotionItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        rep.AddItemsMemberRange(ndFtpVdSwitch, &alarmMotionItem);
#endif
#endif
                    }

                    if (pstFuncSwitch->DropBoxEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        rep.AddItemsMemberRange(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, &alarmMotionItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddItemsMemberRange(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, &alarmMotionItem);
                        }
#endif
#else
                        rep.AddItemsMemberRange(ndCloudPicSwitch, &alarmMotionItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddItemsMemberRange(ndCloudVdSwitch, &alarmMotionItem);
                        }
#endif
#endif
                    }

#ifdef _SUPPORT_EVENTPUSH_
                    rep.AddItemsMemberRange(ndHttpListening, &alarmMotionItem);
#endif

                     
                    
                        if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                        {
                            mapType.erase(IpcSysJsonPara::JST_FLT_MOTION); 

#ifdef _SUPPORT_THERMAL_ 
                            if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                            if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                            {
                                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_MOTION, "FloodLight"));
                                rep.AddItemsMemberRange(ndFloodlightLinkage, &alarmMotionItem);
                            }
                        }

                        if (pstFuncSwitch->RedBlueLightEnable)
                        {
                            mapType.erase(IpcSysJsonPara::JST_EFT_MOTION); 
                            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_MOTION, "EnforcerLight"));
                            rep.AddItemsMemberRange(ndEnforcerLightLinkage, &alarmMotionItem);
                        }

                        if (pstFuncSwitch->AudioAlarmFlag)
                        {
                            rep.AddItemsMemberRange(ndSirenLinkage, &alarmMotionItem);
                        }
                    
                    
                    if(!isnewsche)
					{
						hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &alarmMotionItem);
					    hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
					    initScheduleType(mapType, ndType);
					    rep.AddMemberRange(ndType, &categoryItem);
					    hl::json::Value &week = rep.AddMemberRange(ndWeek, &categoryItem);
					    hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
					    rep.AddMemberRange(ndDay, &weekItem);
					    hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
					    rep.AddItemsMemberRange(ndTimeItem, &time);
					}
                   
                }
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::MotionParam_t *pstMotionParam = NULL;
            GetStructPtrM(pstMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
            const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
            GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);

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
                if (isChannelPage)
                {
                    
                        rep.AddMember(ndMotionSwitch, pstMotionParam[ch].MotionSwitch, &objChannel);
                    

#ifdef _SUPPORT_INT_V3_
                    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_SMD))
                    {
                        rep.AddMember(ndSMDswitch, pstMotionParam[ch].SMDswitch, &objChannel);
                        if (pstMotionParam[ch].SMDswitch)
                        {
                            if (pstMotionParam[ch].TargetType & 0x01 && pstMotionParam[ch].TargetType != 3)
                            {
                                rep.AddMember(ndtargettype, 1, &objChannel);
                            }
                            else if (pstMotionParam[ch].TargetType & 0x02 && pstMotionParam[ch].TargetType != 3)
                            {
                                rep.AddMember(ndtargettype, 2, &objChannel);
                            }
                            else if (pstMotionParam[ch].TargetType == 3)
                            {
                                rep.AddMember(ndtargettype, 3, &objChannel);
                            }
                        }
                        else
                        {
                            rep.AddMember(ndtargettype, 0, &objChannel);
                        }
                    }
#endif

                    rep.AddMember(ndSensitivity, (int)(8 - pstMotionParam[ch].Sensitivity), &objChannel);

                    hl::json::Value regionSetting(hl::json::kArrayType);
                    for (int j = 0; j < 200; j++)
                    {
                        for (int k = 0; k < 8; k++)
                        {
                            if (CHK_BIT(&pstMotionParam[ch].RegionSetting[j], k))
                            {
                                rep.AddMember(ndRegionSettingItem, 1, &regionSetting);
                            }
                            else
                            {
                                rep.AddMember(ndRegionSettingItem, 0, &regionSetting);
                            }
                        }
                    }

                    if(isnewsche)
                    {
                        unsigned int jschtype;
                        std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                        u8Schedule.clear();
                        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_MOTION, u8Schedule, ch);

                        hl::json::Value jvScheduleListArr(hl::json::kArrayType);
                        for(std::vector<IpcSysJsonPara::schedule_group_data>::iterator it = u8Schedule.begin(); it != u8Schedule.end(); ++it)
                        {
                            hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
                            rep.AddMember(ndScheduleListItemEnable, it->_enable, &jvScheduleListItemObj);

                            hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                            for(int d = 0; d < 7; d++)
                            {
                                if(CHK_BIT_UNINT(&it->_weekday, d))
                                {
                                    rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                                }
                            }
                            rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                            rep.AddMember(ndStartTime, it->_start_time, &jvScheduleListItemObj);
                            rep.AddMember(ndEndTime, it->_end_time, &jvScheduleListItemObj);
                            rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                        }
                        rep.AddMember(ndScheduleList, jvScheduleListArr, &objChannel);     
                    }

                    rep.AddMember(ndRegionSetting, ndRegionSettingItem, regionSetting, &objChannel);
                    rep.AddMember(ndMbrow, MOTION_VBLOCK, &objChannel);
                    rep.AddMember(ndMbcol, MOTION_HBLOCK, &objChannel);

                    if (isAllPage)
                    {
                        if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                        {
#ifdef _SUPPORT_THERMAL_ 
                            if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                            if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                            {
                                rep.AddMember(ndFloodlightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_MD), &objChannel);
                            }
                        }

#ifdef _SUPPORT_THERMAL_ 
                        if (pstFuncSwitch->RedBlueLightEnable)
#else
                        if (pstFuncSwitch->RedBlueLightEnable)
#endif
                        {
                            rep.AddMember(ndEnforcerLightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_MD), &objChannel);
                        }

                        if (pstFuncSwitch->AudioAlarmFlag)
                        {
                            rep.AddMember(ndSirenLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_MD), &objChannel);
                        }
                    }

                    std::map<int, int> mapMutualType = CIntelligent::Instance()->CheckMutualType(ch, E_INT_CONTROL_SMD);
                    if(mapMutualType[ch] > 0 && (pstMotionParam[ch].TargetType > 0))
                    {
                        hl::json::Value jvMutualExclusionArr(hl::json::kArrayType);
                        for(int i = E_INT_CONTROL_PID; i < E_INT_CONTROL_MAX; i++)
                        {
                            if(CHK_BIT_UNINT(&mapMutualType[ch], i))
                            {
                                rep.AddMember(ndMutualExclusionItems, i, &jvMutualExclusionArr);
                            }
                        }
                        rep.AddMember(ndMutualExclusion, jvMutualExclusionArr, &objChannel);
                    }
                }
                else if (isAlarmlPage)
                {
#ifdef __PLATFORM_MTK_SSC369G__
                    rep.AddMember(ndCopyChn, 0, &objChannel);
#endif

                    if (pstFuncSwitch->RecToFileEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstMotionParam[ch].RecordSwitch, j))
                                rep.AddMember(ndRecordChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndRecordChannel, ndRecordChannelItem, jvChnArray, &objChannel);
#else
                        rep.AddMember(ndRecordSwitch, pstMotionParam[ch].RecordSwitch, &objChannel);
#endif
                        rep.AddMember(ndRecordDelayTime, pstMotionParam[ch].RecordDelayTime, &objChannel);
                    }

                    if (pstFuncSwitch->u8IOAlarmOutNum)
                    {
                        hl::json::Value AlarmOutManage(hl::json::kArrayType);

                        for (int i = 0; i < pstFuncSwitch->u8IOAlarmOutNum; i++)
                        {
                            if (CHK_BIT(&pstMotionParam[ch].AlarmOutManager, i))
                            {
                                rep.AddMember(ndAlarmChnItem, i, &AlarmOutManage);
                            }
                        }

                        rep.AddMember(ndAlarmOutManage, AlarmOutManage, &objChannel);
                        rep.AddMember(ndAlarmOutTime, pstMotionParam[ch].AlarmOutTime, &objChannel);
                    }

                    if (pstFuncSwitch->EmailEnable)
                    {
                        rep.AddMember(ndEmailLink, pstMotionParam[ch].EmailLink, &objChannel);
                    }

                    if (pstFuncSwitch->FtpEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstMotionParam[ch].FtpUploadSwitch, j))
                                rep.AddMember(ndFtpPicUploadChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, jvChnArray, &objChannel);

#ifdef _SUPPORT_VIDEO_UPLOAD_
                        hl::json::Value jvChnArray1(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstMotionParam[ch].FtpVdUploadSwitch, j))
                                rep.AddMember(ndFtpVdUploadChannelItem, j, &jvChnArray1);
                        }
                        rep.AddMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, jvChnArray1, &objChannel);
#endif
#else
                        rep.AddMember(ndEnFtpPicUpload, pstMotionParam[ch].FtpUploadSwitch ? 1 : 0, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        rep.AddMember(ndFtpVdSwitch, pstMotionParam[ch].FtpVdUploadSwitch ? true : false, &objChannel);
#endif
#endif
                    }

                    if (pstFuncSwitch->DropBoxEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstMotionParam[ch].CloudSwitch, j))
                                rep.AddMember(ndCloudPicUploadChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, jvChnArray, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            hl::json::Value jvChnArray1(hl::json::kArrayType);
                            for (int j = 0; j < MAX_CHN_NUM; j++)
                            {
                                if (CHK_BIT(&pstMotionParam[ch].CloudVdSwitch, j))
                                    rep.AddMember(ndCloudVdUploadChannelItem, j, &jvChnArray1);
                            }
                            rep.AddMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, jvChnArray1, &objChannel);
                        }
#endif
#else
                        rep.AddMember(ndCloudPicSwitch, pstMotionParam[ch].CloudSwitch, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddMember(ndCloudVdSwitch, pstMotionParam[ch].CloudVdSwitch, &objChannel);
                        }
#endif
#endif
                    }

                    if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                    {
                        mapType.erase(IpcSysJsonPara::JST_FLT_MOTION); 

#ifdef _SUPPORT_THERMAL_ 
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                        {
                            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_MOTION, "FloodLight"));
                            rep.AddMember(ndFloodlightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_MD), &objChannel);
                        }
                    }

                    if (pstFuncSwitch->AudioAlarmFlag)
                    {
                        rep.AddMember(ndSirenLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_MD), &objChannel);
                    }

                    if (pstFuncSwitch->RedBlueLightEnable)
                    {
                        mapType.erase(IpcSysJsonPara::JST_EFT_MOTION); 
                        mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_MOTION, "EnforcerLight"));
                        rep.AddMember(ndEnforcerLightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_MD), &objChannel);
                    }

#ifdef _SUPPORT_EVENTPUSH_
                    const IpcSysJsonPara::EventMotionParam_t *pstEventParam = NULL;
                    GetStructPtrM(pstEventParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
                    rep.AddMember(ndHttpListening, pstEventParam[ch].LinkagePushSwitch[0], &objChannel);
#endif

					if(!isnewsche)
					{
	                    initScheduleType(mapType, ndType);
	                    hl::json::Value arrMode(hl::json::kArrayType);
	                    for (int n = 0; n != ndType.GetUseCount(); n++)
	                    {
	                        int as32Type;
	                        hl::json::Value objMode(hl::json::kObjectType);

	                        if (ndType.GetSrcValueByIndex(n, as32Type))
	                        {
	                            unsigned char u8Schedule[8][48]{};
	                            pIpcJParmManage().GetScheduleParameter(as32Type, u8Schedule, ch);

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
                }

                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM], stMotionParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
            rs_memcpy_s(stMotionParamBp, sizeof(stMotionParam), stMotionParam, sizeof(stMotionParam));

            IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam[MAX_CHN_NUM], stDeterrenceParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
            rs_memcpy_s(stDeterrenceParamBp, sizeof(stDeterrenceParamBp), stDeterrenceParam, sizeof(stDeterrenceParam));

#ifdef _SUPPORT_EVENTPUSH_
            IpcSysJsonPara::EventMotionParam_t stEventParam[MAX_CHN_NUM], stEventParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam);
            rs_memcpy_s(stEventParamBp, sizeof(stEventParamBp), stEventParam, sizeof(stEventParam));
#endif

            int nValue;
            bool bFind = false;
            unsigned int u32ChnParamBit = 0;
            std::map<int, int> mapMutualFunc, mapMutualParam;
            httpoptlog::WebEventOptLog optlog(NET_CLT_MDSET, atoi(user_name.c_str()), remoteip);

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                SET_BIT_UNINT(&u32ChnParamBit, ch);

                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        if (isChannelPage)
                        {
                            
                            if (rep.FindMember(ndMotionSwitch, nValue, &objChannel))
                            {
                                stMotionParam[ch].MotionSwitch = (RS_U8)nValue;
                            }                            

                            if (rep.FindMember(ndSensitivity, nValue, &objChannel))
                            {
                                stMotionParam[ch].Sensitivity = (RS_U8)(8 - nValue);
                            }

#ifdef _SUPPORT_INT_V3_
                            if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_SMD))
                            {
                                if (rep.FindMember(ndSMDswitch, nValue, &objChannel))
                                {
                                    stMotionParam[ch].SMDswitch = (RS_U8)nValue;
                                }

                                if (rep.FindMember(ndtargettype, nValue, &objChannel))
                                {
                                    if (nValue == 0)
                                    {
                                        stMotionParam[ch].SMDswitch = 0;
                                        CLR_BIT_BYTE(&stMotionParam[ch].TargetType, 0);
                                        CLR_BIT_BYTE(&stMotionParam[ch].TargetType, 1);
                                    }
                                    else if (nValue == 1)
                                    {
                                        stMotionParam[ch].SMDswitch = 1;
                                        SET_BIT_BYTE(&stMotionParam[ch].TargetType, 0);
                                        CLR_BIT_BYTE(&stMotionParam[ch].TargetType, 1);
                                    }
                                    else if (nValue == 2)
                                    {
                                        stMotionParam[ch].SMDswitch = 1;
                                        CLR_BIT_BYTE(&stMotionParam[ch].TargetType, 0);
                                        SET_BIT_BYTE(&stMotionParam[ch].TargetType, 1);
                                    }
                                    else
                                    {
                                        stMotionParam[ch].SMDswitch = 1;
                                        SET_BIT_BYTE(&stMotionParam[ch].TargetType, 0);
                                        SET_BIT_BYTE(&stMotionParam[ch].TargetType, 1);
                                    }
                                }
                            }
#endif

                            list<int> lstRegionSetting;
                            if (rep.FindMember(ndRegionSetting, ndRegionSettingItem, lstRegionSetting, &objChannel))
                            {
                                int j = 0;

                                for (BOOST_AUTO(ptr, lstRegionSetting.begin()); ptr != lstRegionSetting.end(); ptr++)
                                {
                                    if (1 == (*ptr))
                                    {
                                        SET_BIT(&stMotionParam[ch].RegionSetting[j / 8], (j % 8));
                                    }
                                    else
                                    {
                                        CLR_BIT(&stMotionParam[ch].RegionSetting[j / 8], (j % 8));
                                    }

                                    j++;
                                }
                            }

                            if (isAllPage)
                            {
                                if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                                {
#ifdef _SUPPORT_THERMAL_ 
                                    if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                                    if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                                    {
                                        if (rep.FindMember(ndFloodlightLinkage, nValue, &objChannel))
                                        {
                                            if (nValue)
                                            {
                                                SET_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_MD);
                                            }
                                            else
                                            {
                                                CLR_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_MD);
                                            }
                                        }
                                    }
                                }

                                if (pstFuncSwitch->RedBlueLightEnable)
                                {
                                    if (rep.FindMember(ndEnforcerLightLinkage, nValue, &objChannel))
                                    {
                                        if (nValue)
                                        {
                                            SET_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_MD);
                                        }
                                        else
                                        {
                                            CLR_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_MD);
                                        }
                                    }
                                }

                                if (pstFuncSwitch->AudioAlarmFlag && rep.FindMember(ndSirenLinkage, nValue, &objChannel))
                                {
                                    if (nValue)
                                    {
                                        SET_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_MD);
                                    }
                                    else
                                    {
                                        CLR_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_MD);
                                    }
                                }
                            }

                            if(isnewsche)
                            {
                                const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind, &objChannel);
                                unsigned int as32Type;
                                std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                                IpcSysJsonPara::schedule_group_data tmp_data(0,0,0,0);
                                u8Schedule.clear();
                                if(bFind && jvScheduleListArr.IsArray())
                                {
                                    for(unsigned int i = 0; i < jvScheduleListArr.Size(); i++)
                                    {
                                        const hl::json::Value &jvScheduleListItemObj = jvScheduleListArr[i];
                                        if(rep.FindMember(ndScheduleListItemEnable, nValue, &jvScheduleListItemObj))
                                        {
                                            tmp_data._enable = nValue;
                                        }

                                        std::list<int> lstWeekday;
                                        lstWeekday.clear();
                                        if(rep.FindMember(ndWeekday, ndWeekdayItems, lstWeekday, &jvScheduleListItemObj))
                                        {
                                            tmp_data._weekday = 0;
                                            for(std::list<int>::iterator it = lstWeekday.begin(); it != lstWeekday.end(); ++it)
                                            {
                                                SET_BIT_UNINT(&tmp_data._weekday, *it);
                                            }
                                        }

                                        if(rep.FindMember(ndStartTime, nValue, &jvScheduleListItemObj))
                                        {
                                            tmp_data._start_time = nValue;
                                        }

                                        if(rep.FindMember(ndEndTime, nValue, &jvScheduleListItemObj))
                                        {
                                            tmp_data._end_time = nValue;
                                        }
                                        u8Schedule.push_back(tmp_data);
                                    }
                                    
                                    pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FUN_MOTION, u8Schedule, ch);
                                }
                            }
                            

                        }
                        else if (isAlarmlPage)
                        {
                            if (pstFuncSwitch->RecToFileEnable)
                            {
                                if (rep.FindMember(ndRecordDelayTime, nValue, &objChannel))
                                {
                                    stMotionParam[ch].RecordDelayTime = (RS_U8)nValue;
                                }

#if (MAX_CHN_NUM > 1)
                                std::list<int> lstRecordChannel;
                                if (rep.FindMember(ndRecordChannel, ndRecordChannelItem, lstRecordChannel, &objChannel))
                                {
                                    stMotionParam[ch].RecordSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstRecordChannel.begin()); ptr != lstRecordChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionParam[ch].RecordSwitch, *ptr);
                                    }
                                }
#else
                                if (rep.FindMember(ndRecordSwitch, nValue, &objChannel))
                                {
                                    stMotionParam[ch].RecordSwitch = nValue;
                                }
#endif
                            }

                            if (pstFuncSwitch->u8IOAlarmOutNum)
                            {
                                if (rep.FindMember(ndAlarmOutTime, nValue, &objChannel))
                                {
                                    stMotionParam[ch].AlarmOutTime = nValue;
                                }

                                list<int> lstAlarmOutManage;
                                if (rep.FindMember(ndAlarmOutManage, ndAlarmChnItem, lstAlarmOutManage, &objChannel))
                                {
                                    stMotionParam[ch].AlarmOutManager = 0;
                                    for (BOOST_AUTO(ptr, lstAlarmOutManage.begin()); ptr != lstAlarmOutManage.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionParam[ch].AlarmOutManager, *ptr);
                                    }
                                }
                            }

                            if (pstFuncSwitch->EmailEnable && rep.FindMember(ndEmailLink, nValue, &objChannel))
                            {
                                stMotionParam[ch].EmailLink = nValue;
                            }

                            if (pstFuncSwitch->DropBoxEnable)
                            {
#if (MAX_CHN_NUM > 1)
                                std::list<int> lstCloudPicChannel;
                                if (rep.FindMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, lstCloudPicChannel, &objChannel))
                                {
                                    stMotionParam[ch].CloudSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstCloudPicChannel.begin()); ptr != lstCloudPicChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionParam[ch].CloudSwitch, *ptr);
                                    }
                                }
#else
                                if (rep.FindMember(ndCloudPicSwitch, nValue, &objChannel))
                                {
                                    stMotionParam[ch].CloudSwitch = nValue;
                                }
#endif
                            }

                            if (pstFuncSwitch->FtpEnable)
                            {
#if (MAX_CHN_NUM > 1)
                                std::list<int> lstFtpUploadChannel;
                                if (rep.FindMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, lstFtpUploadChannel, &objChannel))
                                {
                                    stMotionParam[ch].FtpUploadSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstFtpUploadChannel.begin()); ptr != lstFtpUploadChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionParam[ch].FtpUploadSwitch, *ptr);
                                    }
                                }
#else
                                if (rep.FindMember(ndEnFtpPicUpload, nValue, &objChannel))
                                {
                                    stMotionParam[ch].FtpUploadSwitch = nValue;
                                }
#endif
                            }

#ifdef _SUPPORT_VIDEO_UPLOAD_
                            if (pstFuncSwitch->RecToFileEnable && pstFuncSwitch->DropBoxEnable)
                            {
#if (MAX_CHN_NUM > 1)
                                std::list<int> lstCloudVdChannel;
                                if (rep.FindMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, lstCloudVdChannel, &objChannel))
                                {
                                    stMotionParam[ch].CloudVdSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstCloudVdChannel.begin()); ptr != lstCloudVdChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionParam[ch].CloudVdSwitch, *ptr);
                                    }
                                }
#else
                                if (rep.FindMember(ndCloudVdSwitch, nValue, &objChannel))
                                {
                                    stMotionParam[ch].CloudVdSwitch = (RS_U8)nValue;
                                }
#endif
                            }

                            if (pstFuncSwitch->FtpEnable)
                            {
#if (MAX_CHN_NUM > 1)
                                std::list<int> lstFtpVdUploadChannel;
                                if (rep.FindMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, lstFtpVdUploadChannel, &objChannel))
                                {
                                    stMotionParam[ch].FtpVdUploadSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstFtpVdUploadChannel.begin()); ptr != lstFtpVdUploadChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionParam[ch].FtpVdUploadSwitch, *ptr);
                                    }
                                }
#else
                                if (rep.FindMember(ndFtpVdSwitch, nValue, &objChannel))
                                {
                                    stMotionParam[ch].FtpVdUploadSwitch = (RS_U8)nValue;
                                }
#endif
                            }
#endif

                            if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                            {
                                mapType.erase(IpcSysJsonPara::JST_FLT_MOTION); 

#ifdef _SUPPORT_THERMAL_ 
                                if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                                if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                                {
                                    mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_MOTION, "FloodLight"));

                                    if (rep.FindMember(ndFloodlightLinkage, nValue, &objChannel))
                                    {
                                        if (nValue)
                                        {
                                            SET_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_MD);
                                        }
                                        else
                                        {
                                            CLR_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_MD);
                                        }
                                    }
                                }
                            }

                            if (pstFuncSwitch->RedBlueLightEnable)
                            {
                                mapType.erase(IpcSysJsonPara::JST_EFT_MOTION); 

                                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_MOTION, "EnforcerLight"));

                                if (rep.FindMember(ndEnforcerLightLinkage, nValue, &objChannel))
                                {
                                    if (nValue)
                                    {
                                        SET_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_MD);
                                    }
                                    else
                                    {
                                        CLR_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_MD);
                                    }
                                }
                            }

                            if (pstFuncSwitch->AudioAlarmFlag && rep.FindMember(ndSirenLinkage, nValue, &objChannel))
                            {
                                if (nValue)
                                {
                                    SET_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_MD);
                                }
                                else
                                {
                                    CLR_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_MD);
                                }
                            }

#ifdef _SUPPORT_EVENTPUSH_
                            if (rep.FindMember(ndHttpListening, nValue, &objChannel))
                            {
                                stEventParam[ch].LinkagePushSwitch[0] = (RS_U8)nValue;
                            }
#endif

                            if(!isnewsche)
							{
								 initScheduleType(mapType, ndType);
	                            const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);
	                            if (bFind && categoryArray.IsArray())
	                            {
	                                for (unsigned int k = 0; k < categoryArray.Size(); k++)
	                                {
	                                    const hl::json::Value &objCategory = categoryArray[k];

	                                    int as32Type = 0;
	                                    if (rep.FindMember(ndType, nValue, &objCategory))
	                                    {
	                                        as32Type = nValue;
	                                    }

	                                    unsigned char u8Schedule[8][48]{};

	                                    const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objCategory);
	                                    if (bFind && weekArray.IsArray() && (weekArray.Size() == 7))
	                                    {
	                                        for (unsigned int w = 0; w < weekArray.Size(); w++)
	                                        {
	                                            const hl::json::Value &objDay = weekArray[w];

	                                            int as32DayIndex = 0;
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
	                                    }

	                                    pIpcJParmManage().SetScheduleParameter(as32Type, u8Schedule, ch);
	                                }
	                            }
							}
                           
                        }
                    }
                }

#ifdef _SUPPORT_INT_V3_
                if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_SMD))
                {
                    if ((stMotionParam[ch].SMDswitch != 0) && (stMotionParam[ch].MotionSwitch != 0))
                    {
#ifdef _SDK_SC338Q_64M_
                        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
                        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
                        const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
                        GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
                        const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
                        GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
                        if (pstMainStream[ch].UseVideoTypePlus || pstSubStream[ch].UseVideoTypePlus || pstMobileStream[ch].UseVideoTypePlus)
                        {
                            mapMutualParam[ch] |= (1 << 30);
                        }
#endif

                        std::map<int, int> funOn = CIntelligent::Instance()->CheckMutualType(ch, E_INT_CONTROL_SMD);
                        for (auto iter = funOn.begin(); iter != funOn.end(); iter++)
                        {
                            mapMutualFunc[iter->first] |= iter->second;
                        }
                    }
                }
#endif
                if(CIntelligent::Instance()->NeedHandleIntFps(ch))
                {
                    CIntelligent::Instance()->HandleIntFps(ch);
                }
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }

            
            if (mapMutualFunc.size())
            {
                CIntelligent::Instance()->CloseMutualAi(E_INT_CONTROL_SMD);
                //return rep.SetRespondForMutualFunc(ndChannel, 0, "Illegal Operation, aganist the intelligent mutual exclusion !", "part_failed", "illegal_operation", mapMutualFunc, true, 400);
            }
            if (mapMutualParam.size())
            {
                return rep.SetRespondForMutualFunc(ndChannel, 0, "Illegal Operation, aganist the intelligent mutual exclusion !", "part_failed", "illegal_operation", mapMutualParam, false, 400);
            }

            if (memcmp(stDeterrenceParam, stDeterrenceParamBp, sizeof(stDeterrenceParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam, u32ChnParamBit, true);
            }

            if (memcmp(stMotionParam, stMotionParamBp, sizeof(stMotionParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParamBp, stMotionParam, u32ChnParamBit);
            }

#ifdef _SUPPORT_EVENTPUSH_
            if (memcmp(stEventParam, stEventParamBp, sizeof(stEventParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam, u32ChnParamBit, false);

                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    if (stMotionParamBp[s32Chn].MotionSwitch != stMotionParam[s32Chn].MotionSwitch)
                    {
                        AlarmeventPush::Instance()->statusChangeFlag = true;
                        break;
                    }
                }
            }
#endif

             
            if (u32ChnParamBit)
            {
                if ((pstFuncSwitch->FloodLightFlag) ||
                    (pstFuncSwitch->RedBlueLightEnable) ||
                    (pstFuncSwitch->AudioAlarmFlag))
                {
                    LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_MOTION_E);
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeMotionAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Motion);
    }

    void action_getMotionAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Motion);
    }

    void action_setMotionAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Motion);
    }

#ifdef _SUPPORT_EVENTPUSH_
    void action_EventPushConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
            return;

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        string Transfer;

        ApiObjectNode ndParams("params");
        ApiRangeNode<string> ndName("name", 0, 127);
        ApiObjectNode ndTable("table");
        ApiRangeNode<string> ndUserName("username", 0, 63);
        ApiRangeNode<string> ndPassWord("password", 0, 63);
        ApiNode<bool> ndPasswordEmpty("password_empty");
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<string> ndAddr("addr", 0, 31);
        ApiFixedNode<string, 1> ndAddrDemo("addr_demo", list_of("192.168.1.168 or example.com"), false, 0);
        ApiRangeNode<int> ndPort("port", 1, 65535);
        ApiRangeNode<string> ndUrl("url", 0, 63);
        ApiNode<bool> ndEnable("enable");
        ApiNode<bool> ndAlarmPrecise("alarm_precise");
        ApiFixedNode<string, 3> ndPushWay("push_way", list_of("HTTPS"), list_of(2));
        ApiFixedNode<string, 2> ndMethod("method", list_of("GET")("POST"), false, 0);
        ApiRangeNode<string> ndLimitCharacter("limit_character", 0, 8);
        ApiFixedNode<string, 3> ndUDPMethod("udp_method", list_of("Unicast")("Multicast")("Broadcast"), false, 0);
        ApiFixedNode<string, 4> ndKeepAliveInterval("keep_alive_interval", list_of("0")("1")("5")("10"), list_of(0)(60)(300)(600));
        ApiRangeNode<string> ndUdpAddr("udp_addr", 0, 32);
        ApiRangeNode<int> ndUdpPort("udp_port", 1, 65535);

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndMethod, NULL, "", "", AutoReply::MODE_R);

            hl::json::Value &paramsObj = rep.AddMemberRange(ndParams);
            rep.AddItemsMemberRange(ndName, &paramsObj);
            hl::json::Value &tableItem = rep.AddItemsMemberRange(ndTable, &paramsObj);
            rep.AddItemsMemberRange(ndPushWay, &tableItem);
            rep.AddItemsMemberRange(ndUserName, &tableItem);
            rep.AddItemsMemberRange(ndPassWord, &tableItem);
            rep.AddItemsMemberRange(ndPasswordEmpty, &tableItem);
            rep.AddItemsMemberRange(ndAddr, &tableItem);
            rep.AddItemsMemberRange(ndAddrDemo, &tableItem);
            rep.AddItemsMemberRange(ndPasswordEmpty, &tableItem);
            rep.AddItemsMemberRange(ndPort, &tableItem);
            rep.AddItemsMemberRange(ndUrl, &tableItem);
            rep.AddItemsMemberRange(ndEnable, &tableItem);
            rep.AddItemsMemberRange(ndAlarmPrecise, &tableItem);
            rep.AddItemsMemberRange(ndMethod, &tableItem);
            rep.AddItemsMemberRange(ndKeepAliveInterval, &tableItem);
            rep.AddItemsMemberRange(ndUDPMethod, &tableItem);
            rep.AddItemsMemberRange(ndUdpAddr, &tableItem);
            rep.AddItemsMemberRange(ndUdpPort, &tableItem);
            rapidjson::Value arrLimitCharacter(rapidjson::kArrayType);
            std::vector<std::string> LimitCharacterString;
            LimitCharacterString.push_back("?");
            LimitCharacterString.push_back("&");
            LimitCharacterString.push_back(" ");
            for (int i = 0; i < LimitCharacterString.size(); i++)
            {
                hl::json::Value tmpstring;
                tmpstring.SetString(LimitCharacterString[i], rep.GetDoc().GetAllocator());
                arrLimitCharacter.PushBack(tmpstring, rep.GetDoc().GetAllocator());
            }
            rep.AddMember(ndLimitCharacter, arrLimitCharacter);
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::EventMotionParam_t *pstEventParam = NULL;
            GetStructPtrM(pstEventParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
            hl::json::Value paramsObj(hl::json::kObjectType);
            Transfer = pstEventParam->name;
            rep.AddMember(ndName, Transfer, &paramsObj);
            hl::json::Value tableObj(hl::json::kObjectType);
            Transfer = pstEventParam->UserName;
            rep.AddMember(ndUserName, Transfer, &tableObj);
            Transfer = "";
            rep.AddMember(ndPassWord, Transfer, &tableObj);
            rep.AddMember(ndPasswordEmpty, strlen(pstEventParam->password) ? false : true, &tableObj);
            Transfer = pstEventParam->addr;
            rep.AddMember(ndAddr, Transfer, &tableObj);
            if (0 != strlen(pstEventParam->password))
            {
                rep.AddMember(ndPasswordEmpty, false, &tableObj);
            }
            else
            {
                rep.AddMember(ndPasswordEmpty, true, &tableObj);
            }
            rep.AddMember(ndPort, pstEventParam->port, &tableObj);
            Transfer = pstEventParam->url;
            rep.AddMember(ndUrl, Transfer, &tableObj);
            rep.AddMember(ndEnable, pstEventParam->EventEnable, &tableObj);
            rep.AddMember(ndAlarmPrecise, pstEventParam->AlarmPrecise, &tableObj);
            rep.AddMember(ndMethod, pstEventParam->Method, &tableObj);
            rep.AddMember(ndKeepAliveInterval, pstEventParam->keepAliveInterval, &tableObj);
            rep.AddMember(ndPushWay, pstEventParam->pushWay, &tableObj);
            rep.AddMember(ndUDPMethod, pstEventParam->udpMethod, &tableObj);
            if (pstEventParam->udpMethod == 1) // Multicast
            {
                Transfer = pstEventParam->MulticastAddr;
            }
            else if (pstEventParam->udpMethod == 2) // Broadcast
            {
                Transfer = MULTICASTADDR;
            }
            else
            {
                Transfer = pstEventParam->addr;
            }
            rep.AddMember(ndUdpAddr, Transfer, &tableObj);
            rep.AddMember(ndUdpPort, pstEventParam->udp_port, &tableObj);

            rep.AddMember(ndTable, tableObj, &paramsObj);
            rep.AddMember(ndParams, paramsObj);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::EventMotionParam_t stEventParam[MAX_CHN_NUM], stEventParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam);

            rs_memcpy_s(stEventParamBp, sizeof(stEventParamBp), stEventParam, sizeof(stEventParam));
            httpoptlog::WebEventOptLog optlog(NET_CLT_EVENTPUSHSET, atoi(user_name.c_str()), remoteip);
            int nValue;
            bool bFind = false;
            const hl::json::Value &objparams = rep.FindMember(ndParams, bFind);
            if (bFind && objparams.IsObject())
            {
                if (rep.FindMember(ndName, Transfer, &objparams))
                {
                    if (Transfer.length() < 128)
                    {
                        rs_strcpy_s(stEventParam[0].name, sizeof(stEventParam[0].name), Transfer.c_str());
                    }
                    else
                    {
                        Transfer = "< " + (ndName.ObjName() + " out of range >,");
                        rep.AddInValidMember(Transfer);
                    }
                }

                const hl::json::Value &objTable = rep.FindMember(ndTable, bFind, &objparams);
                if (bFind && objTable.IsObject())
                {
                    if (rep.FindMember(ndUserName, Transfer, &objTable))
                    {
                        if (Transfer.length() < 64)
                        {
                            rs_strcpy_s(stEventParam[0].UserName, sizeof(stEventParam[0].UserName), Transfer.c_str());
                        }
                        else
                        {
                            Transfer = "< " + (ndUserName.ObjName() + " out of range >,");
                            rep.AddInValidMember(Transfer);
                        }
                    }

                    const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind, &objTable);
                    if (bFind && objInfo.IsObject())
                    {
                        string peer_key;
                        if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                            rep.FindMember(ndPeerKey, peer_key, &objInfo))
                        {
                            string out;
                            if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                            {
                                rs_strcpy_s(stEventParam[0].password, sizeof(stEventParam[0].password), out.c_str());
                            }
                            else
                            {
                                Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                                rep.AddInValidMember(Transfer);
                            }
                        }
                    }
                    else
                    {
                        rs_memset_s(stEventParam[0].password, sizeof(stEventParam[0].password), 0, sizeof(stEventParam[0].password));
                    }

                    if (rep.FindMember(ndAddr, Transfer, &objTable))
                    {
                        if (Transfer.length() < 32)
                        {
                            rs_strcpy_s(stEventParam[0].addr, sizeof(stEventParam[0].addr), Transfer.c_str());
                        }
                        else
                        {
                            Transfer = "< " + (ndAddr.ObjName() + " out of range >,");
                            rep.AddInValidMember(Transfer);
                        }
                    }

                    if (rep.FindMember(ndPort, nValue, &objTable))
                    {
                        stEventParam[0].port = nValue;
                    }

                    if (rep.FindMember(ndUrl, Transfer, &objTable))
                    {
                        if (Transfer.length() < 64)
                        {
                            rs_strcpy_s(stEventParam[0].url, sizeof(stEventParam[0].url), Transfer.c_str());
                        }
                        else
                        {
                            Transfer = "< " + (ndUrl.ObjName() + " out of range >,");
                            rep.AddInValidMember(Transfer);
                        }
                    }

                    if (rep.FindMember(ndEnable, nValue, &objTable))
                        stEventParam[0].EventEnable = nValue;
                    if (rep.FindMember(ndAlarmPrecise, nValue, &objTable))
                        stEventParam[0].AlarmPrecise = nValue;
                    if (rep.FindMember(ndMethod, nValue, &objTable))
                        stEventParam[0].Method = nValue;
                    if (rep.FindMember(ndKeepAliveInterval, nValue, &objTable))
                        stEventParam[0].keepAliveInterval = nValue;
                    if (rep.FindMember(ndPushWay, nValue, &objTable))
                        stEventParam[0].pushWay = nValue;
                    if (rep.FindMember(ndUDPMethod, nValue, &objTable))
                        stEventParam[0].udpMethod = nValue;

                    if (rep.FindMember(ndUdpAddr, Transfer, &objTable))
                    {
                        if (Transfer.length() < 32)
                        {
                            if (stEventParam[0].udpMethod == 0 && stEventParam[0].pushWay == 1)
                            {
                                rs_strcpy_s(stEventParam[0].addr, sizeof(stEventParam[0].addr), Transfer.c_str());
                            }
                            else if (stEventParam[0].udpMethod == 1) // Multicast
                            {
                                rs_strcpy_s(stEventParam[0].MulticastAddr, sizeof(stEventParam[0].MulticastAddr), Transfer.c_str());
                            }
                        }
                        else
                        {
                            Transfer = "< " + (ndUdpAddr.ObjName() + " out of range >,");
                            rep.AddInValidMember(Transfer);
                        }
                    }

                    if (rep.FindMember(ndUdpPort, nValue, &objTable))
                        stEventParam[0].udp_port = nValue;
                }
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }
            if (memcmp(stEventParam, stEventParamBp, sizeof(stEventParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParamBp, stEventParam);
            }

            rep.SetRespond(1);
        }
    }

    void action_rangeEventPushConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_EventMotion);
    }

    void action_getEventPushConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_EventMotion);
    }

    void action_setEventPushConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_EventMotion);
    }
#endif

    void action_DisarmConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
            return;

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        ApiNode<bool> ndDisarming("disarming");
        ApiObjectNode ndAction("action");
        ApiNode<bool> ndAlarmOut("alarm_out");
        ApiNode<bool> ndSendEmail("send_email");
        ApiNode<bool> ndEventPush("event_push_prompts");
        ApiNode<bool> ndMobilePush("mobile_push_prompts");
        ApiRangeNode<string> ndScheduleType("schedule_type", 0, 64);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiArrayNode ndDisarmingSchedule("disarming_schedule", 0, 5);
        ApiArrayNode ndWeek("week", 7, 7);
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);

        bool bFind = false;
        int nValue = 0;

        if (ACTION_SET == type)
        {
            DisarmManage::DisarmParam_S stDisarmParam{};
            stDisarmParam.s8Mode = 1;

            if (rep.FindMember(ndDisarming, nValue))
            {
                stDisarmParam.ModeParam.st824NvrDisarm.bEnable = nValue;
            }

            const hl::json::Value &actionObj = rep.FindMember(ndAction, bFind);
            if (bFind && rep.FindMember(ndAlarmOut, nValue, &actionObj))
            {
                stDisarmParam.ModeParam.st824NvrDisarm.bAlarmOut = nValue;
            }

            if (rep.FindMember(ndSendEmail, nValue, &actionObj))
            {
                stDisarmParam.ModeParam.st824NvrDisarm.bEmail = nValue;
            }

            if (rep.FindMember(ndEventPush, nValue, &actionObj))
            {
                stDisarmParam.ModeParam.st824NvrDisarm.bEventPush = nValue;
            }

            if (rep.FindMember(ndMobilePush, nValue, &actionObj))
            {
                stDisarmParam.ModeParam.st824NvrDisarm.bMobilePush = nValue;
            }

            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);
                const hl::json::Value &disarmingScheduleArray = rep.FindMember(ndDisarmingSchedule, bFind, &objChannel);
                
                if (bFind && disarmingScheduleArray.IsArray())
                {
                    for (unsigned int k = 0; k < disarmingScheduleArray.Size(); k++)
                    {
                        const hl::json::Value &objDisarmingSchedule = disarmingScheduleArray[k];

                        string typeString;
                        rep.FindMember(ndScheduleType, typeString, &objDisarmingSchedule);

                        const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objDisarmingSchedule);
                        if (bFind && weekArray.IsArray() && (weekArray.Size() == 7) && (typeString == "Disarming"))
                        {
                            for (unsigned int w = 0; w < weekArray.Size(); w++)
                            {
                                const hl::json::Value &objDay = weekArray[w];
                                int as32DayIndex = 0;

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
                                        stDisarmParam.ModeParam.st824NvrDisarm.s8Schedule[as32DayIndex][as32TimeIndex] = *ptr;
                                        ++as32TimeIndex;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            DisarmManage::Instance()->SetDisarmParam(stDisarmParam);
            rep.SetRespond(1);
        }
    }

    void action_setDisarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Disarm);
    }

    void action_TakeoverLinkageConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
            return;

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);

        ApiNode<bool> ndEnable("enable");
        ApiObjectNode ndLinkageInfo("linkage_info");
        ApiNode<bool> ndLinkageSiren("linkage_siren");
        ApiNode<bool> ndLinkageFloodlight("linkage_floodlight");
        ApiNode<bool> ndLinkageEnforcerlight("linkage_enforcerlight");
        ApiNode<bool> ndLinkageAlarmout("linkage_alarmout");
        ApiNode<bool> ndLinkagePtz("linkage_ptz");
        ApiNode<bool> ndLinkageVoiceprompt("linkage_voiceprompt");
        ApiNode<bool> ndLinkageMobilePush("linkage_mobile_push"); 

        bool bFind = false;
        int nValue = 0;

        if (ACTION_SET == type)
        {
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);
                if (bFind && objChannel.IsObject())
                {
                    DisarmManage::DisarmParam_S stDisarmParam{};
                    stDisarmParam.s8Mode = 2;

                    if (rep.FindMember(ndEnable, nValue, &objChannel))
                    {
                        stDisarmParam.ModeParam.stCloudNvrDisarm.bEnable = nValue;
                    }

                    const hl::json::Value &ndLinkageInfoObj = rep.FindMember(ndLinkageInfo, bFind, &objChannel);
                    if (bFind && rep.FindMember(ndLinkageSiren, nValue, &ndLinkageInfoObj))
                    {
                        stDisarmParam.ModeParam.stCloudNvrDisarm.bSiren = nValue;
                        if(nValue)
						{
                            auto it = ApiSessionManage::instanc()->m_ManualFlag.find("siren");
							if(!it->second)
							    LightSiren_Manager::Instance()->remote_config_siren(false, false);
						}
                    }

                    if (bFind && rep.FindMember(ndLinkageFloodlight, nValue, &ndLinkageInfoObj))
                    {
                        stDisarmParam.ModeParam.stCloudNvrDisarm.bAlarmLight = nValue;
                        auto it = ApiSessionManage::instanc()->m_ManualFlag.find("floodlight");
							if(!it->second)
                            {
                                for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->FloodLightFlag; s32Index++)
                                {
                                    LightSiren_Manager::Instance()->remote_config_floodlight(s32Index, false);
                                }
                            }
                    }

                    if (bFind && rep.FindMember(ndLinkageEnforcerlight, nValue, &ndLinkageInfoObj))
                    {
                        stDisarmParam.ModeParam.stCloudNvrDisarm.bEnforcerLight = nValue;
                        if(nValue)
						{
                            auto it = ApiSessionManage::instanc()->m_ManualFlag.find("enforcerlight");
							if(!it->second)
							    LightSiren_Manager::Instance()->remote_config_enforcerlight(false, false);
						}
                    }

                    if (bFind && rep.FindMember(ndLinkageAlarmout, nValue, &ndLinkageInfoObj))
                    {
                        stDisarmParam.ModeParam.stCloudNvrDisarm.bAlarmOut = nValue;
                        auto it = ApiSessionManage::instanc()->m_ManualFlag.find("IO");
						if(!it->second)
                        {
                            for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
                            {
                                AlarmIO::Instance()->RemoteCtrlOutput(s32Index, false);
                            }
                        }
                    }

                    if (bFind && rep.FindMember(ndLinkageMobilePush, nValue, &ndLinkageInfoObj))
                    {
                        stDisarmParam.ModeParam.stCloudNvrDisarm.bMobilePush = nValue;
                    }

                    CDEBUG(DBG_COLOR_RED, "Set NVR Disarming!!!!");
                    DisarmManage::Instance()->SetDisarmParam(stDisarmParam);
                }
            }
        }
        else
        {
            rep.SetRespond(0);
        }

        rep.SetRespond(1);
    }

    void action_setLinkageConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
	{
		postWebEvent(info, handle, ACTION_SET, AST_LinkageSet);
	}

    void action_triggerAlarmLinkage(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        int nValue;
        bool bFind = false;
        string Transfer;

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, 1);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, 1);

        ApiNode<bool> ndTriggerSiren("trigger_siren");
        ApiNode<bool> ndTriggerFloodlight("trigger_floodlight");
        ApiNode<bool> ndTriggerEnforcerlight("trigger_enforcerlight");
        ApiNode<bool> ndTriggerAlarmout("trigger_alarmout");
        ApiNode<bool> ndTriggerPtz("trigger_ptz");

        const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
        if (bFind && objChannelInfo.IsObject())
        {
            const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);
            if (bFind && objChannel.IsObject())
            {
                
                if (rep.FindMember(ndTriggerSiren, nValue, &objChannel) &&
                    nValue && DisarmManage::Instance()->CheckSiren())
                {
                    LightSiren_Manager::Instance()->remote_config_siren(nValue, false);
                }

                if (rep.FindMember(ndTriggerFloodlight, nValue, &objChannel) &&
                    nValue && DisarmManage::Instance()->CheckAlarmLight())
                {
                    LightSiren_Manager::Instance()->remote_config_floodlight(nValue, false);
                }

                if (rep.FindMember(ndTriggerEnforcerlight, nValue, &objChannel) &&
                    nValue && DisarmManage::Instance()->CheckEnforcerLight())
                {
                    LightSiren_Manager::Instance()->remote_config_enforcerlight(nValue, false);
                }

                if (rep.FindMember(ndTriggerAlarmout, nValue, &objChannel) && nValue)
                {
                    for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
                    {
                        if (DisarmManage::Instance()->CheckAlarmOut(s32Index))
                        {
                            AlarmIO::Instance()->RemoteCtrlOutput(s32Index, true, 0);
                        }
                    }
                }
            }

            rep.SetRespond(1);
        }
        else
        {
            rep.SetRespond(0);
        }
    }

    void action_floodLightConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,const std::string& sid, ACTION_TYPE type)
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

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfoItem("");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiFixedNode<string, 3> ndStatus("status", list_of("Offline")("Online")("Nonsupport"), false, 0);
        ApiNode<bool> ndFloodLightSwitch("flood_light_switch");
        ApiNode<bool> ndFloodLightDisable("flood_light_disable");
        ApiFixedNode<string, 2> ndFloodLightMode("flood_light_mode", list_of("Warninglight")("Strobe"), false, 0); 
        ApiRangeNode<int> ndFloodLightValue("flood_light_value", 1, 100);
        ApiRangeNode<int> ndBrightTime("bright_time", 5, 180);
        ApiFixedNode<string, 3> ndStrobeFrequency("strobe_frequency", list_of("Low")("Middle")("High"), false, 0); 
        ApiNode<bool> ndColorImageCtrl("color_image_ctrl");                                                        
        ApiFixedNode<int, 8> ndSensitivity("sensitivity", list_of(8)(7)(6)(5)(4)(3)(2)(1), list_of(8)(7)(6)(5)(4)(3)(2)(1));

        ApiNode<bool> ndSirenSwitch("siren_switch");
        ApiFixedNode<string, 4> ndSirenAudio("siren_audio", list_of("Siren")("Audio 1")("Audio 2")("Audio 3"), false, 0);

        ApiRangeNode<int> ndSirenValue("siren_value", 1, 10); 
        ApiRangeNode<int> ndSirenTime("siren_time", 5, 180);

        ApiRangeNode<int> ndMbcol("mbcol", 1, 44); 
        ApiRangeNode<int> ndMbrow("mbrow", 1, 36);
        ApiArrayNode ndRegionSetting("region_setting", 0, 200 * 8); 
        ApiRangeNode<int> ndItem("", 0, 1);

        ApiNode<bool> ndEnforcerLightSwitch("enforcer_light_switch");
        ApiRangeNode<int> ndEnforcerBrightTime("enforcer_bright_time", 5, 180);
        ApiNode<bool> ndEnforcerLightDisable("warning_light_disable");
        ApiObjectNode ndButtonControl("button_control"); 
        ApiNode<bool> ndSaveButton("save_visible");
        ApiNode<bool> ndDefalutButton("default_visible");
        ApiObjectNode ndParamVideo("param_video"); 
        ApiNode<bool> ndParamVideoShow("show");
        ApiNode<bool> ndParamVideoDisable("disable");

        bool isnewsche = pSessionManage()->getSessionScheType(sid); 
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiObjectNode ndScheduleListItems("");
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24*60-1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24*60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);
        ApiRangeNode<int> ndInterval("interval_time", 0, 300); 

        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        if (type == ACTION_RANGE)
        {
            
            rep.AddMember(ndMaxChannel, 1);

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

#ifndef __PLATFORM_AX620__
            if (pstFuncSwitch->FloodLightFlag)
            {
                rep.AddItemsMemberRange(ndFloodLightSwitch, &channelItem);
                rep.AddItemsMemberRange(ndFloodLightMode, &channelItem);
                if (pstFuncSwitch->SupportFullColorMode == RS_FALSE)
                {
                    ndFloodLightValue.SetDefaultValue(50);
                    rep.AddItemsMemberRange(ndFloodLightValue, &channelItem, "", "", AutoReply::MODE_R, true, true);
                }
                rep.AddItemsMemberRange(ndStrobeFrequency, &channelItem);
                ndBrightTime.SetDefaultValue(60);
                rep.AddItemsMemberRange(ndBrightTime, &channelItem, "", "", AutoReply::MODE_R, true, true);

                hl::json::Value &paramVideoItem = rep.AddItemsMemberRange(ndParamVideo, &channelItem);
                rep.AddItemsMemberRange(ndParamVideoShow, &paramVideoItem);
                rep.AddItemsMemberRange(ndParamVideoDisable, &paramVideoItem);
            }
#endif

            if (pstFuncSwitch->RedBlueLightEnable)
            {
                rep.AddItemsMemberRange(ndEnforcerLightSwitch, &channelItem);
                ndEnforcerBrightTime.SetDefaultValue(60);
                rep.AddItemsMemberRange(ndEnforcerBrightTime, &channelItem, "", "", AutoReply::MODE_R, true, true);
                rep.AddItemsMemberRange(ndEnforcerLightDisable, &channelItem);
            }

            if (pstFuncSwitch->SupportFullColorMode)
            {
                rep.AddItemsMemberRange(ndFloodLightDisable, &channelItem);
            }

            hl::json::Value objbtncontrol(hl::json::kObjectType);
            rep.AddMember(ndSaveButton, true, &objbtncontrol);
            rep.AddMember(ndDefalutButton, false, &objbtncontrol);

            if (channelItem != NULL && channelItem.HasMember("items"))
            {
                hl::json::Value &items = channelItem["items"];
                rep.AddMember(ndButtonControl, objbtncontrol, &items);
            }

            if(isnewsche)
            {     
                hl::json::Value &jvScheduleList = rep.AddItemsMemberRange(ndScheduleList, &channelItem);
                hl::json::Value &jvScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &jvScheduleList);
                rep.AddMemberRange(ndScheduleListItemEnable, &jvScheduleListItems);
                rep.AddMemberRange(ndStartTime, &jvScheduleListItems);
                rep.AddMemberRange(ndEndTime, &jvScheduleListItems);
                hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &jvScheduleListItems);
                rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);    
            }

			#if defined(__PLATFORM_NT9856X__)
			rep.AddItemsMemberRange(ndInterval, &channelItem);
			#endif

        }
        else if (type == ACTION_GET)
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

            
            const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
            GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
            const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
            GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);
            const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
            GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);

            hl::json::Value objChannel(hl::json::kObjectType);

            if (pstFuncSwitch->RedBlueLightEnable)
            {
                rep.AddMember(ndEnforcerLightSwitch, pstFloodLightParam->EnforcerLightSwitch, &objChannel);
                rep.AddMember(ndEnforcerBrightTime, pstFloodLightParam->EnforcerBrightTime, &objChannel);
            }

            if (pstFuncSwitch->SupportFullColorMode)
            {
#ifdef _SUPPORT_THERMAL_ 
                if (pCamera->ImageSetting == 0 || pCamera->ImageSetting == 3)
                {
                    rep.AddMember(ndFloodLightDisable, true, &objChannel);
                }
                else
                {
                    rep.AddMember(ndFloodLightDisable, false, &objChannel);
                }


                 rep.AddMember(ndEnforcerLightDisable, false, &objChannel);
#else
                bool bFloodLightDisable = false, bEnforcerLightDisable = false;
                int FloodLightNum = 0, EnforcerLightNum = 0;
                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
					if (pCamera[s32Chn].ImageSetting == 0 || pCamera[s32Chn].ImageSetting == 3)
                    {
                        FloodLightNum++;
                    }
                }

				if(FloodLightNum == MAX_CHN_NUM)
				{
					bFloodLightDisable = true;
				}

                rep.AddMember(ndFloodLightDisable, bFloodLightDisable, &objChannel);
                rep.AddMember(ndEnforcerLightDisable, bEnforcerLightDisable, &objChannel);
#endif
            }

#ifndef __PLATFORM_AX620__
            if (pstFuncSwitch->FloodLightFlag)
            {
                rep.AddMember(ndFloodLightValue, pstPreviewCtrl->FloodLightValue, &objChannel);
                rep.AddMember(ndFloodLightSwitch, pstFloodLightParam->FloodLightSwitch, &objChannel);
                rep.AddMember(ndBrightTime, pstFloodLightParam->BrightTime, &objChannel);
                rep.AddMember(ndFloodLightMode, pstFloodLightParam->FloodLightMode, &objChannel);
                rep.AddMember(ndStrobeFrequency, pstFloodLightParam->StrobeFrequency, &objChannel);
            }
#endif

            hl::json::Value objParamVideo(hl::json::kObjectType);
            rep.AddMember(ndParamVideoShow, 0, &objParamVideo);
            rep.AddMember(ndParamVideoDisable, 1, &objParamVideo);
            rep.AddMember(ndParamVideo, objParamVideo, &objChannel);         

            if(isnewsche)
            {
                unsigned int jschtype;
                std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                u8Schedule.clear();
                pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_DETERRENCE, u8Schedule, 0);

                hl::json::Value jvScheduleListArr(hl::json::kArrayType);
                {
                    for(std::vector<IpcSysJsonPara::schedule_group_data>::iterator it = u8Schedule.begin(); it != u8Schedule.end(); ++it)
                    {
                        hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
                        rep.AddMember(ndScheduleListItemEnable, it->_enable, &jvScheduleListItemObj);

                        hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                        for(int d = 0; d < 7; d++)
                        {
                            if(CHK_BIT_UNINT(&it->_weekday, d))
                            {
                                rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                            }
                        }
                        rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                        rep.AddMember(ndStartTime, it->_start_time, &jvScheduleListItemObj);
                        rep.AddMember(ndEndTime, it->_end_time, &jvScheduleListItemObj);
                        rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
					}
                    	rep.AddMember(ndScheduleList, jvScheduleListArr, &objChannel);
                }
				
            }
			#if defined(__PLATFORM_NT9856X__)
			rep.AddMember(ndInterval, pstFloodLightParam->DeterrenceInterval, &objChannel);
			#endif
            rep.AddMember(vcNdChannel[0], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::FloodLightParam_t stFloodLightParam[MAX_CHN_NUM], stFloodLightParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);
            rs_memcpy_s(stFloodLightParamBp, sizeof(stFloodLightParam), stFloodLightParam, sizeof(stFloodLightParam));

            IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
            rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrl), stPreviewCtrl, sizeof(stPreviewCtrl));

            int nValue;
            bool bFind = false;
            httpoptlog::WebEventOptLog optlog(NET_CLT_DETERRENCE, atoi(user_name.c_str()), remoteip);
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);
                if (bFind && objChannel.IsObject())
                {
#ifndef __PLATFORM_AX620__
                    if (pstFuncSwitch->FloodLightFlag)
                    {
                        if (rep.FindMember(ndFloodLightSwitch, nValue, &objChannel))
                        {
                            stFloodLightParam[0].FloodLightSwitch = nValue;
                        }

                        if (rep.FindMember(ndBrightTime, nValue, &objChannel))
                        {
                            stFloodLightParam[0].BrightTime = nValue;
                        }

                        if (rep.FindMember(ndFloodLightMode, nValue, &objChannel))
                        {
                            stFloodLightParam[0].FloodLightMode = nValue;
                        }

                        if (rep.FindMember(ndFloodLightValue, nValue, &objChannel))
                        {
                            stPreviewCtrl[0].FloodLightValue = nValue;
                        }

                        if (rep.FindMember(ndStrobeFrequency, nValue, &objChannel))
                        {
                            stFloodLightParam[0].StrobeFrequency = nValue;
                        }
                    }
#endif

                    if (pstFuncSwitch->RedBlueLightEnable)
                    {
                        if (rep.FindMember(ndEnforcerLightSwitch, nValue, &objChannel))
                        {
                            stFloodLightParam[0].EnforcerLightSwitch = nValue;
                        }

                        if (rep.FindMember(ndEnforcerBrightTime, nValue, &objChannel))
                        {
                            stFloodLightParam[0].EnforcerBrightTime = nValue;
                        }
                    }
                }

                if(isnewsche)
                {
                    const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind, &objChannel);
                    unsigned int as32Type;
                    std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule, u8ScheduleBp;
                    IpcSysJsonPara::schedule_group_data tmp_data(0,0,0,0);
                    u8Schedule.clear();
                    if(bFind && jvScheduleListArr.IsArray())
                    {
                        for(unsigned int i = 0; i < jvScheduleListArr.Size(); i++)
                        {
                            const hl::json::Value &jvScheduleListItemObj = jvScheduleListArr[i];
                            if(rep.FindMember(ndScheduleListItemEnable, nValue, &jvScheduleListItemObj))
                            {
                                tmp_data._enable = nValue;
                            }

                            std::list<int> lstWeekday;
                            lstWeekday.clear();
                            if(rep.FindMember(ndWeekday, ndWeekdayItems, lstWeekday, &jvScheduleListItemObj))
                            {
                                tmp_data._weekday = 0;
                                for(std::list<int>::iterator it = lstWeekday.begin(); it != lstWeekday.end(); ++it)
                                {
                                    SET_BIT_UNINT(&tmp_data._weekday, *it);
                                }
                            }

                            if(rep.FindMember(ndStartTime, nValue, &jvScheduleListItemObj))
                            {
                                tmp_data._start_time = nValue;
                            }

                            if(rep.FindMember(ndEndTime, nValue, &jvScheduleListItemObj))
                            {
                                tmp_data._end_time = nValue;
                            }
                            u8Schedule.push_back(tmp_data);
                        }

						for (int ch = 0; ch < MAX_CHN_NUM; ch++)
                        {
                            u8ScheduleBp.clear();
                        	pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_DETERRENCE, u8ScheduleBp, ch);
                            if(!(u8Schedule == u8ScheduleBp))
                            {
                                pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FUN_DETERRENCE, u8Schedule, ch, true);
                            }
                        }
						
                    }
                }
				#if defined(__PLATFORM_NT9856X__)
				if (rep.FindMember(ndInterval, nValue, &objChannel))
                {
                    stFloodLightParam[0].DeterrenceInterval = nValue;
                }
				#endif


                if (rep.HasInValidMember())
                {
                    return rep.SetRespond(0, "The request data error!");
                }
            }

            if (memcmp(stFloodLightParam, stFloodLightParamBp, sizeof(stFloodLightParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParamBp, stFloodLightParam);
            }
            if (memcmp(stPreviewCtrl, stPreviewCtrlBp, sizeof(stPreviewCtrl)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp, stPreviewCtrl);
            }

             
            if (bFind && objChannelInfo.IsObject())
            {
                if ((pstFuncSwitch->FloodLightFlag) ||
                    (pstFuncSwitch->RedBlueLightEnable) ||
                    (pstFuncSwitch->AudioAlarmFlag))
                {
                    LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_MAX); 
                }
            }
         }
        else if (type == ACTION_DEFAULT)
        {
            bool bFind = false;
            httpoptlog::WebEventOptLog optlog(NET_CLT_DETERRENCE, atoi(user_name.c_str()), remoteip);
            const hl::json::Value &channelArray = rep.FindMember(ndChannel, bFind);

            if (bFind && channelArray.IsArray())
            {
                for (int j = 0; j < MAX_CHN_NUM; j++)
                {
                    if (channelArray[j].IsString())
                    {
                        std::string Transfer = channelArray[j].GetString();

                        if (Transfer != "CH1")
                        {
                            return rep.SetRespond(0, "The request data error!");
                        }
                    }
                    else
                    {
                        return rep.SetRespond(0, "The request data error!");
                    }
                }
            }
            else
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (pstFuncSwitch->SupportFullColorMode && (pstFuncSwitch->EnforcerLightEnable == RS_FALSE)) 
            {
#ifdef _SUPPORT_THERMAL_ 
                if ((pCamera->ImageSetting == 0) || (pCamera->ImageSetting == 3))
                {
                    return rep.SetRespond(0, "Image setting mode not support recover default parameter", "fail_default");
                }
#else
                bool bCanDefault = false;
                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    if ((pCamera[s32Chn].ImageSetting != 0) && (pCamera[s32Chn].ImageSetting != 3))
                    {
                        bCanDefault = true;
                    }
                }

                if (bCanDefault == false)
                {
                    return rep.SetRespond(0, "Image setting mode not support recover default parameter", "fail_default");
                }
#endif
            }

            IpcSysJsonPara::FloodLightParam_t stFloodLightParam[MAX_CHN_NUM], stFloodLightParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParamBp);
            pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);

            IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
            rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrl), stPreviewCtrl, sizeof(stPreviewCtrl));

            if (pstFuncSwitch->SupportFullColorMode)
            {
                bool bFltNotChange = false, bEftNotChange = false;

#ifdef _SUPPORT_THERMAL_                                                      
                if (pCamera->ImageSetting == 0 || pCamera->ImageSetting == 3) 
                {
                    bFltNotChange = true;
                }
#else
                bFltNotChange = true;
                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    if ((pCamera[s32Chn].ImageSetting != 0) && (pCamera[s32Chn].ImageSetting != 3))
                    {
                        bFltNotChange = false;
                    }
                    
                }
#endif

                if (bFltNotChange)
                {
                    stFloodLightParam->FloodLightSwitch = stFloodLightParamBp->FloodLightSwitch;
                    stFloodLightParam->BrightTime = stFloodLightParamBp->BrightTime;
                    stFloodLightParam->FloodLightMode = stFloodLightParamBp->FloodLightMode;
                    stFloodLightParam->StrobeFrequency = stFloodLightParamBp->StrobeFrequency;
                }
                else
                {
                    stPreviewCtrl[0].FloodLightValue = 50;
                }

                if (bEftNotChange)
                {
                    stFloodLightParam->EnforcerLightSwitch = stFloodLightParamBp->EnforcerLightSwitch;
                    stFloodLightParam->EnforcerBrightTime = stFloodLightParamBp->EnforcerBrightTime;
                }
            }
            else
            {
                stPreviewCtrl[0].FloodLightValue = 50;
            }

            if (memcmp(stFloodLightParam, stFloodLightParamBp, sizeof(stFloodLightParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParamBp, stFloodLightParam);
            }
            if (memcmp(stPreviewCtrl, stPreviewCtrlBp, sizeof(stPreviewCtrl)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp, stPreviewCtrl);
            }

             
            if ((pstFuncSwitch->FloodLightFlag) ||
                (pstFuncSwitch->RedBlueLightEnable) ||
                (pstFuncSwitch->AudioAlarmFlag))
            {
                LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_MAX); 
            }
            
        }

        return rep.SetRespond(1);
    }

    void action_rangefloodLightConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_FloodLightSchedule);
    }

    void action_getfloodLightConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_FloodLightSchedule);
    }

    void action_setfloodLightConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_FloodLightSchedule);
    }

    void action_defaulfloodLightConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_DEFAULT, AST_FloodLightSchedule);
    }

#ifdef _SUPPORT_AUDIODETECTION_
    void action_SoundDetectionConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string& sid, ACTION_TYPE type)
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

        string Transfer;
        bool isChannelPage = false;
        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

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
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, 3> ndStatus("status", list_of("Offline")("Online")("Not support"), false, 0);
        ApiNode<bool> ndSDSwitch("switch");
        ApiNode<bool> ndRiseSwitch("rise_switch");
        ApiRangeNode<int> ndRiseSensitivity("rise_sensitivity", 1, 100);
        ApiRangeNode<int> ndSoundIntensity("sound_intensity", 1, 100);
        ApiNode<bool> ndDeclineSwitch("decline_switch");
        ApiRangeNode<int> ndDeclineSensitivity("decline_sensitivity", 1, 100);
        ApiFixedNode<string, 4> ndAlarmOutTime("latch_time", list_of("5")("10")("20")("30"), false, 0);
        ApiFixedNode<string, 5> ndRecordDelayTime("post_recording", list_of("0")("5")("10")("20")("30"), list_of(254)(0)(1)(2)(3));
        ApiNode<bool> ndEmailLink("send_email");

#if (MAX_CHN_NUM > 1)
        ApiArrayNode ndRecordChannel("record_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndRecordChannelItem("");
        initChannelNode(ndRecordChannelItem, 0, MAX_CHN_NUM);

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
#else
        ApiNode<bool> ndRecordSwitch("record_enable");
        ApiNode<bool> ndFtpPicSwitch("ftp_picture_upload");
        ApiNode<bool> ndCloudPicSwitch("picture_to_cloud");
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiNode<bool> ndFtpVdUpload("ftp_video_upload");
        ApiNode<bool> ndCloudVdUpload("video_to_cloud");
#endif
#endif

#ifdef _SUPPORT_EVENTPUSH_
        ApiNode<bool> ndHttpListening("http_listening");
#endif
        ApiArrayNode ndAlarmOutManage("alarm_out", 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, MAX_ALARMIO_GROUPNUM> ndAlarmChnItem("");
        initLocalNode(ndAlarmChnItem, 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiRangeNode<int> ndItem("", 0, 1);

        ApiArrayNode ndTimeSchedule("time_schedule", 0, 2);
        ApiArrayNode ndCategory("schedule", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);
        ApiFixedNode<string, 16> ndType("schedule_type");
        std::map<int, std::string> mapType;
    
        bool isnewsche = pSessionManage()->getSessionScheType(sid);  
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiObjectNode ndScheduleListItems("");
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24*60-1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24*60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);
    
        if (isChannelPage)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EVT_SD, "SD"));
        }
        else
        {
            if (pstFuncSwitch->EmailEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_ELM_SD, "SendEmail"));
            }

            if (pstFuncSwitch->u8IOAlarmOutNum)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_ALM_SD, "AlarmOut"));
            }

            if (pstFuncSwitch->FtpEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FTP_SD, "FtpPicUpload"));
#ifdef _SUPPORT_VIDEO_UPLOAD_
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_VDL_SD, "FtpVdUpload"));
#endif
            }

            if (pstFuncSwitch->DropBoxEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_CLD_SD, "CloudPicUpload"));
#ifdef _SUPPORT_VIDEO_UPLOAD_
                if (pstFuncSwitch->RecToFileEnable)
                {
                    mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_CDV_SD, "CloudVdUpload"));
                }
#endif
            }

            if (pstFuncSwitch->RecToFileEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_REC_SD, "Record"));
            }
        }

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, 1);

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

            if (isChannelPage)
            {
                rep.AddItemsMemberRange(ndSDSwitch, &channelItem);
                rep.AddItemsMemberRange(ndRiseSensitivity, &channelItem, "", "", AutoReply::MODE_R, true, true);
				
				#ifndef __PLATFORM_NT9856X__
                ndSoundIntensity.SetDefaultValue(50);
                rep.AddItemsMemberRange(ndSoundIntensity, &channelItem, "", "", AutoReply::MODE_R, true, true);
                rep.AddItemsMemberRange(ndDeclineSwitch, &channelItem);
                ndDeclineSensitivity.SetDefaultValue(50);
				rep.AddItemsMemberRange(ndRiseSwitch, &channelItem);
                ndRiseSensitivity.SetDefaultValue(50);
                rep.AddItemsMemberRange(ndDeclineSensitivity, &channelItem, "", "", AutoReply::MODE_R, true, true);
				#endif
				if(isnewsche)
				{
					hl::json::Value &jvScheduleList = rep.AddItemsMemberRange(ndScheduleList, &channelItem);
					hl::json::Value &jvScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &jvScheduleList);
					rep.AddMemberRange(ndScheduleListItemEnable, &jvScheduleListItems);
					rep.AddMemberRange(ndStartTime, &jvScheduleListItems);
					rep.AddMemberRange(ndEndTime, &jvScheduleListItems);
					hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &jvScheduleListItems);
					rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);   

				}
				else
				{
					hl::json::Value &TimeSchedule = rep.AddItemsMemberRange(ndTimeSchedule, &channelItem);
					hl::json::Value &TimeScheduleItem = rep.AddItemsMemberRange(ndCategoryItem, &TimeSchedule);
					initScheduleType(mapType, ndType);
					rep.AddMemberRange(ndType, &TimeScheduleItem);
					hl::json::Value &week = rep.AddMemberRange(ndWeek, &TimeScheduleItem);
					hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
					rep.AddMemberRange(ndDay, &weekItem);
					hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
					rep.AddItemsMemberRange(ndTimeItem, &time);

				}

            }
            else
            {
                if (pstFuncSwitch->EmailEnable)
                {
                    rep.AddItemsMemberRange(ndEmailLink, &channelItem);
                }

                if (pstFuncSwitch->FtpEnable)
                {
#if (MAX_CHN_NUM > 1)
                    rep.AddItemsMemberRange(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    rep.AddItemsMemberRange(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, &channelItem);
#endif
#else
                    rep.AddItemsMemberRange(ndFtpPicSwitch, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    rep.AddItemsMemberRange(ndFtpVdUpload, &channelItem);
#endif
#endif
                }

                if (pstFuncSwitch->DropBoxEnable)
                {
#if (MAX_CHN_NUM > 1)
                    rep.AddItemsMemberRange(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        rep.AddItemsMemberRange(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, &channelItem);
                    }
#endif
#else
                    rep.AddItemsMemberRange(ndCloudPicSwitch, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        rep.AddItemsMemberRange(ndCloudVdUpload, &channelItem);
                    }
#endif
#endif
                }

                if (pstFuncSwitch->u8IOAlarmOutNum)
                {
                    rep.AddItemsMemberRange(ndAlarmOutTime, &channelItem);
                    rep.AddItemsMemberRange(ndAlarmOutManage, ndAlarmChnItem, &channelItem);
                }

                if (pstFuncSwitch->RecToFileEnable)
                {
#if (MAX_CHN_NUM > 1)
                    rep.AddItemsMemberRange(ndRecordChannel, ndRecordChannelItem, &channelItem);
#else
                    rep.AddItemsMemberRange(ndRecordSwitch, &channelItem);
#endif
                    rep.AddItemsMemberRange(ndRecordDelayTime, &channelItem);
                }

#ifdef _SUPPORT_EVENTPUSH_
                rep.AddItemsMemberRange(ndHttpListening, &channelItem);
#endif

				if(!isnewsche)
				{
	                hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &channelItem);
	                hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
	                initScheduleType(mapType, ndType);
	                rep.AddMemberRange(ndType, &categoryItem);
	                hl::json::Value &week = rep.AddMemberRange(ndWeek, &categoryItem);
	                hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
	                rep.AddMemberRange(ndDay, &weekItem);
	                hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
	                rep.AddItemsMemberRange(ndTimeItem, &time);
				}
            }
        }
        else if (type == ACTION_GET)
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

            const IpcSysJsonPara::SoundDetectionParam_t *pstSDParam = NULL;
            GetStructPtrM(pstSDParam, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);
            hl::json::Value objChannel(hl::json::kObjectType);

            if (isChannelPage)
            {
                rep.AddMember(ndStatus, 1, &objChannel);
                rep.AddMember(ndSDSwitch, pstSDParam->AudioAlarmSwitch, &objChannel);
                rep.AddMember(ndRiseSwitch, pstSDParam->RiseSwitch, &objChannel);
                rep.AddMember(ndRiseSensitivity, pstSDParam->RiseSensitivity, &objChannel);
                rep.AddMember(ndSoundIntensity, pstSDParam->SoundIntensity, &objChannel);
                rep.AddMember(ndDeclineSwitch, pstSDParam->DeclineSwitch, &objChannel);
                rep.AddMember(ndDeclineSensitivity, pstSDParam->DeclineSensitivity, &objChannel);
                
				if(isnewsche)
				{
					unsigned int jschtype;
	                std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
	                u8Schedule.clear();
	                pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_SOUND, u8Schedule, 0);

	                hl::json::Value jvScheduleListArr(hl::json::kArrayType);
	                {
	                    for(std::vector<IpcSysJsonPara::schedule_group_data>::iterator it = u8Schedule.begin(); it != u8Schedule.end(); ++it)
	                    {
	                        hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
	                        rep.AddMember(ndScheduleListItemEnable, it->_enable, &jvScheduleListItemObj);

                            hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                            for(int d = 0; d < 7; d++)
                            {
                                if(CHK_BIT_UNINT(&it->_weekday, d))
                                {
                                    rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                                }
                            }
                            rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                            rep.AddMember(ndStartTime, it->_start_time, &jvScheduleListItemObj);
                            rep.AddMember(ndEndTime, it->_end_time, &jvScheduleListItemObj);
                            rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                        }
                        rep.AddMember(ndScheduleList, jvScheduleListArr, &objChannel);
                        
                    }
                }
				else
				{
					unsigned char u8Schedule[8][48]{};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_EVT_SD, u8Schedule, 0);
	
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
					initScheduleType(mapType, ndType);
					rep.AddMember(ndType, IpcSysJsonPara::JST_EVT_SD, &objTimeSchedule);
					rep.AddMember(ndCategoryItem, objTimeSchedule, &arrMode);
					rep.AddMember(ndTimeSchedule, arrMode, &objChannel);

				}
				
            }
            else
            {
                if (pstFuncSwitch->EmailEnable)
                {
                    rep.AddMember(ndEmailLink, pstSDParam->EmailLink, &objChannel);
                }

                if (pstFuncSwitch->FtpEnable)
                {
#if (MAX_CHN_NUM > 1)
                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstSDParam->FtpUploadSwitch, j))
                            rep.AddMember(ndFtpPicUploadChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, jvChnArray, &objChannel);

#ifdef _SUPPORT_VIDEO_UPLOAD_
                    hl::json::Value jvChnArray1(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstSDParam->FtpVdUploadSwitch, j))
                            rep.AddMember(ndFtpVdUploadChannelItem, j, &jvChnArray1);
                    }
                    rep.AddMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, jvChnArray1, &objChannel);
#endif
#else
                    rep.AddMember(ndFtpPicSwitch, pstSDParam->FtpUploadSwitch, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    rep.AddMember(ndFtpVdUpload, pstSDParam->FtpVdUploadSwitch, &objChannel);
#endif
#endif
                }

                if (pstFuncSwitch->DropBoxEnable)
                {
#if (MAX_CHN_NUM > 1)
                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstSDParam->CloudSwitch, j))
                            rep.AddMember(ndCloudPicUploadChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, jvChnArray, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        hl::json::Value jvChnArray1(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstSDParam->CloudVdSwitch, j))
                                rep.AddMember(ndCloudVdUploadChannelItem, j, &jvChnArray1);
                        }
                        rep.AddMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, jvChnArray1, &objChannel);
                    }
#endif
#else
                    rep.AddMember(ndCloudPicSwitch, pstSDParam->CloudSwitch, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        rep.AddMember(ndCloudVdUpload, pstSDParam->CloudVdSwitch ? true : false, &objChannel);
                    }
#endif
#endif
                }

#ifdef _SUPPORT_EVENTPUSH_
                const IpcSysJsonPara::EventMotionParam_t *pstEventParam = NULL;
                GetStructPtrM(pstEventParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
                rep.AddMember(ndHttpListening, pstEventParam->LinkagePushSwitch[2], &objChannel);
#endif

                if (pstFuncSwitch->RecToFileEnable)
                {
                    rep.AddMember(ndRecordDelayTime, pstSDParam->RecordDelayTime, &objChannel);
#if (MAX_CHN_NUM > 1)
                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstSDParam->RecordSwitch, j))
                            rep.AddMember(ndRecordChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndRecordChannel, ndRecordChannelItem, jvChnArray, &objChannel);
#else
                    rep.AddMember(ndRecordSwitch, pstSDParam->RecordSwitch, &objChannel);
#endif
                }

                if (pstFuncSwitch->u8IOAlarmOutNum)
                {
                    hl::json::Value AlarmOutManage(hl::json::kArrayType);
                    for (int i = 0; i < pstFuncSwitch->u8IOAlarmOutNum; i++)
                    {
                        if (CHK_BIT(&pstSDParam->AlarmOut, i))
                        {
                            rep.AddMember(ndAlarmChnItem, i, &AlarmOutManage);
                        }
                    }

                    rep.AddMember(ndAlarmOutManage, AlarmOutManage, &objChannel);
                    rep.AddMember(ndAlarmOutTime, pstSDParam->AlarmOutTime, &objChannel);
                }
			
				if(!isnewsche)
				{
					initScheduleType(mapType, ndType);

	                hl::json::Value arrMode(hl::json::kArrayType);
	                for (int n = 0; n != ndType.GetUseCount(); n++)
	                {
	                    int as32Type;
	                    hl::json::Value objMode(hl::json::kObjectType);

	                    if (ndType.GetSrcValueByIndex(n, as32Type))
	                    {
	                        if (as32Type == IpcSysJsonPara::JST_EVT_SD)
	                        {
	                            continue;
	                        }

	                        unsigned char u8Schedule[8][48]{};
	                        pIpcJParmManage().GetScheduleParameter(as32Type, u8Schedule, 0);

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

                
            }

            rep.AddMember(vcNdChannel[0], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::SoundDetectionParam_t stSDParam[MAX_CHN_NUM], stSDParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSDParam);
            rs_memcpy_s(stSDParamBp, sizeof(stSDParam), stSDParam, sizeof(stSDParam));

#ifdef _SUPPORT_EVENTPUSH_
            IpcSysJsonPara::EventMotionParam_t stEventParam[MAX_CHN_NUM], stEventParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam);
            rs_memcpy_s(stEventParam, sizeof(stEventParamBp), stEventParam, sizeof(stEventParam));
#endif

            int nValue;
            bool bFind = false;
            httpoptlog::WebEventOptLog optlog(NET_CLT_SOUND_ALARM, atoi(user_name.c_str()), remoteip);
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);

            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);

                if (isChannelPage)
                {
                    if (rep.FindMember(ndSDSwitch, nValue, &objChannel))
                    {
                        stSDParam[0].AudioAlarmSwitch = (RS_U8)nValue;
                    }

                    if (rep.FindMember(ndRiseSwitch, nValue, &objChannel))
                    {
                        stSDParam[0].RiseSwitch = (RS_U8)nValue;
                    }

                    if (rep.FindMember(ndRiseSensitivity, nValue, &objChannel))
                    {
                        stSDParam[0].RiseSensitivity = (RS_U8)nValue;
                    }

                    if (rep.FindMember(ndSoundIntensity, nValue, &objChannel))
                    {
                        stSDParam[0].SoundIntensity = (RS_U8)nValue;
                    }

                    if (rep.FindMember(ndDeclineSwitch, nValue, &objChannel))
                    {
                        stSDParam[0].DeclineSwitch = (RS_U8)nValue;
                    }

                    if (rep.FindMember(ndDeclineSensitivity, nValue, &objChannel))
                    {
                        stSDParam[0].DeclineSensitivity = (RS_U8)nValue;
                    }

					#ifdef __PLATFORM_NT9856X__
					if(stSDParam[0].AudioAlarmSwitch)
					{
						stSDParam[0].DeclineSwitch = 0;
						stSDParam[0].SoundIntensity = 30;
						stSDParam[0].RiseSwitch = 1;
						stSDParam[0].DeclineSensitivity = 1;
					}
					#endif

					if(isnewsche)
					{
						const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind, &objChannel);
	                    unsigned int as32Type;
	                    std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule, u8ScheduleBp;
	                    IpcSysJsonPara::schedule_group_data tmp_data(0,0,0,0);
	                    u8Schedule.clear();
	                    if(bFind && jvScheduleListArr.IsArray())
	                    {
	                        for(unsigned int i = 0; i < jvScheduleListArr.Size(); i++)
	                        {
	                            const hl::json::Value &jvScheduleListItemObj = jvScheduleListArr[i];
	                            if(rep.FindMember(ndScheduleListItemEnable, nValue, &jvScheduleListItemObj))
	                            {
	                                tmp_data._enable = nValue;
	                            }

	                            std::list<int> lstWeekday;
	                            lstWeekday.clear();
	                            if(rep.FindMember(ndWeekday, ndWeekdayItems, lstWeekday, &jvScheduleListItemObj))
	                            {
	                                tmp_data._weekday = 0;
	                                for(std::list<int>::iterator it = lstWeekday.begin(); it != lstWeekday.end(); ++it)
	                                {
	                                    SET_BIT_UNINT(&tmp_data._weekday, *it);
	                                }
	                            }

	                            if(rep.FindMember(ndStartTime, nValue, &jvScheduleListItemObj))
	                            {
	                                tmp_data._start_time = nValue;
	                            }

	                            if(rep.FindMember(ndEndTime, nValue, &jvScheduleListItemObj))
	                            {
	                                tmp_data._end_time = nValue;
	                            }
	                            u8Schedule.push_back(tmp_data);
	                        }
							
                            pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_SOUND, u8ScheduleBp, 0);
                            if(!(u8Schedule == u8ScheduleBp))
                            {
                                pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FUN_SOUND, u8Schedule, 0, true);
                            }

	                    }
					}
					else
					{
						const hl::json::Value &TimeScheduleArray = rep.FindMember(ndTimeSchedule, bFind, &objChannel);
                    	if (bFind && TimeScheduleArray.IsArray())
	                    {
	                        unsigned char u8Schedule[8][48]{};
                            unsigned char u8ScheduleBp[8][48]{};

	                        for (unsigned int k = 0; k < TimeScheduleArray.Size(); k++)
	                        {
	                            const hl::json::Value &objTimeSchedule = TimeScheduleArray[k];
	                            if (bFind && objTimeSchedule.IsObject())
	                            {
	                                const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objTimeSchedule);

	                                if (bFind && weekArray.IsArray() && (weekArray.Size() == 7))
	                                {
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
	                                                as32TimeIndex++;
	                                            }
	                                        }
	                                    }
	                                }
	                            }
	                        }
	                        pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_EVT_SD, u8ScheduleBp, 0);
                            if(memcmp(u8Schedule, u8ScheduleBp, sizeof(u8Schedule)))
                            {
                                pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_EVT_SD, u8Schedule, 0, true);
                            }
	                    }
					}
                    
                }
                else
                {
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        if (rep.FindMember(ndRecordDelayTime, nValue, &objChannel))
                        {
                            stSDParam[0].RecordDelayTime = nValue;
                        }

#if (MAX_CHN_NUM > 1)
                        std::list<int> lstRecordChannel;
                        if (rep.FindMember(ndRecordChannel, ndRecordChannelItem, lstRecordChannel, &objChannel))
                        {
                            stSDParam[0].RecordSwitch = 0;
                            for (BOOST_AUTO(ptr, lstRecordChannel.begin()); ptr != lstRecordChannel.end(); ptr++)
                            {
                                SET_BIT(&stSDParam[0].RecordSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndRecordSwitch, nValue, &objChannel))
                        {
                            stSDParam[0].RecordSwitch = nValue;
                        }
#endif
                    }

                    if (pstFuncSwitch->u8IOAlarmOutNum)
                    {
                        if (rep.FindMember(ndAlarmOutTime, nValue, &objChannel))
                        {
                            stSDParam[0].AlarmOutTime = (RS_U8)nValue;
                        }

                        list<int> lstAlarmOutManage;
                        if (rep.FindMember(ndAlarmOutManage, ndAlarmChnItem, lstAlarmOutManage, &objChannel))
                        {
                            stSDParam[0].AlarmOut = 0;
                            for (BOOST_AUTO(ptr, lstAlarmOutManage.begin()); ptr != lstAlarmOutManage.end(); ptr++)
                            {
                                SET_BIT(&stSDParam[0].AlarmOut, *ptr);
                            }
                        }
                    }

                    if (rep.FindMember(ndEmailLink, nValue, &objChannel))
                    {
                        stSDParam[0].EmailLink = 0;

                        
                        if (nValue)
                        {
                            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
                            {
                                SET_BIT(&stSDParam[0].EmailLink, ch);
                            }
                        }
                    }

                    if (pstFuncSwitch->FtpEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        std::list<int> lstFtpUploadChannel;
                        if (rep.FindMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, lstFtpUploadChannel, &objChannel))
                        {
                            stSDParam[0].FtpUploadSwitch = 0;
                            for (BOOST_AUTO(ptr, lstFtpUploadChannel.begin()); ptr != lstFtpUploadChannel.end(); ptr++)
                            {
                                SET_BIT(&stSDParam[0].FtpUploadSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndFtpPicSwitch, nValue, &objChannel))
                        {
                            stSDParam[0].FtpUploadSwitch = (RS_U8)nValue;
                        }
#endif
                    }

                    if (pstFuncSwitch->DropBoxEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        std::list<int> lstCloudPicChannel;
                        if (rep.FindMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, lstCloudPicChannel, &objChannel))
                        {
                            stSDParam[0].CloudSwitch = 0;
                            for (BOOST_AUTO(ptr, lstCloudPicChannel.begin()); ptr != lstCloudPicChannel.end(); ptr++)
                            {
                                SET_BIT(&stSDParam[0].CloudSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndCloudPicSwitch, nValue, &objChannel))
                        {
                            stSDParam[0].CloudSwitch = (RS_U8)nValue;
                        }
#endif
                    }

#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->FtpEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        std::list<int> lstFtpVdUploadChannel;
                        if (rep.FindMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, lstFtpVdUploadChannel, &objChannel))
                        {
                            stSDParam[0].FtpVdUploadSwitch = 0;
                            for (BOOST_AUTO(ptr, lstFtpVdUploadChannel.begin()); ptr != lstFtpVdUploadChannel.end(); ptr++)
                            {
                                SET_BIT(&stSDParam[0].FtpVdUploadSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndFtpVdUpload, nValue, &objChannel))
                        {
                            stSDParam[0].FtpVdUploadSwitch = (RS_U8)nValue;
                        }
#endif
                    }

                    if (pstFuncSwitch->RecToFileEnable && pstFuncSwitch->DropBoxEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        std::list<int> lstCloudVdChannel;
                        if (rep.FindMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, lstCloudVdChannel, &objChannel))
                        {
                            stSDParam[0].CloudVdSwitch = 0;
                            for (BOOST_AUTO(ptr, lstCloudVdChannel.begin()); ptr != lstCloudVdChannel.end(); ptr++)
                            {
                                SET_BIT(&stSDParam[0].CloudVdSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndCloudVdUpload, nValue, &objChannel))
                        {
                            stSDParam[0].CloudVdSwitch = (RS_U8)nValue;
                        }
#endif
                    }
#endif

#ifdef _SUPPORT_EVENTPUSH_
                    if (rep.FindMember(ndHttpListening, nValue, &objChannel))
                    {
                        stEventParam[0].LinkagePushSwitch[2] = (RS_U8)nValue;
                    }
#endif

                    if(isnewsche)
                    {
                        const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind, &objChannel);
                        unsigned int as32Type;
                        std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule, u8ScheduleBp;
                        IpcSysJsonPara::schedule_group_data tmp_data(0,0,0,0);
                        u8Schedule.clear();
                        if(bFind && jvScheduleListArr.IsArray())
                        {
                            for(unsigned int i = 0; i < jvScheduleListArr.Size(); i++)
                            {
                                const hl::json::Value &jvScheduleListItemObj = jvScheduleListArr[i];
                                if(rep.FindMember(ndScheduleListItemEnable, nValue, &jvScheduleListItemObj))
                                {
                                    tmp_data._enable = nValue;
                                }

                                std::list<int> lstWeekday;
                                lstWeekday.clear();
                                if(rep.FindMember(ndWeekday, ndWeekdayItems, lstWeekday, &jvScheduleListItemObj))
                                {
                                    tmp_data._weekday = 0;
                                    for(std::list<int>::iterator it = lstWeekday.begin(); it != lstWeekday.end(); ++it)
                                    {
                                        SET_BIT_UNINT(&tmp_data._weekday, *it);
                                    }
                                }

                                if(rep.FindMember(ndStartTime, nValue, &jvScheduleListItemObj))
                                {
                                    tmp_data._start_time = nValue;
                                }

                                if(rep.FindMember(ndEndTime, nValue, &jvScheduleListItemObj))
                                {
                                    tmp_data._end_time = nValue;
                                }
                                u8Schedule.push_back(tmp_data);
                            }
                            
                            pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_SOUND, u8ScheduleBp, 0);
                            if(!(u8Schedule == u8ScheduleBp))
                            {
                                pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FUN_SOUND, u8Schedule, 0, true);
                            }
                        }
                    }
                    else
                    {
                        const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);
                        if (bFind && categoryArray.IsArray())
                        {
                            initScheduleType(mapType, ndType);

                            for (unsigned int k = 0; k < categoryArray.Size(); k++)
                            {
                                int as32Type = 0;
                                const hl::json::Value &objCategory = categoryArray[k];
                                if (rep.FindMember(ndType, nValue, &objCategory))
                                {
                                    as32Type = nValue;
                                }
                                unsigned char u8Schedule[8][48]{};
                                unsigned char u8ScheduleBp[8][48]{};
                                const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objCategory);
                                if (bFind && weekArray.IsArray() && (weekArray.Size() == 7))
                                {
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
                                }
                                pIpcJParmManage().GetScheduleParameter(as32Type, u8ScheduleBp, 0);
                                if(memcmp(u8Schedule, u8ScheduleBp, sizeof(u8Schedule)))
                                {
                                    pIpcJParmManage().SetScheduleParameter(as32Type, u8Schedule, 0, true);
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

            if (memcmp(stSDParam, stSDParamBp, sizeof(stSDParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSDParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SOUND_DETECTION, stSDParamBp, stSDParam);
            }

#ifdef _SUPPORT_EVENTPUSH_
            if (memcmp(stEventParam, stEventParamBp, sizeof(stEventParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam, false);

                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    if (stSDParamBp[s32Chn].AudioAlarmSwitch != stSDParam[s32Chn].AudioAlarmSwitch)
                    {
                        AlarmeventPush::Instance()->statusChangeFlag = true;
                        break;
                    }
                }
            }
#endif
        }

        return rep.SetRespond(1);
    }

    void action_rangeSoundDetectionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_SDALARM);
    }

    void action_getSoundDetectionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_SDALARM);
    }

    void action_setSoundDetectionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_SDALARM);
    }
#endif

#if !defined(_SDK_SC335X_16M_) && !defined(_SDK_SC327DE_128M_)
    void action_OcclusionDetectionConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string& sid, ACTION_TYPE type)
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

        string Transfer;
        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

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
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        ApiFixedNode<string, 3> ndStatus("status", list_of("Offline")("Online")("Not support"), false, 0);
        ApiNode<bool> ndODSwitch("switch");
        ApiFixedNode<int, 6> ndSensitivity("sensitivity", list_of(1)(2)(3)(4)(5)(6), list_of(1)(2)(3)(4)(5)(6));  
        ApiFixedNode<string, 4> ndAlarmOutTime("latch_time", list_of("5")("10")("20")("30"), false, 0);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, 5> ndRecordDelayTime("post_recording", list_of("0")("5")("10")("20")("30"), list_of(254)(0)(1)(2)(3));
        ApiArrayNode ndAlarmOutManage("alarm_out", 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, MAX_ALARMIO_GROUPNUM> ndAlarmChnItem("");
        initLocalNode(ndAlarmChnItem, 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiNode<bool> ndEmailLink("send_email");

#if (MAX_CHN_NUM > 1)
        ApiArrayNode ndRecordChannel("record_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndRecordChannelItem("");
        initChannelNode(ndRecordChannelItem, 0, MAX_CHN_NUM);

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
#else
        ApiNode<bool> ndRecordSwitch("record_enable");
        ApiNode<bool> ndFtpPicSwitch("ftp_picture_upload");
        ApiNode<bool> ndCloudPicSwitch("picture_to_cloud");
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiNode<bool> ndFtpVdSwitch("ftp_video_upload");
        ApiNode<bool> ndCloudVdSwitch("video_to_cloud");
#endif
#endif

        ApiNode<bool> ndFloodlightLinkage("light_linkage");
        ApiNode<bool> ndEnforcerLightLinkage("enforcerlight_linkage");
        ApiNode<bool> ndSirenLinkage("siren_linkage");
#ifdef _SUPPORT_EVENTPUSH_
        ApiNode<bool> ndHttpListening("http_listening");
#endif
        ApiRangeNode<int> ndItem("", 0, 1);

        ApiArrayNode ndCategory("schedule", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);
        ApiFixedNode<string, 16> ndType("schedule_type");

        ApiArrayNode ndMutualExclusion("mutual_exclusion", 0, 14);
			ApiFixedNode<string, 15> ndMutualExclusionItems("", list_of("PID")("LCD")("SOD")("PD")("FD")("CC")("SMD")\
		("HEATMAP")("CD")("QD")("LPD")("OD")("INTRUSION")("REGIONENTRANCE")("REGIONEXITING"), list_of(E_INT_CONTROL_PID)(E_INT_CONTROL_LCD)(E_INT_CONTROL_SOD)\
            (E_INT_CONTROL_DLPD)(E_INT_CONTROL_DLFD)(E_INT_CONTROL_CC)(E_INT_CONTROL_SMD)(E_INT_CONTROL_HEATMAP)(E_INT_CONTROL_CD)(E_INT_CONTROL_QD)(E_INT_CONTROL_LPD)\
            (E_INT_CONTROL_OD)(E_INT_CONTROL_INTRUSION)(E_INT_CONTROL_REGIONENTRANCE)(E_INT_CONTROL_REGIONEXITING));

        std::map<int, std::string> mapType;
    
        bool isnewsche = pSessionManage()->getSessionScheType(sid);  
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiObjectNode ndScheduleListItems("");
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24*60-1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24*60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);


        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        if (pstFuncSwitch->EmailEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_ELM_VT, "SendEmail"));
        }

        if (pstFuncSwitch->u8IOAlarmOutNum)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_ALM_VT, "AlarmOut"));
        }

        if (pstFuncSwitch->FtpEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FTP_VT, "FtpPicUpload"));
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_VDL_VT, "FtpVdUpload"));
            }
#endif
        }

        if (pstFuncSwitch->DropBoxEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_CLD_VT, "CloudPicUpload"));
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_CDV_VT, "CloudVdUpload"));
            }
#endif
        }

        if (pstFuncSwitch->RecToFileEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_REC_VT, "Record"));
        }

        if (pstFuncSwitch->AudioAlarmFlag)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_SRN_VT, "Siren"));
        }

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, MAX_CHN_NUM);

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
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

                if (isChannelPage)
                {
                    rep.AddItemsMemberRange(ndODSwitch, &channelItem);
                    rep.AddItemsMemberRange(ndSensitivity, &channelItem);

                    if(isnewsche)
                    {  
                        hl::json::Value &jvScheduleList = rep.AddItemsMemberRange(ndScheduleList, &channelItem);
                        hl::json::Value &jvScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &jvScheduleList);
                        rep.AddMemberRange(ndScheduleListItemEnable, &jvScheduleListItems);
                        rep.AddMemberRange(ndStartTime, &jvScheduleListItems);
                        rep.AddMemberRange(ndEndTime, &jvScheduleListItems);
                        hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &jvScheduleListItems);
                        rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);    
                    }
                }
                else
                {
                    if (pstFuncSwitch->u8IOAlarmOutNum)
                    {
                        rep.AddItemsMemberRange(ndAlarmOutTime, &channelItem);
#ifdef _SUPPORT_THERMAL_
                        if (pstFuncSwitch->u8IOAlarmOutNum == 1)
                        {
                            ndAlarmOutManage.SetSingleDefaultValue(true);
                            rep.AddItemsMemberRange(ndAlarmOutManage, ndAlarmChnItem, &channelItem, "", "", true, true); 
                        }
                        else
#endif
                        {
                            rep.AddItemsMemberRange(ndAlarmOutManage, ndAlarmChnItem, &channelItem);
                        }
                    }

                    if (pstFuncSwitch->EmailEnable)
                    {
                        rep.AddItemsMemberRange(ndEmailLink, &channelItem);
                    }

                    if (pstFuncSwitch->FtpEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        rep.AddItemsMemberRange(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        rep.AddItemsMemberRange(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, &channelItem);
#endif
#else
                        rep.AddItemsMemberRange(ndFtpPicSwitch, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        rep.AddItemsMemberRange(ndFtpVdSwitch, &channelItem);
#endif
#endif
                    }

                    if (pstFuncSwitch->DropBoxEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        rep.AddItemsMemberRange(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddItemsMemberRange(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, &channelItem);
                        }
#endif
#else
                        rep.AddItemsMemberRange(ndCloudPicSwitch, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddItemsMemberRange(ndCloudVdSwitch, &channelItem);
                        }
#endif
#endif
                    }

                    if (pstFuncSwitch->RecToFileEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        rep.AddItemsMemberRange(ndRecordChannel, ndRecordChannelItem, &channelItem);
#else
                        rep.AddItemsMemberRange(ndRecordSwitch, &channelItem);
#endif
                        rep.AddItemsMemberRange(ndRecordDelayTime, &channelItem);
                    }

#ifdef _SUPPORT_EVENTPUSH_
                    rep.AddItemsMemberRange(ndHttpListening, &channelItem);
#endif

                    if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                    {
                        mapType.erase(IpcSysJsonPara::JST_FLT_VT); 

#ifdef _SUPPORT_THERMAL_ 
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                        {
                            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_VT, "FloodLight"));
                            rep.AddItemsMemberRange(ndFloodlightLinkage, &channelItem);
                        }
                    }

                    if (pstFuncSwitch->RedBlueLightEnable)
                    {
                        mapType.erase(IpcSysJsonPara::JST_EFT_VT); 
                        mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_VT, "EnforcerLight"));
                        rep.AddItemsMemberRange(ndEnforcerLightLinkage, &channelItem);
                    }

                    if (pstFuncSwitch->AudioAlarmFlag)
                    {
                        rep.AddItemsMemberRange(ndSirenLinkage, &channelItem);
                    }

					if(!isnewsche)
					{
						hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &channelItem);
	                    hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
	                    initScheduleType(mapType, ndType);
	                    rep.AddMemberRange(ndType, &categoryItem);
	                    hl::json::Value &week = rep.AddMemberRange(ndWeek, &categoryItem);
	                    hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
	                    rep.AddMemberRange(ndDay, &weekItem);
	                    hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
	                    rep.AddItemsMemberRange(ndTimeItem, &time);
					}
                    
                }
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::ODParam_t *pstODParam = NULL;
            GetStructPtrM(pstODParam, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
            const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
            GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);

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

                if (isChannelPage)
                {
                    rep.AddMember(ndODSwitch, pstODParam[ch].ODSwitch, &objChannel);
                    rep.AddMember(ndSensitivity, pstODParam[ch].Sensitivity, &objChannel);

                    std::map<int, int> mapMutualType = CIntelligent::Instance()->CheckMutualType(ch, E_INT_CONTROL_OD);
                    if(mapMutualType[ch] > 0)
                    {
                        hl::json::Value jvMutualExclusionArr(hl::json::kArrayType);
                        for(int i = E_INT_CONTROL_PID; i < E_INT_CONTROL_MAX; i++)
                        {
                            if(CHK_BIT_UNINT(&mapMutualType[ch], i))
                            {
                                rep.AddMember(ndMutualExclusionItems, i, &jvMutualExclusionArr);
                            }
                        }
                        rep.AddMember(ndMutualExclusion, jvMutualExclusionArr, &objChannel);
                    }
					
                    if(isnewsche)
                    {
                        unsigned int jschtype;
                        std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                        u8Schedule.clear();
                        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUN_OD, u8Schedule, ch);
                        hl::json::Value jvScheduleListArr(hl::json::kArrayType);
                        {
                            for(std::vector<IpcSysJsonPara::schedule_group_data>::iterator it = u8Schedule.begin(); it != u8Schedule.end(); ++it)
                            {
                                hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
                                rep.AddMember(ndScheduleListItemEnable, it->_enable, &jvScheduleListItemObj);

                                hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                                for(int d = 0; d < 7; d++)
                                {
                                    if(CHK_BIT_UNINT(&it->_weekday, d))
                                    {
                                        rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                                    }
                                }
                                rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                                rep.AddMember(ndStartTime, it->_start_time, &jvScheduleListItemObj);
                                rep.AddMember(ndEndTime, it->_end_time, &jvScheduleListItemObj);
                                rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                            }
                            rep.AddMember(ndScheduleList, jvScheduleListArr, &objChannel);
                        }
                    }
                }
                else
                {
                    if (pstFuncSwitch->u8IOAlarmOutNum)
                    {
                        hl::json::Value AlarmOutManage(hl::json::kArrayType);

                        for (int i = 0; i < pstFuncSwitch->u8IOAlarmOutNum; i++)
                        {
                            if (CHK_BIT(&pstODParam[ch].AlarmOutManager, i))
                            {
                                rep.AddMember(ndAlarmChnItem, i, &AlarmOutManage);
                            }
                        }

                        rep.AddMember(ndAlarmOutManage, AlarmOutManage, &objChannel);
                        rep.AddMember(ndAlarmOutTime, pstODParam[ch].AlarmOutTime, &objChannel);
                    }

                    if (pstFuncSwitch->EmailEnable)
                    {
                        rep.AddMember(ndEmailLink, pstODParam[ch].EmailLink, &objChannel);
                    }

                    if (pstFuncSwitch->FtpEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstODParam[ch].FtpUploadSwitch, j))
                                rep.AddMember(ndFtpPicUploadChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, jvChnArray, &objChannel);

#ifdef _SUPPORT_VIDEO_UPLOAD_
                        hl::json::Value jvChnArray1(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstODParam[ch].FtpVdUploadSwitch, j))
                                rep.AddMember(ndFtpVdUploadChannelItem, j, &jvChnArray1);
                        }
                        rep.AddMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, jvChnArray1, &objChannel);
#endif
#else
                        rep.AddMember(ndFtpPicSwitch, pstODParam[ch].FtpUploadSwitch, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        rep.AddMember(ndFtpVdSwitch, pstODParam[ch].FtpVdUploadSwitch ? true : false, &objChannel);
#endif
#endif
                    }

                    if (pstFuncSwitch->DropBoxEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstODParam[ch].CloudSwitch, j))
                                rep.AddMember(ndCloudPicUploadChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, jvChnArray, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            hl::json::Value jvChnArray1(hl::json::kArrayType);
                            for (int j = 0; j < MAX_CHN_NUM; j++)
                            {
                                if (CHK_BIT(&pstODParam[ch].CloudVdSwitch, j))
                                    rep.AddMember(ndCloudVdUploadChannelItem, j, &jvChnArray1);
                            }
                            rep.AddMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, jvChnArray1, &objChannel);
                        }
#endif
#else
                        rep.AddMember(ndCloudPicSwitch, pstODParam[ch].CloudSwitch, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddMember(ndCloudVdSwitch, pstODParam[ch].CloudVdSwitch ? true : false, &objChannel);
                        }
#endif
#endif
                    }

                    if (pstFuncSwitch->RecToFileEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstODParam[ch].RecordSwitch, j))
                                rep.AddMember(ndRecordChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndRecordChannel, ndRecordChannelItem, jvChnArray, &objChannel);
#else
                        rep.AddMember(ndRecordSwitch, pstODParam[ch].RecordSwitch, &objChannel);
#endif
                        rep.AddMember(ndRecordDelayTime, pstODParam[ch].RecordDelayTime, &objChannel);
                    }

                    if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                    {
                        mapType.erase(IpcSysJsonPara::JST_FLT_VT); 

#ifdef _SUPPORT_THERMAL_ 
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                        {
                            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_VT, "FloodLight"));
                            rep.AddMember(ndFloodlightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_VT), &objChannel);
                        }
                    }

                    if (pstFuncSwitch->AudioAlarmFlag)
                    {
                        rep.AddMember(ndSirenLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_VT), &objChannel);
                    }

                    if (pstFuncSwitch->RedBlueLightEnable)
                    {
                        mapType.erase(IpcSysJsonPara::JST_EFT_VT); 
                        mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_VT, "EnforcerLight"));
                        rep.AddMember(ndEnforcerLightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_VT), &objChannel);
                    }

#ifdef _SUPPORT_EVENTPUSH_
                    const IpcSysJsonPara::EventMotionParam_t *pstEventParam = NULL;
                    GetStructPtrM(pstEventParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
                    rep.AddMember(ndHttpListening, pstEventParam[ch].LinkagePushSwitch[15], &objChannel);
#endif

					if(!isnewsche)
					{
						initScheduleType(mapType, ndType);
	                    hl::json::Value arrMode(hl::json::kArrayType);
	                    for (int n = 0; n != ndType.GetUseCount(); n++)
	                    {
	                        int as32Type;
	                        hl::json::Value objMode(hl::json::kObjectType);

	                        if (ndType.GetSrcValueByIndex(n, as32Type))
	                        {
	                            unsigned char u8Schedule[8][48]{};
	                            pIpcJParmManage().GetScheduleParameter(as32Type, u8Schedule, ch);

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
                    
                }
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::ODParam_t stODParam[MAX_CHN_NUM], stODParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, stODParam);
            rs_memcpy_s(stODParamBp, sizeof(stODParam), stODParam, sizeof(stODParam));

            IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam[MAX_CHN_NUM], stDeterrenceParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
            rs_memcpy_s(stDeterrenceParamBp, sizeof(stDeterrenceParamBp), stDeterrenceParam, sizeof(stDeterrenceParam));

#ifdef _SUPPORT_EVENTPUSH_
            IpcSysJsonPara::EventMotionParam_t stEventParam[MAX_CHN_NUM], stEventParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam);
            rs_memcpy_s(stEventParamBp, sizeof(stEventParamBp), stEventParam, sizeof(stEventParam));
#endif

            int nValue;
            bool bFind = false;
            unsigned int u32ChnParamBit = 0;
            httpoptlog::WebEventOptLog optlog(NET_CLT_VIDEO_BLIND, atoi(user_name.c_str()), remoteip, "VT");

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);

                SET_BIT_UNINT(&u32ChnParamBit, ch);

                if (isChannelPage)
                {
                    if (rep.FindMember(ndODSwitch, nValue, &objChannel))
                    {
                        stODParam[ch].ODSwitch = (RS_U8)nValue;
                    }
                    if (rep.FindMember(ndSensitivity, nValue, &objChannel))
                    {
                        stODParam[ch].Sensitivity = (RS_U8)nValue;
                    }

                    if(isnewsche)
                    {
                        const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind, &objChannel);
                        unsigned int as32Type;
                        std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                        IpcSysJsonPara::schedule_group_data tmp_data(0,0,0,0);
                        u8Schedule.clear();
                        if(bFind && jvScheduleListArr.IsArray())
                        {
                            for(unsigned int i = 0; i < jvScheduleListArr.Size(); i++)
                            {
                                const hl::json::Value &jvScheduleListItemObj = jvScheduleListArr[i];
                                if(rep.FindMember(ndScheduleListItemEnable, nValue, &jvScheduleListItemObj))
                                {
                                    tmp_data._enable = nValue;
                                }

                                std::list<int> lstWeekday;
                                lstWeekday.clear();
                                if(rep.FindMember(ndWeekday, ndWeekdayItems, lstWeekday, &jvScheduleListItemObj))
                                {
                                    tmp_data._weekday = 0;
                                    for(std::list<int>::iterator it = lstWeekday.begin(); it != lstWeekday.end(); ++it)
                                    {
                                        SET_BIT_UNINT(&tmp_data._weekday, *it);
                                    }
                                }

                                if(rep.FindMember(ndStartTime, nValue, &jvScheduleListItemObj))
                                {
                                    tmp_data._start_time = nValue;
                                }

                                if(rep.FindMember(ndEndTime, nValue, &jvScheduleListItemObj))
                                {
                                    tmp_data._end_time = nValue;
                                }
                                u8Schedule.push_back(tmp_data);
                            }
                            pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FUN_OD, u8Schedule, ch);
                        }
                    }
                }
                else
                {
                    if (pstFuncSwitch->EmailEnable && rep.FindMember(ndEmailLink, nValue, &objChannel))
                    {
                        stODParam[ch].EmailLink = (RS_U8)nValue;
                    }

                    if (pstFuncSwitch->FtpEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        std::list<int> lstFtpUploadChannel;
                        if (rep.FindMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, lstFtpUploadChannel, &objChannel))
                        {
                            stODParam[ch].FtpUploadSwitch = 0;
                            for (BOOST_AUTO(ptr, lstFtpUploadChannel.begin()); ptr != lstFtpUploadChannel.end(); ptr++)
                            {
                                SET_BIT(&stODParam[ch].FtpUploadSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndFtpPicSwitch, nValue, &objChannel))
                        {
                            stODParam[ch].FtpUploadSwitch = (RS_U8)nValue;
                        }
#endif
                    }

#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->FtpEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        std::list<int> lstFtpVdUploadChannel;
                        if (rep.FindMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, lstFtpVdUploadChannel, &objChannel))
                        {
                            stODParam[ch].FtpVdUploadSwitch = 0;
                            for (BOOST_AUTO(ptr, lstFtpVdUploadChannel.begin()); ptr != lstFtpVdUploadChannel.end(); ptr++)
                            {
                                SET_BIT(&stODParam[ch].FtpVdUploadSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndFtpVdSwitch, nValue, &objChannel))
                        {
                            stODParam[ch].FtpVdUploadSwitch = (RS_U8)nValue;
                        }
#endif
                    }

                    if (pstFuncSwitch->RecToFileEnable && pstFuncSwitch->DropBoxEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        std::list<int> lstCloudVdChannel;
                        if (rep.FindMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, lstCloudVdChannel, &objChannel))
                        {
                            stODParam[ch].CloudVdSwitch = 0;
                            for (BOOST_AUTO(ptr, lstCloudVdChannel.begin()); ptr != lstCloudVdChannel.end(); ptr++)
                            {
                                SET_BIT(&stODParam[ch].CloudVdSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndCloudVdSwitch, nValue, &objChannel))
                        {
                            stODParam[ch].CloudVdSwitch = (RS_U8)nValue;
                        }
#endif
                    }
#endif

                    if (pstFuncSwitch->DropBoxEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        std::list<int> lstCloudPicChannel;
                        if (rep.FindMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, lstCloudPicChannel, &objChannel))
                        {
                            stODParam[ch].CloudSwitch = 0;
                            for (BOOST_AUTO(ptr, lstCloudPicChannel.begin()); ptr != lstCloudPicChannel.end(); ptr++)
                            {
                                SET_BIT(&stODParam[ch].CloudSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndCloudPicSwitch, nValue, &objChannel))
                        {
                            stODParam[ch].CloudSwitch = nValue;
                        }
#endif
                    }

                    if (pstFuncSwitch->u8IOAlarmOutNum)
                    {
                        if (rep.FindMember(ndAlarmOutTime, nValue, &objChannel))
                        {
                            stODParam[ch].AlarmOutTime = nValue;
                        }

                        list<int> lstAlarmOutManage;
                        if (rep.FindMember(ndAlarmOutManage, ndAlarmChnItem, lstAlarmOutManage, &objChannel))
                        {
                            stODParam[ch].AlarmOutManager = 0;
                            for (BOOST_AUTO(ptr, lstAlarmOutManage.begin()); ptr != lstAlarmOutManage.end(); ptr++)
                            {
                                SET_BIT(&stODParam[ch].AlarmOutManager, *ptr);
                            }
                        }
                    }

                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        if (rep.FindMember(ndRecordDelayTime, nValue, &objChannel))
                        {
                            stODParam[ch].RecordDelayTime = (RS_U8)nValue;
                        }

#if (MAX_CHN_NUM > 1)
                        std::list<int> lstRecordChannel;
                        if (rep.FindMember(ndRecordChannel, ndRecordChannelItem, lstRecordChannel, &objChannel))
                        {
                            stODParam[ch].RecordSwitch = 0;
                            for (BOOST_AUTO(ptr, lstRecordChannel.begin()); ptr != lstRecordChannel.end(); ptr++)
                            {
                                SET_BIT(&stODParam[ch].RecordSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndRecordSwitch, nValue, &objChannel))
                        {
                            stODParam[ch].RecordSwitch = nValue;
                        }
#endif
                    }

                    if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                    {
                        mapType.erase(IpcSysJsonPara::JST_FLT_VT); 

#ifdef _SUPPORT_THERMAL_ 
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                        {
                            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_VT, "FloodLight"));

                            if (rep.FindMember(ndFloodlightLinkage, nValue, &objChannel))
                            {
                                if (nValue)
                                {
                                    SET_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_VT);
                                }
                                else
                                {
                                    CLR_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_VT);
                                }
                            }
                        }
                    }

                    if (pstFuncSwitch->RedBlueLightEnable)
                    {
                        mapType.erase(IpcSysJsonPara::JST_EFT_VT); 

                        mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_VT, "EnforcerLight"));

                        if (rep.FindMember(ndEnforcerLightLinkage, nValue, &objChannel))
                        {
                            if (nValue)
                            {
                                SET_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_VT);
                            }
                            else
                            {
                                CLR_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_VT);
                            }
                        }
                    }

                    if (pstFuncSwitch->AudioAlarmFlag && rep.FindMember(ndSirenLinkage, nValue, &objChannel))
                    {
                        if (nValue)
                        {
                            SET_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_VT);
                        }
                        else
                        {
                            CLR_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_VT);
                        }
                    }

#ifdef _SUPPORT_EVENTPUSH_
                    if (rep.FindMember(ndHttpListening, nValue, &objChannel))
                    {
                        stEventParam[ch].LinkagePushSwitch[15] = (RS_U8)nValue;
                    }
#endif

                    if(!isnewsche)
                    {
                        initScheduleType(mapType, ndType);
                        const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);
                        if (bFind && categoryArray.IsArray())
                        {
                            for (unsigned int k = 0; k < categoryArray.Size(); k++)
                            {
                                const hl::json::Value &objCategory = categoryArray[k];

                            int as32Type = 0;
                            if (rep.FindMember(ndType, nValue, &objCategory))
                            {
                                as32Type = nValue;
                            }

                            unsigned char u8Schedule[8][48]{};

                            const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objCategory);
                            if (bFind && weekArray.IsArray() && (weekArray.Size() == 7))
                            {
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
                            }

                                pIpcJParmManage().SetScheduleParameter(as32Type, u8Schedule, ch);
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

            CIntelligent::Instance()->CloseMutualAi(E_INT_CONTROL_OD);
            if (memcmp(stDeterrenceParam, stDeterrenceParamBp, sizeof(stDeterrenceParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam, u32ChnParamBit, true);
            }

            if (memcmp(stODParam, stODParamBp, sizeof(stODParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, stODParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OD, stODParamBp, stODParam, u32ChnParamBit);
            }

#ifdef _SUPPORT_EVENTPUSH_
            if (memcmp(stEventParam, stEventParamBp, sizeof(stEventParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam, u32ChnParamBit, false);

                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    if (stODParamBp[s32Chn].ODSwitch != stODParam[s32Chn].ODSwitch)
                    {
                        AlarmeventPush::Instance()->statusChangeFlag = true;
                        break;
                    }
                }
            }
#endif

             
            if (u32ChnParamBit)
            {
                if ((pstFuncSwitch->FloodLightFlag) ||
                    (pstFuncSwitch->RedBlueLightEnable) ||
                    (pstFuncSwitch->AudioAlarmFlag))
                {
                    LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_VT_E);
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeOcclusionDetectionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_ODALARM);
    }

    void action_getOcclusionDetectionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_ODALARM);
    }

    void action_setOcclusionDetectionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_ODALARM);
    }
#endif

    void action_PIRConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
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

        string Transfer;
        bool bFind = false;
        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        bool isChannelPage = false, isAlarmlPage = false, isAllPage = false;
        ApiFixedNode<string, 3> ndPageType("page_type", list_of("ChannelConfig")("AlarmConfig")("AllConfig"), false, 0);
        if (!rep.FindMember(ndPageType, Transfer))
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (Transfer != "AlarmConfig" && Transfer != "ChannelConfig" && Transfer != "AllConfig")
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (Transfer == "ChannelConfig")
        {
            isChannelPage = true;
        }
        else if (Transfer == "AlarmConfig")
        {
            isAlarmlPage = true;
        }
        else if (Transfer == "AllConfig") 
        {
            isChannelPage = true;
            isAllPage = true;
        }

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfoItem("");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);
        ApiNode<bool> ndPIRSwitch("switch");
        ApiFixedNode<int, 8> ndSensitivity("sensitivity", list_of(1)(2)(3)(4)(5)(6)(7)(8), list_of(7)(6)(5)(4)(3)(2)(1)(0));
        ApiRangeNode<int> ndMbcol("mbcol", 1, 44); 
        ApiRangeNode<int> ndMbrow("mbrow", 1, 36);
        ApiArrayNode ndRegionSetting("region_setting", 0, 200 * 8); 
        ApiRangeNode<int> ndRegionSettingItem("", 0, 1);
        ApiArrayNode ndAlarmOutManage("alarm_out", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_ALARMIO_GROUPNUM> ndAlarmChnItem("");
        initLocalNode(ndAlarmChnItem, 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, 4> ndAlarmOutTime("latch_time", list_of("5")("10")("20")("30"), false, 0);
        ApiFixedNode<string, 5> ndRecordDelayTime("post_recording", list_of("0")("5")("10")("20")("30"), list_of(254)(0)(1)(2)(3));
        ApiNode<bool> ndEmailLink("send_email");

#if (MAX_CHN_NUM > 1)
        ApiArrayNode ndRecordChannel("record_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndRecordChannelItem("");
        initChannelNode(ndRecordChannelItem, 0, MAX_CHN_NUM);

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
#else
        ApiNode<bool> ndRecordSwitch("record_enable");
        ApiNode<bool> ndEnFtpPicUpload("ftp_picture_upload");
        ApiNode<bool> ndCloudPicSwitch("picture_to_cloud");
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiNode<bool> ndFtpVdSwitch("ftp_video_upload");
        ApiNode<bool> ndCloudVdSwitch("video_to_cloud");
#endif
#endif

        ApiNode<bool> ndFloodlightLinkage("light_linkage");
        ApiNode<bool> ndEnforcerLightLinkage("enforcerlight_linkage");
        ApiNode<bool> ndSirenLinkage("siren_linkage");
#ifdef _SUPPORT_EVENTPUSH_
        ApiNode<bool> ndHttpListening("http_listening");
#endif

        ApiArrayNode ndCategory("schedule", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);
        ApiFixedNode<string, 16> ndType("schedule_type");
        std::map<int, std::string> mapType;

        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        if (pstFuncSwitch->EmailEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_ELM_PIR, "SendEmail"));
        }

        if (pstFuncSwitch->u8IOAlarmOutNum)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_ALM_PIR, "AlarmOut"));
        }

        if (pstFuncSwitch->FtpEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FTP_PIR, "FtpPicUpload"));
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_VDL_PIR, "FtpVdUpload"));
            }
#endif
        }

        if (pstFuncSwitch->DropBoxEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_CLD_PIR, "CloudPicUpload"));
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_CDV_PIR, "CloudVdUpload"));
            }
#endif
        }

        if (pstFuncSwitch->RecToFileEnable)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_REC_PIR, "Record"));
        }

        if (pstFuncSwitch->AudioAlarmFlag)
        {
            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_SRN_PIR, "Record"));
        }

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, MAX_CHN_NUM);

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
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

                hl::json::Value &alarmPirItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &alarmPirItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

                if (isChannelPage)
                {
                    rep.AddItemsMemberRange(ndPIRSwitch, &alarmPirItem);
                    rep.AddItemsMemberRange(ndSensitivity, &alarmPirItem);
                    rep.AddItemsMemberRange(ndRegionSetting, &alarmPirItem);
                    rep.AddItemsMemberRange(ndMbcol, &alarmPirItem, "", "", AutoReply::MODE_R);
                    rep.AddItemsMemberRange(ndMbrow, &alarmPirItem, "", "", AutoReply::MODE_R);

                    if (isAllPage)
                    {                        
                        if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                        {
#ifdef _SUPPORT_THERMAL_ 
                            if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                            if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                            {
                                rep.AddItemsMemberRange(ndFloodlightLinkage, &alarmPirItem);
                            }
                        }

                        if (pstFuncSwitch->RedBlueLightEnable)
                        {
                            rep.AddItemsMemberRange(ndEnforcerLightLinkage, &alarmPirItem);
                        }

                        if (pstFuncSwitch->AudioAlarmFlag)
                        {
                            rep.AddItemsMemberRange(ndSirenLinkage, &alarmPirItem);
                        }                        
                    }
                }
                else if (isAlarmlPage)
                {
                    if (pstFuncSwitch->RecToFileEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        rep.AddItemsMemberRange(ndRecordChannel, ndRecordChannelItem, &alarmPirItem);
#else
                        rep.AddItemsMemberRange(ndRecordSwitch, &alarmPirItem);
#endif
                        rep.AddItemsMemberRange(ndRecordDelayTime, &alarmPirItem);
                    }

                    if (pstFuncSwitch->u8IOAlarmOutNum)
                    {
                        rep.AddItemsMemberRange(ndAlarmOutTime, &alarmPirItem);
                        rep.AddItemsMemberRange(ndAlarmOutManage, ndAlarmChnItem, &alarmPirItem);
                    }

                    if (pstFuncSwitch->EmailEnable)
                    {
                        rep.AddItemsMemberRange(ndEmailLink, &alarmPirItem);
                    }

                    if (pstFuncSwitch->DropBoxEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        rep.AddItemsMemberRange(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, &alarmPirItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddItemsMemberRange(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, &alarmPirItem);
                        }
#endif
#else
                        rep.AddItemsMemberRange(ndCloudPicSwitch, &alarmPirItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddItemsMemberRange(ndCloudVdSwitch, &alarmPirItem);
                        }
#endif
#endif
                    }

                    if (pstFuncSwitch->FtpEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        rep.AddItemsMemberRange(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, &alarmPirItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        rep.AddItemsMemberRange(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, &alarmPirItem);
#endif
#else
                        rep.AddItemsMemberRange(ndEnFtpPicUpload, &alarmPirItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        rep.AddItemsMemberRange(ndFtpVdSwitch, &alarmPirItem);
#endif
#endif
                    }

#ifdef _SUPPORT_EVENTPUSH_
                    rep.AddItemsMemberRange(ndHttpListening, &alarmPirItem);
#endif

                    if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                    {
                        mapType.erase(IpcSysJsonPara::JST_FLT_PIR); 

#ifdef _SUPPORT_THERMAL_ 
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                        {
                            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_PIR, "FloodLight"));
                            rep.AddItemsMemberRange(ndFloodlightLinkage, &alarmPirItem);
                        }
                    }

                    if (pstFuncSwitch->RedBlueLightEnable)
                    {
                        mapType.erase(IpcSysJsonPara::JST_EFT_PIR); 
                        mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_PIR, "EnforcerLight"));
                        rep.AddItemsMemberRange(ndEnforcerLightLinkage, &alarmPirItem);
                    }

                    if (pstFuncSwitch->AudioAlarmFlag)
                    {
                        rep.AddItemsMemberRange(ndSirenLinkage, &alarmPirItem);
                    }

                    hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &alarmPirItem);
                    hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
                    initScheduleType(mapType, ndType);
                    rep.AddMemberRange(ndType, &categoryItem);
                    hl::json::Value &week = rep.AddMemberRange(ndWeek, &categoryItem);
                    hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
                    rep.AddMemberRange(ndDay, &weekItem);
                    hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
                    rep.AddItemsMemberRange(ndTimeItem, &time);
                }
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::MotionPirParam_t *pstMotionPirParam = NULL;
            GetStructPtrM(pstMotionPirParam, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
            const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
            GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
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
                if (isChannelPage)
                {
                    rep.AddMember(ndPIRSwitch, pstMotionPirParam[ch].MotionPirSwitch, &objChannel);
                    rep.AddMember(ndSensitivity, pstMotionPirParam[ch].Sensitivity, &objChannel);

                    hl::json::Value regionSetting(hl::json::kArrayType);
                    for (int j = 0; j < 200; j++)
                    {
                        for (int k = 0; k < 8; k++)
                        {
                            if (CHK_BIT(&pstMotionPirParam[ch].RegionSetting[j], k))
                            {
                                rep.AddMember(ndRegionSettingItem, 1, &regionSetting);
                            }
                            else
                            {
                                rep.AddMember(ndRegionSettingItem, 0, &regionSetting);
                            }
                        }
                    }

                    rep.AddMember(ndRegionSetting, ndRegionSettingItem, regionSetting, &objChannel);
                    rep.AddMember(ndMbrow, MOTION_VBLOCK, &objChannel);
                    rep.AddMember(ndMbcol, MOTION_HBLOCK, &objChannel);

                    if (isAllPage)
                    {
                        if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                        {
#ifdef _SUPPORT_THERMAL_ 
                            if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                            if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                            {
                                rep.AddMember(ndFloodlightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_PIR), &objChannel);
                            }
                        }


                        rep.AddMember(ndEnforcerLightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_PIR), &objChannel);
                        

                        if (pstFuncSwitch->AudioAlarmFlag)
                        {
                            rep.AddMember(ndSirenLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_PIR), &objChannel);
                        }
                    }
                }
                else if (isAlarmlPage)
                {
                    if (pstFuncSwitch->u8IOAlarmOutNum)
                    {
                        hl::json::Value AlarmOutManage(hl::json::kArrayType);

                        for (int i = 0; i < pstFuncSwitch->u8IOAlarmOutNum; i++)
                        {
                            if (CHK_BIT(&pstMotionPirParam[ch].AlarmOutManager, i))
                            {
                                rep.AddMember(ndAlarmChnItem, i, &AlarmOutManage);
                            }
                        }

                        rep.AddMember(ndAlarmOutManage, AlarmOutManage, &objChannel);
                        rep.AddMember(ndAlarmOutTime, pstMotionPirParam[ch].AlarmOutTime, &objChannel);
                    }

                    if (pstFuncSwitch->RecToFileEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstMotionPirParam[ch].RecordSwitch, j))
                                rep.AddMember(ndRecordChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndRecordChannel, ndRecordChannelItem, jvChnArray, &objChannel);
#else
                        rep.AddMember(ndRecordSwitch, pstMotionPirParam[ch].RecordSwitch, &objChannel);
#endif
                        rep.AddMember(ndRecordDelayTime, pstMotionPirParam[ch].RecordDelayTime, &objChannel);
                    }

                    if (pstFuncSwitch->EmailEnable)
                    {
                        rep.AddMember(ndEmailLink, pstMotionPirParam[ch].EmailLink, &objChannel);
                    }

                    if (pstFuncSwitch->DropBoxEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstMotionPirParam[ch].CloudSwitch, j))
                                rep.AddMember(ndCloudPicUploadChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, jvChnArray, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            hl::json::Value jvChnArray1(hl::json::kArrayType);
                            for (int j = 0; j < MAX_CHN_NUM; j++)
                            {
                                if (CHK_BIT(&pstMotionPirParam[ch].CloudVdSwitch, j))
                                    rep.AddMember(ndCloudVdUploadChannelItem, j, &jvChnArray1);
                            }
                            rep.AddMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, jvChnArray1, &objChannel);
                        }
#endif
#else
                        rep.AddMember(ndCloudPicSwitch, pstMotionPirParam[ch].CloudSwitch, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            rep.AddMember(ndCloudVdSwitch, pstMotionPirParam[ch].CloudVdSwitch, &objChannel);
                        }
#endif
#endif
                    }

                    if (pstFuncSwitch->FtpEnable)
                    {
#if (MAX_CHN_NUM > 1)
                        hl::json::Value jvChnArray(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstMotionPirParam[ch].FtpUploadSwitch, j))
                                rep.AddMember(ndFtpPicUploadChannelItem, j, &jvChnArray);
                        }
                        rep.AddMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, jvChnArray, &objChannel);

#ifdef _SUPPORT_VIDEO_UPLOAD_
                        hl::json::Value jvChnArray1(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstMotionPirParam[ch].FtpVdUploadSwitch, j))
                                rep.AddMember(ndFtpVdUploadChannelItem, j, &jvChnArray1);
                        }
                        rep.AddMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, jvChnArray1, &objChannel);
#endif
#else
                        rep.AddMember(ndEnFtpPicUpload, pstMotionPirParam[ch].FtpUploadSwitch ? 1 : 0, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                        rep.AddMember(ndFtpVdSwitch, pstMotionPirParam[ch].FtpVdUploadSwitch ? true : false, &objChannel);
#endif
#endif
                    }

                    if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                    {
                        mapType.erase(IpcSysJsonPara::JST_FLT_PIR); 

#ifdef _SUPPORT_THERMAL_ 
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                        if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                        {
                            mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_PIR, "FloodLight"));
                            rep.AddMember(ndFloodlightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_PIR), &objChannel);
                        }
                    }

                    if (pstFuncSwitch->RedBlueLightEnable)
                    {
                        mapType.erase(IpcSysJsonPara::JST_EFT_PIR); 
                        mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_PIR, "EnforcerLight"));
                        rep.AddMember(ndEnforcerLightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_PIR), &objChannel);
                        
                    }

                    if (pstFuncSwitch->AudioAlarmFlag)
                    {
                        rep.AddMember(ndSirenLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_PIR), &objChannel);
                    }

#ifdef _SUPPORT_EVENTPUSH_
                    const IpcSysJsonPara::EventMotionParam_t *pstEventParam = NULL;
                    GetStructPtrM(pstEventParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
                    rep.AddMember(ndHttpListening, pstEventParam[ch].LinkagePushSwitch[14], &objChannel);
#endif

                    initScheduleType(mapType, ndType);
                    hl::json::Value arrMode(hl::json::kArrayType);
                    for (int n = 0; n != ndType.GetUseCount(); n++)
                    {
                        int as32Type;
                        hl::json::Value objMode(hl::json::kObjectType);
                        if (ndType.GetSrcValueByIndex(n, as32Type))
                        {
                            unsigned char u8Schedule[8][48]{};
                            pIpcJParmManage().GetScheduleParameter(as32Type, u8Schedule, ch);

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

                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::MotionPirParam_t stMotionPirParam[MAX_CHN_NUM], stMotionPirParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, stMotionPirParam);
            rs_memcpy_s(stMotionPirParamBp, sizeof(stMotionPirParam), stMotionPirParam, sizeof(stMotionPirParam));

            IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam[MAX_CHN_NUM], stDeterrenceParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
            rs_memcpy_s(stDeterrenceParamBp, sizeof(stDeterrenceParamBp), stDeterrenceParam, sizeof(stDeterrenceParam));

#ifdef _SUPPORT_EVENTPUSH_
            IpcSysJsonPara::EventMotionParam_t stEventParam[MAX_CHN_NUM], stEventParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam);
            rs_memcpy_s(stEventParamBp, sizeof(stEventParamBp), stEventParam, sizeof(stEventParam));
#endif

            int nValue;
            unsigned int u32ChnParamBit = 0;

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                SET_BIT_UNINT(&u32ChnParamBit, ch);

                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        if (isChannelPage)
                        {
                            if (rep.FindMember(ndPIRSwitch, nValue, &objChannel))
                            {
                                stMotionPirParam[ch].MotionPirSwitch = (RS_U8)nValue;
                            }

                            if (rep.FindMember(ndSensitivity, nValue, &objChannel))
                            {
                                stMotionPirParam[ch].Sensitivity = (RS_U8)nValue;
                            }

                            list<int> lstRegionSetting;
                            if (rep.FindMember(ndRegionSetting, ndRegionSettingItem, lstRegionSetting, &objChannel))
                            {
                                int j = 0;

                                for (BOOST_AUTO(ptr, lstRegionSetting.begin()); ptr != lstRegionSetting.end(); ptr++)
                                {
                                    if (1 == (*ptr))
                                    {
                                        SET_BIT(&stMotionPirParam[ch].RegionSetting[j / 8], (j % 8));
                                    }
                                    else
                                    {
                                        CLR_BIT(&stMotionPirParam[ch].RegionSetting[j / 8], (j % 8));
                                    }

                                    j++;
                                }
                            }

                            if (isAllPage)
                            {
                                if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                                {
#ifdef _SUPPORT_THERMAL_ 
                                    if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                                    if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                                    {
                                        if (rep.FindMember(ndFloodlightLinkage, nValue, &objChannel))
                                        {
                                            if (nValue)
                                            {
                                                SET_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_PIR);
                                            }
                                            else
                                            {
                                                CLR_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_PIR);
                                            }
                                        }
                                    }
                                }

                                if (pstFuncSwitch->RedBlueLightEnable)
                                {
                                    if (rep.FindMember(ndEnforcerLightLinkage, nValue, &objChannel))
                                    {
                                        if (nValue)
                                        {
                                            SET_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_PIR);
                                        }
                                        else
                                        {
                                            CLR_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_PIR);
                                        }
                                    }
                                }

                                if (pstFuncSwitch->AudioAlarmFlag && rep.FindMember(ndSirenLinkage, nValue, &objChannel))
                                {
                                    if (nValue)
                                    {
                                        SET_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_PIR);
                                    }
                                    else
                                    {
                                        CLR_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_PIR);
                                    }
                                }
                            }
                        }
                        else if (isAlarmlPage)
                        {
                            if (pstFuncSwitch->RecToFileEnable)
                            {
                                if (rep.FindMember(ndRecordDelayTime, nValue, &objChannel))
                                {
                                    stMotionPirParam[ch].RecordDelayTime = (RS_U8)nValue;
                                }

#if (MAX_CHN_NUM > 1)
                                std::list<int> lstRecordChannel;
                                if (rep.FindMember(ndRecordChannel, ndRecordChannelItem, lstRecordChannel, &objChannel))
                                {
                                    stMotionPirParam[ch].RecordSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstRecordChannel.begin()); ptr != lstRecordChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionPirParam[ch].RecordSwitch, *ptr);
                                    }
                                }
#else
                                if (rep.FindMember(ndRecordSwitch, nValue, &objChannel))
                                {
                                    stMotionPirParam[ch].RecordSwitch = nValue;
                                }
#endif
                            }

                            if (pstFuncSwitch->u8IOAlarmOutNum)
                            {
                                if (rep.FindMember(ndAlarmOutTime, nValue, &objChannel))
                                {
                                    stMotionPirParam[ch].AlarmOutTime = nValue;
                                }

                                list<int> lstAlarmOutManage;
                                if (rep.FindMember(ndAlarmOutManage, ndAlarmChnItem, lstAlarmOutManage, &objChannel))
                                {
                                    stMotionPirParam[ch].AlarmOutManager = 0;
                                    for (BOOST_AUTO(ptr, lstAlarmOutManage.begin()); ptr != lstAlarmOutManage.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionPirParam[ch].AlarmOutManager, *ptr);
                                    }
                                }
                            }

                            if (pstFuncSwitch->EmailEnable && rep.FindMember(ndEmailLink, nValue, &objChannel))
                            {
                                stMotionPirParam[ch].EmailLink = (RS_U8)nValue;
                            }

                            if (pstFuncSwitch->FtpEnable)
                            {
#if (MAX_CHN_NUM > 1)
                                std::list<int> lstFtpUploadChannel;
                                if (rep.FindMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, lstFtpUploadChannel, &objChannel))
                                {
                                    stMotionPirParam[ch].FtpUploadSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstFtpUploadChannel.begin()); ptr != lstFtpUploadChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionPirParam[ch].FtpUploadSwitch, *ptr);
                                    }
                                }
#else
                                if (rep.FindMember(ndEnFtpPicUpload, nValue, &objChannel))
                                {
                                    stMotionPirParam[ch].FtpUploadSwitch = nValue;
                                }
#endif
                            }

                            if (pstFuncSwitch->DropBoxEnable)
                            {
#if (MAX_CHN_NUM > 1)
                                std::list<int> lstCloudPicChannel;
                                if (rep.FindMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, lstCloudPicChannel, &objChannel))
                                {
                                    stMotionPirParam[ch].CloudSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstCloudPicChannel.begin()); ptr != lstCloudPicChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionPirParam[ch].CloudSwitch, *ptr);
                                    }
                                }
#else
                                if (rep.FindMember(ndCloudPicSwitch, nValue, &objChannel))
                                {
                                    stMotionPirParam[ch].CloudSwitch = nValue;
                                }
#endif
                            }

#ifdef _SUPPORT_VIDEO_UPLOAD_
                            if (pstFuncSwitch->FtpEnable)
                            {
#if (MAX_CHN_NUM > 1)
                                std::list<int> lstFtpUploadChannel;
                                if (rep.FindMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, lstFtpUploadChannel, &objChannel))
                                {
                                    stMotionPirParam[ch].FtpUploadSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstFtpUploadChannel.begin()); ptr != lstFtpUploadChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionPirParam[ch].FtpUploadSwitch, *ptr);
                                    }
                                }
#else
                                if (rep.FindMember(ndEnFtpPicUpload, nValue, &objChannel))
                                {
                                    stMotionPirParam[ch].FtpUploadSwitch = nValue;
                                }
#endif
                            }

                            if (pstFuncSwitch->RecToFileEnable && pstFuncSwitch->DropBoxEnable)
                            {
#if (MAX_CHN_NUM > 1)
                                std::list<int> lstCloudVdChannel;
                                if (rep.FindMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, lstCloudVdChannel, &objChannel))
                                {
                                    stMotionPirParam[ch].CloudVdSwitch = 0;
                                    for (BOOST_AUTO(ptr, lstCloudVdChannel.begin()); ptr != lstCloudVdChannel.end(); ptr++)
                                    {
                                        SET_BIT(&stMotionPirParam[ch].CloudVdSwitch, *ptr);
                                    }
                                }
#else
                                if (rep.FindMember(ndCloudVdSwitch, nValue, &objChannel))
                                {
                                    stMotionPirParam[ch].CloudVdSwitch = (RS_U8)nValue;
                                }
#endif
                            }
#endif

                            if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag)
                            {
                                mapType.erase(IpcSysJsonPara::JST_FLT_PIR); 

#ifdef _SUPPORT_THERMAL_ 
                                if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera->ImageSetting == 1)
#else
                                if (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pCamera[ch].ImageSetting == 1)
#endif
                                {
                                    mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_FLT_PIR, "FloodLight"));

                                    if (rep.FindMember(ndFloodlightLinkage, nValue, &objChannel))
                                    {
                                        if (nValue)
                                        {
                                            SET_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_PIR);
                                        }
                                        else
                                        {
                                            CLR_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_PIR);
                                        }
                                    }
                                }
                            }

                            if (pstFuncSwitch->RedBlueLightEnable)
                            {
                                mapType.erase(IpcSysJsonPara::JST_EFT_PIR); 
                                mapType.insert(std::pair<int, std::string>(IpcSysJsonPara::JST_EFT_PIR, "EnforcerLight"));

                                if (rep.FindMember(ndEnforcerLightLinkage, nValue, &objChannel))
                                {
                                    if (nValue)
                                    {
                                        SET_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_PIR);
                                    }
                                    else
                                    {
                                        CLR_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_PIR);
                                    }
                                }     
                            }

                            if (pstFuncSwitch->AudioAlarmFlag && rep.FindMember(ndSirenLinkage, nValue, &objChannel))
                            {
                                if (nValue)
                                {
                                    SET_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_PIR);
                                }
                                else
                                {
                                    CLR_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_PIR);
                                }
                            }

#ifdef _SUPPORT_EVENTPUSH_
                            if (rep.FindMember(ndHttpListening, nValue, &objChannel))
                            {
                                stEventParam[ch].LinkagePushSwitch[14] = (RS_U8)nValue;
                            }
#endif

                            initScheduleType(mapType, ndType);
                            const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);
                            if (bFind && categoryArray.IsArray())
                            {
                                for (unsigned int k = 0; k < categoryArray.Size(); k++)
                                {
                                    const hl::json::Value &objCategory = categoryArray[k];

                                    int as32Type = 0;
                                    if (rep.FindMember(ndType, nValue, &objCategory))
                                    {
                                        as32Type = nValue;
                                    }

                                    unsigned char u8Schedule[8][48]{};
                                    unsigned char u8ScheduleBp[8][48]{};

                                    const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objCategory);
                                    if (bFind && weekArray.IsArray() && (weekArray.Size() == 7))
                                    {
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
                                    }
                                    pIpcJParmManage().GetScheduleParameter(as32Type, u8ScheduleBp, ch);
                                    if(memcmp(u8Schedule, u8ScheduleBp, sizeof(u8Schedule)))
                                    {
                                        pIpcJParmManage().SetScheduleParameter(as32Type, u8Schedule, ch, true);
                                    }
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

            if (memcmp(stMotionPirParam, stMotionPirParamBp, sizeof(stMotionPirParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, stMotionPirParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, stMotionPirParamBp, stMotionPirParam, u32ChnParamBit);
            }

#ifdef _SUPPORT_EVENTPUSH_
            if (memcmp(stEventParam, stEventParamBp, sizeof(stEventParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam, u32ChnParamBit, false);

                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    if (stMotionPirParamBp[s32Chn].MotionPirSwitch != stMotionPirParam[s32Chn].MotionPirSwitch)
                    {
                        AlarmeventPush::Instance()->statusChangeFlag = true;
                        break;
                    }
                }
            }
#endif

             
            if (u32ChnParamBit)
            {
                if ((pstFuncSwitch->FloodLightFlag) ||
                    (pstFuncSwitch->RedBlueLightEnable) ||
                    (pstFuncSwitch->AudioAlarmFlag))
                {
                    LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_PIR_E);
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangePIRConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_PIR);
    }

    void action_getPIRConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_PIR);
    }

    void action_setPIRConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_PIR);
    }

	bool getAlarmSwitch(int type,int ch)
    {
		switch(type)
		{
			case IpcSysJsonPara::COMBINATIONALARM_MOTION:
			{
				const IpcSysJsonPara::MotionParam_t *pstMotionParam = NULL;
            	GetStructPtrM(pstMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
        		return pstMotionParam[ch].MotionSwitch ? true : false;
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_IO:
			{
				 const IpcSysJsonPara::IOParam_t *pstIOParam = NULL;
           		 GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
            	 return pstIOParam[ch].IoAlarmSet ? false : true;
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_LCD:
			{
				const IpcSysJsonPara::PerimeterLineParam_t *pstLCDParam = NULL;
            	GetStructPtrM(pstLCDParam, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
            	return pstLCDParam[ch].ChnSwitch ? true : false;
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_SOD:
			{
				const IpcSysJsonPara::OscParam_t *pstOSCParam = NULL;
            	GetStructPtrM(pstOSCParam, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);
				return pstOSCParam[ch].ChnSwitch ? true : false;
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_PDVD:
			{
				const IpcSysJsonPara::PDFDCCParam_t *pstPDParam = NULL;
           		GetStructPtrM(pstPDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);
				return pstPDParam[ch].ChnSwitch ? true : false;
            
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_MULTITYPE:
			{
				const IpcSysJsonPara::MultiTypeRecParam_t *pstMTRParam = NULL;
           		GetStructPtrM(pstMTRParam, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);
				return pstMTRParam[ch].ChnSwitch ? true : false;
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_FD:
			{
				const IpcSysJsonPara::PDFDCCParam_t *pstFDParam = NULL;
           		GetStructPtrM(pstFDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
				return pstFDParam[ch].ChnSwitch ? true : false;
						
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_CC:
			{
				const IpcSysJsonPara::PDFDCCParam_t *pstCCParam = NULL;
           		GetStructPtrM(pstCCParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);
				return pstCCParam[ch].ChnSwitch ? true : false;
            
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_VT:
			{
				const IpcSysJsonPara::ODParam_t *pstODParam = NULL;
            	GetStructPtrM(pstODParam, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
            	return pstODParam[ch].ODSwitch ? true : false;
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_LPD:
			{
				const IpcSysJsonPara::LPDParam_t *pstLPDParam = NULL;
				GetStructPtrM(pstLPDParam, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);
				return pstLPDParam[ch].ChnSwitch ? true : false;		
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_RSD:
			{
				const IpcSysJsonPara::RSDParam_t *pstRSDParam = NULL;
           		GetStructPtrM(pstRSDParam, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);
				return pstRSDParam[ch].ChnSwitch ? true : false;
            
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_SOUND:
			{
				const IpcSysJsonPara::SoundDetectionParam_t *pstSDParam = NULL;
            	GetStructPtrM(pstSDParam, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);
            	return pstSDParam[ch].AudioAlarmSwitch ? true : false;
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_ITS:
			{
				const IpcSysJsonPara::IntrusionParam_t *pstIntrusionParam = NULL;
            	GetStructPtrM(pstIntrusionParam, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);
				return pstIntrusionParam[ch].ChnSwitch ? true : false;		
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_REN:
			{
				const IpcSysJsonPara::RegionEnterExitParam_t *pstRegionEntParam = NULL;
            	GetStructPtrM(pstRegionEntParam, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);
            	return pstRegionEntParam[ch].ChnSwitch ? true : false;		
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_RET:
			{
				const IpcSysJsonPara::RegionEnterExitParam_t *pstRegionExtParam = NULL;
            	GetStructPtrM(pstRegionExtParam, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);
				return pstRegionExtParam[ch].ChnSwitch ? true : false;
			}
				break;
			case IpcSysJsonPara::COMBINATIONALARM_QD:
			{
				const IpcSysJsonPara::CDQDParam_t *pstQDParam = NULL;
            	GetStructPtrM(pstQDParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);
            	return pstQDParam[ch].ChnSwitch ? true : false;
			}
				break;
		}
		return true;
	}

    void action_CombinationAlarmConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid, ACTION_TYPE type)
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

        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
    
        ApiArrayNode ndCombinationInfoList("combined_alarm_info", 0, MAX_COMBINEDALARM_NUM);
        ApiObjectNode ndCombinationInfoListItems("");

        ApiRangeNode<int> ndSerialNumber("serial_number", 1, MAX_COMBINEDALARM_NUM);
        ApiRangeNode<string> ndCustomizedAlarmName("customized_alarm_name",0,63);
        ApiNode<bool> ndSwitchAlarm("switch_alarm");
        ApiFixedNode<string, 4> ndAlarmOutTime("latch_time", list_of("5")("10")("20")("30"), false, 0);

        ApiArrayNode ndConfigureList("combination_configure",0,MAX_COMBINEDALARM_OPTION_NUM);
        ApiObjectNode ndConfigureListItems("");
        ApiRangeNode<int> ndSerialNumber2("serial_number2", 1, MAX_COMBINEDALARM_OPTION_NUM);
        ApiFixedNode<string, 16> ndAlarmType("alarm_type", list_of("com_motion")("com_io")("com_lcd")("com_sod")("com_pdvd")("com_fd")("com_cc")("com_cd")\
        ("com_qd")("com_lpd")("com_rsd")("com_sound")("com_vt")("com_its")("com_ren")("com_ret"), false, 0);
		ApiObjectNode ndComMotion("com_motion");
		ApiObjectNode ndComIo("com_io");
		ApiObjectNode ndComLcd("com_lcd");
		ApiObjectNode ndComSod("com_sod");
		ApiObjectNode ndComPdvd("com_pdvd");
		ApiObjectNode ndComFd("com_fd");
		ApiObjectNode ndComCC("com_cc");
		ApiObjectNode ndComCd("com_cd");
		ApiObjectNode ndComQd("com_qd");
		ApiObjectNode ndComLpd("com_lpd");
		ApiObjectNode ndComRsd("com_rsd");
		ApiObjectNode ndComSound("com_sound");
		ApiObjectNode ndComVt("com_vt");
		ApiObjectNode ndComIts("com_its");
		ApiObjectNode ndComRen("com_ren");
		ApiObjectNode ndComRet("com_ret");
        ApiFixedNode<string, MAX_CHN_NUM> ndAlarmSource("alarm_source");
        initChannelNode(ndAlarmSource, 0, MAX_CHN_NUM);
        ApiArrayNode ndAlarmOutManage("alarm_out", 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, MAX_ALARMIO_GROUPNUM> ndAlarmChnItem("");
        initLocalNode(ndAlarmChnItem, 0, pstFuncSwitch->u8IOAlarmOutNum);

		ApiNode<bool> ndConfigureState("configure_state");

        ApiNode<bool> ndRecordSwitch("record_enable");
        ApiFixedNode<string, 5> ndRecordDelayTime("post_recording", list_of("0")("5")("10")("20")("30"), list_of(254)(0)(1)(2)(3));

		ApiArrayNode ndRecordChannel("record_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndRecordChannelItem("");
        initChannelNode(ndRecordChannelItem, 0, MAX_CHN_NUM);
        //ApiArrayNode ndNormalLinkage("normal_linkage",0,8);
        ApiObjectNode ndNormalLinkage("normal_linkage");
        ApiObjectNode ndNormalLinkageItems("");
        ApiNode<bool> ndEmailLink("send_email");
		ApiNode<bool> ndStatu("customized_alarm_state");

#if 0 // (MAX_CHN_NUM > 1)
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
#else
        ApiNode<bool> ndEnFtpPicUpload("ftp_picture_upload");
        ApiNode<bool> ndCloudPicSwitch("picture_to_cloud");
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiNode<bool> ndFtpVdSwitch("ftp_video_upload");
        ApiNode<bool> ndCloudVdSwitch("video_to_cloud");
#endif
#endif

        ApiNode<bool> ndFloodlightLinkage("light_linkage");
        ApiNode<bool> ndEnforcerLightLinkage("enforcerlight_linkage");
        ApiNode<bool> ndSirenLinkage("siren_linkage");

#ifdef _SUPPORT_EVENTPUSH_
        ApiNode<bool> ndHttpListening("http_listening");
#endif

		ApiNode<bool> ndDeterrenceLinkage("deterrence");

		ApiArrayNode ndtypeErr("type_source_err", 0, MAX_COMBINEDALARM_NUM);


        if (type == ACTION_RANGE)
        {
            bool bFind = false;
            
            hl::json::Value &pCombinedInfo = rep.AddMemberRange(ndCombinationInfoList);
            hl::json::Value &jvCombinationInfoListItems= rep.AddItemsMemberRange(ndCombinationInfoListItems, &pCombinedInfo);
            
            rep.AddMemberRange(ndSerialNumber,&jvCombinationInfoListItems);
            rep.AddMemberRange(ndCustomizedAlarmName,&jvCombinationInfoListItems);
            rep.AddMemberRange(ndSwitchAlarm,&jvCombinationInfoListItems);
			rep.AddMemberRange(ndStatu,&jvCombinationInfoListItems);
			if (pstFuncSwitch->u8IOAlarmOutNum)
			{
    			rep.AddMemberRange(ndAlarmOutTime,&jvCombinationInfoListItems);
// #ifdef _SUPPORT_THERMAL_
//                     if (pstFuncSwitch->u8IOAlarmOutNum == 1)
//                     {
//                         ndAlarmOutManage.SetSingleDefaultValue(true);

//                     }
//                     else
//                     {
//                         rep.AddMemberRange(ndAlarmOutManage, ndAlarmChnItem, &jvCombinationInfoListItems);
//                     }
// #else
                rep.AddMemberRange(ndAlarmOutManage, ndAlarmChnItem, &jvCombinationInfoListItems);
// #endif
             }

            hl::json::Value &jvConfigureList = rep.AddMemberRange(ndConfigureList, &jvCombinationInfoListItems);
            hl::json::Value &jvConfigureListItems = rep.AddItemsMemberRange(ndConfigureListItems, &jvConfigureList);
            rep.AddMemberRange(ndSerialNumber2,&jvConfigureListItems);
			rep.AddMemberRange(ndConfigureState,&jvConfigureListItems);
            rep.AddMemberRange(ndAlarmType,&jvConfigureListItems);

			hl::json::Value &jvmotionItem = rep.AddMemberRange(ndComMotion, &jvConfigureListItems);
			rep.AddItemsMemberRange(ndAlarmSource, &jvmotionItem);

			if(pstFuncSwitch->u8IOAlarmOutNum)
			{
				hl::json::Value &jvIoItem = rep.AddMemberRange(ndComIo, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvIoItem);

			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
			{
				hl::json::Value &jvLcdItem = rep.AddMemberRange(ndComLcd, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvLcdItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
            {
           		 hl::json::Value &jvSodItem = rep.AddMemberRange(ndComSod, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvSodItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
            {
           		hl::json::Value &jvPDItem = rep.AddMemberRange(ndComPdvd, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvPDItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
            {
           		 hl::json::Value &jvFdItem = rep.AddMemberRange(ndComFd, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvFdItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
            {
           		 hl::json::Value &jvCCItem = rep.AddMemberRange(ndComCC, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvCCItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
            {
           		 hl::json::Value &jvCDItem = rep.AddMemberRange(ndComCd, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvCDItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
            {
           		 hl::json::Value &jvQdItem = rep.AddMemberRange(ndComQd, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvQdItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
            {
           		 hl::json::Value &jvLpdItem = rep.AddMemberRange(ndComLpd, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvLpdItem);
			}
			if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
            {
           		 hl::json::Value &jvRsdItem = rep.AddMemberRange(ndComRsd, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvRsdItem);
			}
			if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
			{
				hl::json::Value &jvSoundItem = rep.AddMemberRange(ndComSound, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvSoundItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
            {
           		 hl::json::Value &jvOdItem = rep.AddMemberRange(ndComVt, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvOdItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
            {
           		 hl::json::Value &jvItsItem = rep.AddMemberRange(ndComIts, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvItsItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
            {
           		 hl::json::Value &jvRenItem = rep.AddMemberRange(ndComRen, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvRenItem);
			}
			if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
            {
           		 hl::json::Value &jvRetItem = rep.AddMemberRange(ndComRet, &jvConfigureListItems);
				rep.AddItemsMemberRange(ndAlarmSource, &jvRetItem);
			}
			

            if (pstFuncSwitch->RecToFileEnable)
            {	
                rep.AddMemberRange(ndRecordSwitch, &jvCombinationInfoListItems);

                rep.AddMemberRange(ndRecordDelayTime, &jvCombinationInfoListItems);
				hl::json::Value &jvRecordList = rep.AddMemberRange(ndRecordChannel, &jvCombinationInfoListItems);;
				rep.AddItemsMemberRange(ndRecordChannelItem, &jvRecordList);
            }
            hl::json::Value &jvNormalLinkage = rep.AddMemberRange(ndNormalLinkage, &jvCombinationInfoListItems);
            if (pstFuncSwitch->EmailEnable)
            {
                rep.AddItemsMemberRange(ndEmailLink, &jvNormalLinkage);
            }

            if (pstFuncSwitch->FtpEnable)
            {
#if 0//(MAX_CHN_NUM > 1)
                rep.AddMemberRange(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, &jvNormalLinkageItems);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                rep.AddMemberRange(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, &jvNormalLinkageItems);
#endif
#else
                rep.AddItemsMemberRange(ndEnFtpPicUpload, &jvNormalLinkage);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                rep.AddItemsMemberRange(ndFtpVdSwitch, &jvNormalLinkage);
#endif
#endif
            }

             if (pstFuncSwitch->DropBoxEnable)
            {
#if 0//(MAX_CHN_NUM > 1)
                rep.AddMemberRange(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, &jvNormalLinkageItems);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                if (pstFuncSwitch->RecToFileEnable)
                {
                    rep.AddMemberRange(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, &jvNormalLinkageItems);
                }
#endif
#else
                rep.AddItemsMemberRange(ndCloudPicSwitch, &jvNormalLinkage);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                if (pstFuncSwitch->RecToFileEnable)
                {
                    rep.AddItemsMemberRange(ndCloudVdSwitch, &jvNormalLinkage);
                }
#endif
#endif
            }
            
            if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag || pstFuncSwitch->RedBlueLightEnable)
            {
				rep.AddItemsMemberRange(ndDeterrenceLinkage, &jvNormalLinkage);
            }

#ifdef _SUPPORT_EVENTPUSH_
            rep.AddItemsMemberRange(ndHttpListening, &jvNormalLinkage);
#endif
			

        }
        else if(type == ACTION_GET)
        {
            const IpcSysJsonPara::CombinationAlarm_Param_t *pstCombinationAlarmParam = NULL;
            GetStructPtrM(pstCombinationAlarmParam, IpcSysJsonPara::CombinationAlarm_Param_t, IpcSysJsonPara::TYPE_ALARM_COMBINED);

           
            bool bFind = false;
            hl::json::Value *pCombinedInfo = &(rep.FindRespondMember(ndCombinationInfoList, bFind));
            if (!bFind)
            {
                hl::json::Value objCombinedInfo(hl::json::kArrayType);
                hl::json::Value &retValue = rep.AddMember(ndCombinationInfoList, objCombinedInfo);
                if (retValue != rep.GetData())
                {
                    pCombinedInfo = &retValue;
                }
            }

            for(int count = 0;count <MAX_COMBINEDALARM_NUM;count++)
            {
                hl::json::Value jvCombinationAlarmListObj(hl::json::kObjectType);
                rep.AddMember(ndSerialNumber,count+1,&jvCombinationAlarmListObj);
                string name = pstCombinationAlarmParam[count].CustomizedName;
               
                rep.AddMember(ndCustomizedAlarmName,name,&jvCombinationAlarmListObj);
                rep.AddMember(ndSwitchAlarm,pstCombinationAlarmParam[count].AlarmSwitch,&jvCombinationAlarmListObj);
				rep.AddMember(ndStatu,pstCombinationAlarmParam[count].StatusFlag,&jvCombinationAlarmListObj);
                hl::json::Value jvConfigureListArr(hl::json::kArrayType);
                for(int count_opt = 0; count_opt < MAX_COMBINEDALARM_OPTION_NUM;count_opt++)
                {
                    hl::json::Value jvConfigureListObj(hl::json::kObjectType);
                    rep.AddMember(ndSerialNumber2,count_opt+1,&jvConfigureListObj);
                    rep.AddMember(ndAlarmType,pstCombinationAlarmParam[count].AlarmType[count_opt],&jvConfigureListObj);
                    rep.AddMember(ndAlarmSource,pstCombinationAlarmParam[count].AlarmSource[count_opt],&jvConfigureListObj);
					rep.AddMember(ndConfigureState,pstCombinationAlarmParam[count].ConfigureState[count_opt],&jvConfigureListObj);
                    rep.AddMember(ndConfigureListItems, jvConfigureListObj, &jvConfigureListArr);
                }

                if(jvConfigureListArr.Size() > 0)
                {
                    rep.AddMember(ndConfigureList, jvConfigureListArr, &jvCombinationAlarmListObj);
                }
                if (pstFuncSwitch->u8IOAlarmOutNum)
                {
                    hl::json::Value AlarmOutManage(hl::json::kArrayType);

                    for (int i = 0; i < pstFuncSwitch->u8IOAlarmOutNum; i++)
                    {
                        if (CHK_BIT(&pstCombinationAlarmParam[count].AlarmOutManager, i))
                        {
                           rep.AddMember(ndAlarmChnItem, i, &AlarmOutManage);
                        }
                    }

                    rep.AddMember(ndAlarmOutManage, AlarmOutManage, &jvCombinationAlarmListObj);
                    rep.AddMember(ndAlarmOutTime, pstCombinationAlarmParam[count].AlarmOutTime, &jvCombinationAlarmListObj);
                }

                if (pstFuncSwitch->RecToFileEnable)
                {
                    rep.AddMember(ndRecordSwitch,pstCombinationAlarmParam[count].RecordSwitch,&jvCombinationAlarmListObj);
                    rep.AddMember(ndRecordDelayTime, pstCombinationAlarmParam[count].RecordDelayTime, &jvCombinationAlarmListObj);
					hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                         rep.AddMember(ndRecordChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndRecordChannel, ndRecordChannelItem, jvChnArray, &jvCombinationAlarmListObj);
				}

                hl::json::Value jvNormalLinkageObj(hl::json::kObjectType);
                if (pstFuncSwitch->EmailEnable)
                {
                    rep.AddMember(ndEmailLink, pstCombinationAlarmParam[count].EmailLink, &jvNormalLinkageObj);
                }

                if (pstFuncSwitch->FtpEnable)
                {
#if 0// (MAX_CHN_NUM > 1)
                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        // if (CHK_BIT(&pstCombinationAlarmParam[ch].FtpUploadSwitch, j))
                        //     rep.AddMember(ndFtpPicUploadChannelItem, j, &jvChnArray);
                            rep.AddMember(ndFtpPicUploadChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, jvChnArray, &jvNormalLinkageObj);

#ifdef _SUPPORT_VIDEO_UPLOAD_
                    hl::json::Value jvChnArray1(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        // if (CHK_BIT(&pstCombinationAlarmParam[ch].FtpVdUploadSwitch, j))
                        //     rep.AddMember(ndFtpVdUploadChannelItem, j, &jvChnArray1);
                            rep.AddMember(ndFtpVdUploadChannelItem, j, &jvChnArray1);
                    }
                    rep.AddMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, jvChnArray1, &jvNormalLinkageObj);
#endif
#else
                    rep.AddMember(ndEnFtpPicUpload, pstCombinationAlarmParam[count].FtpUploadSwitch , &jvNormalLinkageObj);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    rep.AddMember(ndFtpVdSwitch, pstCombinationAlarmParam[count].FtpVdUploadSwitch, &jvNormalLinkageObj);
#endif
#endif
                }

                if (pstFuncSwitch->DropBoxEnable)
                {
#if 0 //(MAX_CHN_NUM > 1)
                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        // if (CHK_BIT(&pstCombinationAlarmParam[ch].CloudSwitch, j))
                        //     rep.AddMember(ndCloudPicUploadChannelItem, j, &jvChnArray);
                        rep.AddMember(ndCloudPicUploadChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, jvChnArray, &jvNormalLinkageObj);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        hl::json::Value jvChnArray1(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            // if (CHK_BIT(&pstCombinationAlarmParam[ch].CloudVdSwitch, j))
                            //     rep.AddMember(ndCloudVdUploadChannelItem, j, &jvChnArray1);
                                rep.AddMember(ndCloudVdUploadChannelItem, j, &jvChnArray1);
                        }
                        rep.AddMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, jvChnArray1, &jvNormalLinkageObj);
                    }
#endif
#else
                    rep.AddMember(ndCloudPicSwitch, pstCombinationAlarmParam[count].CloudSwitch, &jvNormalLinkageObj);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                         rep.AddMember(ndCloudVdSwitch, pstCombinationAlarmParam[count].CloudVdSwitch, &jvNormalLinkageObj);
                    }
#endif
#endif
                }

                if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag || pstFuncSwitch->RedBlueLightEnable)
                {
                     rep.AddMember(ndDeterrenceLinkage, pstCombinationAlarmParam[count].DeterrenSwitch, &jvNormalLinkageObj);
                }


#ifdef _SUPPORT_EVENTPUSH_
				rep.AddMember(ndHttpListening, pstCombinationAlarmParam[count].EventPushSwitch, &jvNormalLinkageObj);
                
#endif
                rep.AddMember(ndNormalLinkage, jvNormalLinkageObj, &jvCombinationAlarmListObj);
                rep.AddMember(ndCombinationInfoListItems, jvCombinationAlarmListObj, pCombinedInfo);
            }
            
      
        }
        else if(type == ACTION_SET)
        {
            IpcSysJsonPara::CombinationAlarm_Param_t stCombinationAlarm[MAX_COMBINEDALARM_NUM],stCombinationAlarmBp[MAX_COMBINEDALARM_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_COMBINED, stCombinationAlarm);
            rs_memcpy_s(stCombinationAlarmBp, sizeof(stCombinationAlarm), stCombinationAlarm, sizeof(stCombinationAlarm));

            int nValue;
            string sValue;
            bool bFind = false ,setFlag = true;
            httpoptlog::WebEventOptLog optlog(NET_CLT_MDSET, atoi(user_name.c_str()), remoteip);
			
            const hl::json::Value &jvCombinationAlarmListArr = rep.FindMember(ndCombinationInfoList, bFind);
            if(bFind && jvCombinationAlarmListArr.IsArray())
            {
                for(int i = 0;i < jvCombinationAlarmListArr.Size(); ++i)
                {
                    const hl::json::Value &jvCombinationAlarmListObj = jvCombinationAlarmListArr[i];
                    if(rep.FindMember(ndCustomizedAlarmName,sValue,&jvCombinationAlarmListObj))
                    {
                    	rs_memset_s(stCombinationAlarm[i].CustomizedName, sizeof(stCombinationAlarm[i].CustomizedName), 0, sizeof(stCombinationAlarm[i].CustomizedName));
                        rs_memcpy_s(stCombinationAlarm[i].CustomizedName,sizeof(stCombinationAlarm[i].CustomizedName),sValue.c_str(),sValue.size());
                    }

                    if(rep.FindMember(ndSwitchAlarm,nValue,&jvCombinationAlarmListObj))
                    {
                        stCombinationAlarm[i].AlarmSwitch = (RS_U16)nValue;
                    }

					if(rep.FindMember(ndStatu,nValue,&jvCombinationAlarmListObj))
                    {
                        stCombinationAlarm[i].StatusFlag = (RS_U8)nValue;
                    }

                    if (pstFuncSwitch->u8IOAlarmOutNum)
                    {
                        if (rep.FindMember(ndAlarmOutTime, nValue, &jvCombinationAlarmListObj))
                        {
                            stCombinationAlarm[i].AlarmOutTime = nValue;
                        }
                         list<int> lstAlarmOutManage;
                        if (rep.FindMember(ndAlarmOutManage, ndAlarmChnItem, lstAlarmOutManage, &jvCombinationAlarmListObj))
                        {
                            stCombinationAlarm[i].AlarmOutManager = 0;
                            for (BOOST_AUTO(ptr, lstAlarmOutManage.begin()); ptr != lstAlarmOutManage.end(); ptr++)
                            {
                                SET_BIT(&stCombinationAlarm[i].AlarmOutManager, *ptr);
                            }
                        }
                    }

                    bFind = false;
                    const hl::json::Value &jvConfigureListArr = rep.FindMember(ndConfigureList, bFind, &jvCombinationAlarmListObj);
					hl::json::Value errArray(hl::json::kArrayType);
                    if(bFind && jvConfigureListArr.IsArray())
                    {
                        for(int j = 0;j < jvConfigureListArr.Size(); ++j)
                        {
                            const hl::json::Value &jvConfigureListItemObj = jvConfigureListArr[j];
                            if (rep.FindMember(ndAlarmType, nValue, &jvConfigureListItemObj))
                            {
                                stCombinationAlarm[i].AlarmType[j] = nValue;
                            }

                            if (rep.FindMember(ndAlarmSource, nValue, &jvConfigureListItemObj))
                            {
                                stCombinationAlarm[i].AlarmSource[j] = nValue;
                            }

							if (rep.FindMember(ndConfigureState, nValue, &jvConfigureListItemObj))
                            {
                                stCombinationAlarm[i].ConfigureState[j] = nValue;
                            }
							if(!getAlarmSwitch(stCombinationAlarm[i].AlarmType[j], stCombinationAlarm[i].AlarmSource[j]) && stCombinationAlarm[i].ConfigureState[j])
							{
								hl::json::Value errObj(hl::json::kObjectType);
								rep.AddMember(ndAlarmType,stCombinationAlarm[i].AlarmType[j],&errObj);
								rep.AddMember(ndAlarmSource,stCombinationAlarm[i].AlarmSource[j],&errObj);
								rep.AddMember(ndConfigureListItems,errObj,&errArray);
								setFlag = false;
								
							}
                        }

                    }
					if(errArray.Size() && !setFlag)
					{
						return rep.AdderrInfo("type_source_err",errArray);

					}
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        if (rep.FindMember(ndRecordDelayTime, nValue, &jvCombinationAlarmListObj))
                        {
                            stCombinationAlarm[i].RecordDelayTime = (RS_U8)nValue;
                        }
                        if(rep.FindMember(ndRecordSwitch,nValue,&jvCombinationAlarmListObj))
                        {
                            stCombinationAlarm[i].RecordSwitch = (RS_U8)nValue;
                        }
                    }
                
                    bFind = false;
                    const hl::json::Value &jvNormalLinkageobj = rep.FindMember(ndNormalLinkage, bFind, &jvCombinationAlarmListObj);
                    if (bFind && jvNormalLinkageobj.IsObject())
                    {
                        if (pstFuncSwitch->EmailEnable && rep.FindMember(ndEmailLink, nValue, &jvNormalLinkageobj))
                        {
                            stCombinationAlarm[i].EmailLink = nValue;
                        }

                     if (pstFuncSwitch->FtpEnable)
                    {
#if 0 //(MAX_CHN_NUM > 1)
                        std::list<int> lstFtpUploadChannel;
                        if (rep.FindMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, lstFtpUploadChannel, &jvNormalLinkageobj))
                        {
                            stCombinationAlarm[ch].FtpUploadSwitch = 0;
                            for (BOOST_AUTO(ptr, lstFtpUploadChannel.begin()); ptr != lstFtpUploadChannel.end(); ptr++)
                            {
                                SET_BIT(&stCombinationAlarm[ch].FtpUploadSwitch, *ptr);
                            }
                        }
#else
                        if (rep.FindMember(ndEnFtpPicUpload, nValue, &jvNormalLinkageobj))
                        {
                            stCombinationAlarm[i].FtpUploadSwitch = nValue;
                        }
#endif
                    }

                    if (pstFuncSwitch->FtpEnable)
                    {
#if 0 //(MAX_CHN_NUM > 1)
                        std::list<int> lstFtpVdUploadChannel;
                        if (rep.FindMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, lstFtpVdUploadChannel, &jvNormalLinkageobj))
                        {
                            stCombinationAlarm[ch].FtpVdUploadSwitch = 0;
                            for (BOOST_AUTO(ptr, lstFtpVdUploadChannel.begin()); ptr != lstFtpVdUploadChannel.end(); ptr++)
                            {
                                SET_BIT(&stCombinationAlarm[ch].FtpVdUploadSwitch, *ptr);
                            }
                        }
#else
						#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (rep.FindMember(ndFtpVdSwitch, nValue, &jvNormalLinkageobj))
                        {
                            stCombinationAlarm[i].FtpVdUploadSwitch = (RS_U8)nValue;
                        }
						#endif
#endif
                    }

                    if (pstFuncSwitch->DropBoxEnable)
                {
#if 0 //(MAX_CHN_NUM > 1)
                    std::list<int> lstCloudPicChannel;
                    if (rep.FindMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, lstCloudPicChannel, &jvNormalLinkageobj))
                    {
                        stCombinationAlarm[ch].CloudSwitch = 0;
                        for (BOOST_AUTO(ptr, lstCloudPicChannel.begin()); ptr != lstCloudPicChannel.end(); ptr++)
                        {
                            SET_BIT(&stCombinationAlarm[ch].CloudSwitch, *ptr);
                        }
                    }
#else
                    if (rep.FindMember(ndCloudPicSwitch, nValue, &jvNormalLinkageobj))
                    {
                        stCombinationAlarm[i].CloudSwitch = nValue;
                    }
#endif
					#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (rep.FindMember(ndCloudVdSwitch, nValue, &jvNormalLinkageobj))
                    {
                        stCombinationAlarm[i].CloudVdSwitch = nValue;
                    }
					#endif
                }

                if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag || pstFuncSwitch->RedBlueLightEnable)
                {
					if (rep.FindMember(ndDeterrenceLinkage, nValue, &jvNormalLinkageobj))
                    {
                        stCombinationAlarm[i].DeterrenSwitch = nValue;
                    }
                }
#ifdef _SUPPORT_EVENTPUSH_
	            if (rep.FindMember(ndHttpListening, nValue, &jvNormalLinkageobj))
	            {
	            		stCombinationAlarm[i].EventPushSwitch = nValue;
	            }
#endif
               }
               }
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }
			if (memcmp(stCombinationAlarm, stCombinationAlarmBp, sizeof(stCombinationAlarm)))
            {
            	unsigned int u32ChnParamBit = 1;
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_COMBINED, stCombinationAlarm, u32ChnParamBit, true);
			}
        }

        return rep.SetRespond(1);
    }

    void action_rangeCombinationAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_CombinationAlarm);
    }

    void action_getCombinationAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_CombinationAlarm);
    }

	void action_setCombinationAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_CombinationAlarm);
    }

    int getAlarmLinkageDeteType(std::string schedule_type)
    {
        if (schedule_type == "Motion")
            return DETERRENCE_MD;
        if (schedule_type == "IO")
            return DETERRENCE_IO;
        if (schedule_type == "PIR")
            return DETERRENCE_PIR;
        if (schedule_type == "LCD")
            return DETERRENCE_LCD;
        if (schedule_type == "SOD")
            return DETERRENCE_SOD;
        if (schedule_type == "CC")
            return DETERRENCE_CC;
        if (schedule_type == "FD")
            return DETERRENCE_FD;
        if (schedule_type == "PVD")
            return DETERRENCE_PD;
        if (schedule_type == "PID")
            return DETERRENCE_PID;
        if (schedule_type == "CD")
            return DETERRENCE_CD;
        if (schedule_type == "QD")
            return DETERRENCE_QD;
        if (schedule_type == "LPD")
            return DETERRENCE_LPD;
        if (schedule_type == "RSD")
            return DETERRENCE_RSD;
        if (schedule_type == "VT")
            return DETERRENCE_VT;
        if (schedule_type == "Intrusion")
            return DETERRENCE_INTRUSION;
        if (schedule_type == "RegionEntrance")
            return DETERRENCE_REGIONENTRANCE;
        if (schedule_type == "RegionExiting")
            return DETERRENCE_REGIONEXITING;
        if (schedule_type == "MultiTypeRecognition")
            return DETERRENCE_MULTITYPE;

        return DETERRENCE_MAX;
    }

    void initAlarmLinkageNode(int s32Chn, ApiFixedNode<string, 18> &ndScheduleType, int s32LinkageType)
    {
        ndScheduleType.Clear();
        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_MD))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("Motion", IpcSysJsonPara::JST_FLT_MOTION);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("Motion", IpcSysJsonPara::JST_SRN_MOTION);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("Motion", IpcSysJsonPara::JST_EFT_MOTION);
            }
        }
#endif

        if (pstFuncSwitch->u8IOAlarmInNum)
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("IO", IpcSysJsonPara::JST_FLT_IO);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("IO", IpcSysJsonPara::JST_SRN_IO);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("IO", IpcSysJsonPara::JST_EFT_IO);
            }
        }

        if (pstFuncSwitch->PirEnable)
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("PIR", IpcSysJsonPara::JST_FLT_PIR);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("PIR", IpcSysJsonPara::JST_SRN_PIR);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("PIR", IpcSysJsonPara::JST_EFT_PIR);
            }
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLFD))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("FD", IpcSysJsonPara::JST_FLT_FD);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("FD", IpcSysJsonPara::JST_SRN_FD);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("FD", IpcSysJsonPara::JST_EFT_FD);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLPD))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("PVD", IpcSysJsonPara::JST_FLT_PD);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("PVD", IpcSysJsonPara::JST_SRN_PD);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("PVD", IpcSysJsonPara::JST_EFT_PD);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_MULTITYPE))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("MultiTypeRecognition", IpcSysJsonPara::JST_FLT_MULTITYPE);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("MultiTypeRecognition", IpcSysJsonPara::JST_SRN_MULTITYPE);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("MultiTypeRecognition", IpcSysJsonPara::JST_EFT_MULTITYPE);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_PID))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("PID", IpcSysJsonPara::JST_FLT_PID);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("PID", IpcSysJsonPara::JST_SRN_PID);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("PID", IpcSysJsonPara::JST_EFT_PID);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LCD))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("LCD", IpcSysJsonPara::JST_FLT_LCD);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("LCD", IpcSysJsonPara::JST_SRN_LCD);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("LCD", IpcSysJsonPara::JST_EFT_LCD);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_SOD))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("SOD", IpcSysJsonPara::JST_FLT_SOD);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("SOD", IpcSysJsonPara::JST_SRN_SOD);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("SOD", IpcSysJsonPara::JST_EFT_SOD);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CC))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("CC", IpcSysJsonPara::JST_FLT_CC);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("CC", IpcSysJsonPara::JST_SRN_CC);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("CC", IpcSysJsonPara::JST_EFT_CC);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CD))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("CD", IpcSysJsonPara::JST_FLT_CD);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("CD", IpcSysJsonPara::JST_SRN_CD);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("CD", IpcSysJsonPara::JST_EFT_CD);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_QD))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("QD", IpcSysJsonPara::JST_FLT_QD);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("QD", IpcSysJsonPara::JST_SRN_QD);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("QD", IpcSysJsonPara::JST_EFT_QD);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("LPD", IpcSysJsonPara::JST_FLT_LPD);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("LPD", IpcSysJsonPara::JST_SRN_LPD);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("LPD", IpcSysJsonPara::JST_EFT_LPD);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_OD))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("VT", IpcSysJsonPara::JST_FLT_VT);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("VT", IpcSysJsonPara::JST_SRN_VT);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("VT", IpcSysJsonPara::JST_EFT_VT);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_INTRUSION))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("Intrusion", IpcSysJsonPara::JST_FLT_INTRUSION);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("Intrusion", IpcSysJsonPara::JST_SRN_INTRUSION);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("Intrusion", IpcSysJsonPara::JST_EFT_INTRUSION);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONENTRANCE))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("RegionEntrance", IpcSysJsonPara::JST_FLT_REGIONENTRANCE);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("RegionEntrance", IpcSysJsonPara::JST_SRN_REGIONENTRANCE);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("RegionEntrance", IpcSysJsonPara::JST_EFT_REGIONENTRANCE);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONEXITING))
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("RegionExiting", IpcSysJsonPara::JST_FLT_REGIONEXITING);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("RegionExiting", IpcSysJsonPara::JST_SRN_REGIONEXITING);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("RegionExiting", IpcSysJsonPara::JST_EFT_REGIONEXITING);
            }
        }
#endif

        if (pstFuncSwitch->SupportRSD)
        {
            if (s32LinkageType == 0)
            {
                ndScheduleType.AddValue("RSD", IpcSysJsonPara::JST_FLT_RSD);
            }
            else if (s32LinkageType == 2)
            {
                ndScheduleType.AddValue("RSD", IpcSysJsonPara::JST_SRN_RSD);
            }
            else if (s32LinkageType == 1)
            {
                ndScheduleType.AddValue("RSD", IpcSysJsonPara::JST_EFT_RSD);
            }
        }
    }

    void action_AlarmLinkageSchedule(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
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

        bool bFind = false;
        std::string Transfer;
        int nvalue = 0, s32LinkageType = -1;
        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        ApiObjectNode ndChannelInfo("channel_info");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiArrayNode ndCategory("schedule", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiFixedNode<string, 18> ndType("schedule_type");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);

        ApiFixedNode<string, 3> ndPageType("page_type", list_of("FloodLight")("EnforcerLight")("Siren"), false, 0);
        ApiNode<bool> ndSwitch("switch");
        if (!rep.FindMember(ndPageType, Transfer))
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (Transfer != "FloodLight" && Transfer != "Siren" && Transfer != "EnforcerLight")
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (Transfer == "FloodLight")
        {
            if (!pstFuncSwitch->FloodLightFlag)
            {
                return rep.SetRespond(0, "Not support FloodLight");
            }

            s32LinkageType = 0;
        }
        else if (Transfer == "Siren")
        {
            if (!pstFuncSwitch->AudioAlarmFlag)
            {
                return rep.SetRespond(0, "Not support Siren");
            }

            s32LinkageType = 2;
        }
        else if (Transfer == "EnforcerLight")
        {
            if (!pstFuncSwitch->RedBlueLightEnable)
            {
                return rep.SetRespond(0, "Not support Siren");
            }

            s32LinkageType = 1;
        }

        if (type == ACTION_RANGE)
        {
            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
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
                hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &channelItem);
                hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
                initAlarmLinkageNode(ch, ndType, s32LinkageType);
                rep.AddMemberRange(ndType, &categoryItem);
                rep.AddMemberRange(ndSwitch, &categoryItem);

                hl::json::Value &week = rep.AddMemberRange(ndWeek, &categoryItem);
                hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
                rep.AddMemberRange(ndDay, &weekItem);

                hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
                rep.AddItemsMemberRange(ndTimeItem, &time);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
            GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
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
                hl::json::Value arrMode(hl::json::kArrayType);

                initAlarmLinkageNode(ch, ndType, s32LinkageType);

                for (int n = 0; n != ndType.GetUseCount(); n++)
                {
                    int schedtype = 0;
                    if (ndType.GetSrcValueByIndex(n, schedtype))
                    {
                        unsigned char u8Schedule[8][48]{};
                        pIpcJParmManage().GetScheduleParameter(schedtype, u8Schedule, ch);

                        hl::json::Value DayArray(hl::json::kArrayType);
                        for (int i = 0; i != 7; i++)
                        {
                            hl::json::Value objDay(hl::json::kObjectType);
                            rep.AddMember(ndDay, i, &objDay);

                            hl::json::Value DataArray(hl::json::kArrayType);
                            for (int j = 0; j < 48; j++)
                            {
                                if (u8Schedule[i][j])
                                {
                                    rep.AddMember(ndTimeItem, 1, &DataArray);
                                }
                                else
                                {
                                    rep.AddMember(ndTimeItem, 0, &DataArray);
                                }
                            }

                            rep.AddMember(ndTime, DataArray, &objDay);
                            rep.AddMember(ndWeekItem, objDay, &DayArray);
                        }

                        hl::json::Value objMode(hl::json::kObjectType);
                        rep.AddMember(ndType, schedtype, &objMode);
                        ndType.GetDstValueByIndex(schedtype, Transfer);
                        int s32Type = getAlarmLinkageDeteType(Transfer);
                        if (s32LinkageType == 0) // floodlight
                        {
                            rep.AddMember(ndSwitch, CHK_BIT_UNINT(&pstDeterrenceParam[ch].FloodLightLinkSwitch, s32Type), &objMode);
                        }
                        else if (s32LinkageType == 1) // enforcerlight
                        {
                            rep.AddMember(ndSwitch, CHK_BIT_UNINT(&pstDeterrenceParam[ch].WarningLightLinkSwitch, s32Type), &objMode);
                        }
                        else if (s32LinkageType == 2) // siren
                        {
                            rep.AddMember(ndSwitch, CHK_BIT_UNINT(&pstDeterrenceParam[ch].SirenLinkSwitch, s32Type), &objMode);
                        }

                        rep.AddMember(ndWeek, DayArray, &objMode);
                        rep.AddMember(ndCategoryItem, objMode, &arrMode);
                    }
                }

                rep.AddMember(ndPageType, s32LinkageType);
                rep.AddMember(ndCategory, arrMode, &objChannel);
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            unsigned int u32ChnParamBit = 0;

            IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam[MAX_CHN_NUM], stDeterrenceParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
            rs_memcpy_s(stDeterrenceParamBp, sizeof(stDeterrenceParamBp), stDeterrenceParam, sizeof(stDeterrenceParam));

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, ch);

                        const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);
                        if (bFind && categoryArray.IsArray())
                        {
                            initAlarmLinkageNode(ch, ndType, s32LinkageType);

                            for (unsigned int k = 0; k < categoryArray.Size(); ++k)
                            {
                                const hl::json::Value &objCategory = categoryArray[k];
                                const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objCategory);
                                int schedtype = 0;
                                std::string str;

                                if (rep.FindMember(ndType, str, &objCategory))
                                {
                                    ndType.GetSrcValue(str, schedtype);

                                    if (rep.FindMember(ndSwitch, nvalue, &objCategory))
                                    {
                                        ndType.GetDstValueByIndex(schedtype, Transfer);
                                        int s32Type = getAlarmLinkageDeteType(Transfer);
                                        if (s32LinkageType == 0) // floodlight
                                        {
                                            if (nvalue)
                                            {
                                                SET_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, s32Type);
                                            }
                                            else
                                            {
                                                CLR_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, s32Type);
                                            }
                                        }
                                        else if (s32LinkageType == 1) // enforcerlight
                                        {
                                            if (nvalue)
                                            {
                                                SET_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, s32Type);
                                            }
                                            else
                                            {
                                                CLR_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, s32Type);
                                            }
                                        }
                                        else if (s32LinkageType == 2) // siren
                                        {
                                            if (nvalue)
                                            {
                                                SET_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, s32Type);
                                            }
                                            else
                                            {
                                                CLR_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, s32Type);
                                            }
                                        }
                                    }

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

                                        if (rep.HasInValidMember())
                                        {
                                            return rep.SetRespond(0, "The request data error!");
                                        }
                                        else
                                        {
                                            pIpcJParmManage().SetScheduleParameter(schedtype, u8Schedule, ch);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            if (memcmp(stDeterrenceParam, stDeterrenceParamBp, sizeof(stDeterrenceParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam, u32ChnParamBit, true);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeAlarmLinkageSchedule(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_AlarmLinkageSchedule);
    }

    void action_getAlarmLinkageSchedule(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_AlarmLinkageSchedule);
    }

    void action_setAlarmLinkageSchedule(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_AlarmLinkageSchedule);
    }

    void action_VoiceAlarmConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (((ACTION_SET == type) || (ACTION_DEFAULT == type)) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfoItem("");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, 3> ndStatus("status", list_of("Offline")("Online")("Nonsupport"), false, 0);
        ApiNode<bool> ndSirenSwitch("siren_switch");
        ApiRangeNode<int> ndSirenValue("siren_value", 1, 10); 
        ApiRangeNode<int> ndSirenTime("siren_time", 5, 180);

        static const std::string sirenOrg[] = {"Alarm1", "Alarm2"};
        ApiFixedNode<string, 5> ndSiren_type("siren_type");
        ApiRangeNode<int> ndInterval("interval_time", 0, 300); 
		
		bool arrisAudioImported[5] = {false};

#ifdef __PLATFORM_NT9856X__
        ndSiren_type.AddValue("Alarm1", 1);
#else
        for (int st = 0; st < 5; st++)
        {
            if (st < 2)
            {
                if ((st != 1) || pstFuncSwitch->AudioAlarmFlag) 
                {
                    ndSiren_type.AddValue(sirenOrg[st], st);
                }
                arrisAudioImported[st] = true;
            }
            else
            {
                if (pstFuncSwitch->AudioAlarmFlag) 
                {
                    if (MainThread::Instance()->m_SirenData.data[st - 2].size[1] == (unsigned long int)-1)
                    {
                        char str[128] = {0};
                        rs_sprintf_s(str, sizeof(str), "User-defined%d", st - 1);
                        ndSiren_type.AddValue(str, st);
                    }
                    else
                    {
                        ndSiren_type.AddValue(MainThread::Instance()->m_SirenData.data[st - 2].name, st);
                        arrisAudioImported[st] = true;
                    }
                }
            }
        }
#endif

        ApiObjectNode ndSiren_type_content("siren_type_content");
        ApiRangeNode<string> ndSiren_file_name("siren_file_name", 0, 127);
        ApiRangeNode<string> ndSiren_custom_file("siren_file", 0, 256 * 1024);
        ApiNode<bool> ndDelete_Button("delete_button");

        const std::string sirenSupportFormat[] = {".wav", ".pcm"};
        ApiFixedNode<string, 2> ndSiren_support_format("siren_support_format");
        for (int st = 0; st < 2; st++)
        {
            ndSiren_support_format.AddValue(sirenSupportFormat[st], st);
        }
        ApiRangeNode<string> ndSiren_file_type("siren_file_type", 0, 127);

        bool bFind = false;
        string Transfer = "";

        bool isnewsche = pSessionManage()->getSessionScheType(sid); 
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiObjectNode ndScheduleListItems("");
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24 * 60 - 1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24 * 60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);
        
		ApiArrayNode ndCustomImported("customize_audio_imported", 0, 5); 
		ApiNode<bool> ndItemImported("");

        if (type == ACTION_RANGE)
        {
            
            rep.AddMember(ndMaxChannel, 1);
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

            if (pstFuncSwitch->AudioAlarmFlag)
            {
                rep.AddItemsMemberRange(ndSirenSwitch, &channelItem);
                if (pstFuncSwitch->EnforcerLightEnable) 
                {
#if defined(_SDK_SC30KQ_128M_)
                    ndSirenValue.SetDefaultValue(8);
#else
                    ndSirenValue.SetDefaultValue(5);
#endif
                }
                else
                {
                    ndSirenValue.SetDefaultValue(5);
                }
                rep.AddItemsMemberRange(ndSirenValue, &channelItem, "", "", AutoReply::MODE_R, true, true);
                ndSirenTime.SetDefaultValue(10);
                rep.AddItemsMemberRange(ndSirenTime, &channelItem, "", "", AutoReply::MODE_R, true, true);
                rep.AddItemsMemberRange(ndSiren_custom_file, &channelItem);
                rep.AddItemsMemberRange(ndSiren_type, &channelItem);
                rep.AddItemsMemberRange(ndSiren_file_name, &channelItem);

                rep.AddItemsMemberRange(ndSiren_file_type, &channelItem);
#ifdef __PLATFORM_NT9856X__
                rep.AddItemsMemberRange(ndInterval, &channelItem);
#endif
                rep.AddItemsMemberRange(ndSiren_support_format, &channelItem, "", "", AutoReply::MODE_R, true, true);
            }

            if (isnewsche)
            {
                hl::json::Value &jvScheduleList = rep.AddItemsMemberRange(ndScheduleList, &channelItem);
                hl::json::Value &jvScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &jvScheduleList);
                rep.AddMemberRange(ndScheduleListItemEnable, &jvScheduleListItems);
                rep.AddMemberRange(ndStartTime, &jvScheduleListItems);
                rep.AddMemberRange(ndEndTime, &jvScheduleListItems);
                hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &jvScheduleListItems);
                rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);
            }

			hl::json::Value jvAudioDataExistArr(hl::json::kArrayType);
			{
				for (int i = 0; i < sizeof(arrisAudioImported)/sizeof(bool); i++)
				{
					rep.AddMember(ndItemImported, arrisAudioImported[i], &jvAudioDataExistArr);
				}
			}
			rep.AddMember(ndCustomImported, jvAudioDataExistArr, &channelItem);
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

            const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
            GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
            const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
            GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);

            if (pstFuncSwitch->AudioAlarmFlag)
            {
                rep.AddMember(ndSirenSwitch, pstFloodLightParam->SirenSwitch, &objChannel);
                rep.AddMember(ndSirenTime, pstFloodLightParam->SirenTime, &objChannel);
                rep.AddMember(ndSirenValue, pstVolumeParam->SirenVolume, &objChannel);

                hl::json::Value objtype(hl::json::kObjectType);
                hl::json::Value obj2(hl::json::kObjectType);
#ifdef __PLATFORM_NT9856X__
                Transfer.clear();
                Transfer = "Alarm1";
                ApiObjectNode ndSiren_type_content_info(Transfer);
                hl::json::Value obj1(hl::json::kObjectType);
                rep.AddMember(ndSiren_type_content_info, obj1, &obj2);
                Transfer = "";
#else
                for (int i = 0; i < 5; i++)
                {
                    if (i < 2)
                    {
                        ApiObjectNode ndSiren_type_content_info(sirenOrg[i]);
                        hl::json::Value obj1(hl::json::kObjectType);
                        rep.AddMember(ndSiren_type_content_info, obj1, &obj2);
                    }
                    else
                    {
                        hl::json::Value obj1(hl::json::kObjectType);
                        if (MainThread::Instance()->m_SirenData.data[i - 2].size[1] == (unsigned long int)-1) 
                        {
                            char str[128] = {0};
                            rs_sprintf_s(str, sizeof(str), "User-defined%d", i - 1);
                            Transfer.clear();
                            Transfer.append(str);

                            ApiObjectNode ndSiren_type_content_info(Transfer);
                            rep.AddMember(ndSiren_file_name, Transfer, &obj1);
                            Transfer.clear();
                            rep.AddMember(ndSiren_custom_file, Transfer, &obj1);
                            rep.AddMember(ndSiren_type_content_info, obj1, &obj2);
                        }
                        else
                        {
                            Transfer.clear();
                            Transfer = MainThread::Instance()->m_SirenData.data[i - 2].name;
                            ApiObjectNode ndSiren_type_content_info(Transfer);
                            rep.AddMember(ndDelete_Button, true, &obj1);
                            rep.AddMember(ndSiren_type_content_info, obj1, &obj2);
                        }
                    }
                }
#endif
                rep.AddMember(ndSiren_type_content, obj2, &objChannel);
                rep.AddMember(ndSiren_type, pstFloodLightParam->SirenType, &objChannel);

                if (pstFloodLightParam->SirenType >= 2)
                {
                    Transfer = MainThread::Instance()->m_SirenData.data[pstFloodLightParam->SirenType - 2].name;
                }
                else
                {
                    Transfer = "";
                }
                rep.AddMember(ndSiren_file_name, Transfer, &objChannel);
#ifdef __PLATFORM_NT9856X__
                rep.AddMember(ndInterval, pstFloodLightParam->DeterrenceInterval, &objChannel);
#endif
            }

            if (isnewsche)
            {
                unsigned int jschtype;
                std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                u8Schedule.clear();
                pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_SRN_NORMAL, u8Schedule, 0);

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
                        rep.AddMember(ndStartTime, it->_start_time, &jvScheduleListItemObj);
                        rep.AddMember(ndEndTime, it->_end_time, &jvScheduleListItemObj);
                        rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                    }
                    rep.AddMember(ndScheduleList, jvScheduleListArr, &objChannel);
                }
            }
            rep.AddMember(vcNdChannel[0], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::FloodLightParam_t stFloodLightParam[MAX_CHN_NUM], stFloodLightParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);
            rs_memcpy_s(stFloodLightParamBp, sizeof(stFloodLightParamBp), stFloodLightParam, sizeof(stFloodLightParam));

            IpcSysJsonPara::VolumeParam_t stVolumeParam, stVolumeParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
            rs_memcpy_s(&stVolumeParamBp, sizeof(stVolumeParamBp), &stVolumeParam, sizeof(stVolumeParam));

            int nValue;
            std::string Transfer;
            Transfer.clear();
            httpoptlog::WebEventOptLog optlog(NET_CLT_SIREN, atoi(user_name.c_str()), remoteip);
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);
                if (bFind && objChannel.IsObject())
                {
                    if (pstFuncSwitch->AudioAlarmFlag)
                    {
                        if (rep.FindMember(ndSirenSwitch, nValue, &objChannel))
                        {
                            stFloodLightParam[0].SirenSwitch = nValue;
                        }

                        if (rep.FindMember(ndSirenValue, nValue, &objChannel))
                        {
                            stVolumeParam.SirenVolume = nValue;
                        }

                        if (rep.FindMember(ndSirenTime, nValue, &objChannel))
                        {
                            stFloodLightParam[0].SirenTime = nValue;
                        }

#ifdef __PLATFORM_NT9856X__
                        if (rep.FindMember(ndInterval, nValue, &objChannel))
                        {
                            stFloodLightParam[0].DeterrenceInterval = nValue;
                        }
#endif

                        if (rep.FindMember(ndSiren_type, nValue, &objChannel))
                        {
#ifdef __PLATFORM_NT9856X__
                            stFloodLightParam[0].SirenType = nValue;
#else
                            if (MainThread::Instance()->m_SirenData.data[nValue - 2].size[1] == (unsigned long int)-1) 
                            {
                                return rep.SetRespond(0, "Please import file!", "file_no_exit");
                            }
                            else
                            {
                                stFloodLightParam[0].SirenType = nValue;
                            }
#endif
                        }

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

                                    if (rep.FindMember(ndStartTime, nValue, &jvScheduleListItemObj))
                                    {
                                        tmp_data._start_time = nValue;
                                    }

                                    if (rep.FindMember(ndEndTime, nValue, &jvScheduleListItemObj))
                                    {
                                        tmp_data._end_time = nValue;
                                    }
                                    u8Schedule.push_back(tmp_data);
                                }
                                for (int ch = 0; ch < MAX_CHN_NUM; ch++)
                                {
                                    u8ScheduleBp.clear();
                                    pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_SRN_NORMAL, u8ScheduleBp, ch); 
                                    if (!(u8Schedule == u8ScheduleBp))
                                    {
                                        pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_SRN_NORMAL, u8Schedule, ch, true);
                                    }
                                }
                            }
                        }

                        if (rep.HasInValidMember())
                        {
                            return rep.SetRespond(0, "The request data error!");
                        }
                    }
                }
            }

            if (memcmp(stFloodLightParam, stFloodLightParamBp, sizeof(stFloodLightParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParamBp, stFloodLightParam);
            }

            if (memcmp(&stVolumeParam, &stVolumeParamBp, sizeof(stVolumeParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVolumeParamBp, &stVolumeParam);
            }
             
            if (bFind && objChannelInfo.IsObject())
            {
                if ((pstFuncSwitch->FloodLightFlag) ||
                    (pstFuncSwitch->RedBlueLightEnable) ||
                    (pstFuncSwitch->AudioAlarmFlag))
                {
                    LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_MAX); 
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_VoiceAlarmFileConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        int nValue;
        string Transfer = "";
        string file_name = "";
        string file_type = "";
        ApiRangeNode<string> ndSiren_file_data("file_data", 0, 350 * 1024);
        ApiRangeNode<string> ndSiren_file_name("file_name", 0, 127);
        ApiRangeNode<string> ndSiren_file_type("siren_file_type", 0, 127);

        static const std::string sirenOrg[] = {"Alarm1", "Alarm2"};
        ApiFixedNode<string, 5> ndSiren_type("siren_type");
        for (int st = 0; st < 5; st++)
        {
            if (st < 2)
            {
                ndSiren_type.AddValue(sirenOrg[st], st);
            }
            else
            {
                if (MainThread::Instance()->m_SirenData.data[st - 2].size[1] == (unsigned long int)-1)
                {
                    char str[128] = {0};
                    rs_sprintf_s(str, sizeof(str), "User-defined%d", st - 1);
                    ndSiren_type.AddValue(str, st);
                }
                else
                {
                    ndSiren_type.AddValue(MainThread::Instance()->m_SirenData.data[st - 2].name, st);
                }
            }
        }

        Transfer.clear();
        if (rep.FindMember(ndSiren_file_type, Transfer))
        {
            file_type.clear();
            file_type = Transfer;
        }

        Transfer.clear();
        if (rep.FindMember(ndSiren_file_name, Transfer))
        {
            file_name.clear();
            file_name = Transfer;
        }

        if (rep.FindMember(ndSiren_type, nValue))
        {
            Transfer.clear();
            if (rep.FindMember(ndSiren_file_data, Transfer))
            {
                if (Transfer.empty())
                {
                    return rep.SetRespond(0);
                }

                int result = LightSiren_Manager::Instance()->WriteUserVoice(file_type, file_name, Transfer, nValue - 2);
                if (0 != result)
                {
                    if (result < 0)
                    {
                        return rep.SetRespond(0);
                    }
                    else
                    {
                        result = result / 1024;
                        return rep.SetRespond(0, "siren file exceeds !", "audio_buffer_limit", 400, result);
                    }
                }

                return rep.SetRespond(1);
            }
            else
			{
				return rep.SetRespond(0);
			}
        }
    }

    void action_DeleteVoiceAlarmFile(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        static const std::string sirenOrg[] = {"Alarm1", "Alarm2"};
        ApiFixedNode<string, 5> ndSiren_type("siren_type");
        for (int st = 0; st < 5; st++)
        {
            if (st < 2)
            {
                ndSiren_type.AddValue(sirenOrg[st], st);
            }
            else
            {
                if (MainThread::Instance()->m_SirenData.data[st - 2].size[1] == (unsigned long int)-1)
                {
                    char str[128] = {0};
                    rs_sprintf_s(str, sizeof(str), "User-defined%d", st - 1);
                    ndSiren_type.AddValue(str, st);
                }
                else
                {
                    ndSiren_type.AddValue(MainThread::Instance()->m_SirenData.data[st - 2].name, st);
                }
            }
        }

        int nValue;
        if (rep.FindMember(ndSiren_type, nValue))
        {
            if (LightSiren_Manager::Instance()->DeleteUserVoice(nValue - 2))
            {
                IpcSysJsonPara::FloodLightParam_t stFloodLightParam[MAX_CHN_NUM], stFloodLightParamBp[MAX_CHN_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);
                rs_memcpy_s(stFloodLightParamBp, sizeof(stFloodLightParamBp), stFloodLightParam, sizeof(stFloodLightParam));

                if (nValue == stFloodLightParam[0].SirenType) 
                {
                    stFloodLightParam[0].SirenType = 1;

                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, false);
                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParamBp, stFloodLightParam);
                }

                return rep.SetRespond(1);
            }
            else
            {
                return rep.SetRespond(0);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeVoiceAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_AlarmVoice);
    }

    void action_getVoiceAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_AlarmVoice);
    }

    void action_setVoiceAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_AlarmVoice);
    }

    void action_setVoiceAlarmFileConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_AlarmVoiceFile);
    }

    void action_DeleteVoiceAlarmFileConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DeleteVoiceFile);
    }

    void action_DisarmingAlarmConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndEnable("enable");
        ApiNode<bool> ndEmail("email");
        ApiNode<bool> ndMobilepush("mobilepush");
        ApiNode<bool> ndAudioandelightalarm("audio_and_lightalarm");
        ApiNode<bool> ndAlarmioenable("alarmio_enable");
        ApiNode<bool> ndprivacymodeenable("privacymode_enable");

        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        ApiArrayNode ndAlarmio("alarmio_channel", 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, MAX_CHN_NUM> ndalarmioOutItem("");
        initLocalNode(ndalarmioOutItem, 0, pstFuncSwitch->u8IOAlarmOutNum);

        ApiArrayNode ndPrivacymode("privacy_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndPrivacymodeItem("");
        initChannelNode(ndPrivacymodeItem, 0, GetMaxChnNum());

        string Transfer;
        int nValue = 0;
        bool bFind = false;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndEnable);
            rep.AddMemberRange(ndEmail);
            rep.AddMemberRange(ndMobilepush);
            if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->AudioAlarmFlag || pstFuncSwitch->RedBlueLightEnable)
            {
                rep.AddMemberRange(ndAudioandelightalarm);
            }
            rep.AddMemberRange(ndprivacymodeenable);
            if (pstFuncSwitch->u8IOAlarmOutNum > 0)
            {
                rep.AddMemberRange(ndAlarmioenable);
                rep.AddMemberRange(ndAlarmio, ndalarmioOutItem);
            }
            rep.AddMemberRange(ndPrivacymode, ndPrivacymodeItem);
        }
        else if (ACTION_GET == type)
        {
            const IpcSysJsonPara::AlarmDisarming_Param_t *pstdisarmingParam = NULL;
            GetStructPtrM(pstdisarmingParam, IpcSysJsonPara::AlarmDisarming_Param_t, IpcSysJsonPara::TYPE_ALARM_DISARMING);

            rep.AddMember(ndEnable, pstdisarmingParam->Enable);
            rep.AddMember(ndEmail, pstdisarmingParam->Email);
            rep.AddMember(ndMobilepush, pstdisarmingParam->MobilePush);
            rep.AddMember(ndprivacymodeenable, pstdisarmingParam->PrivacyMode);

            if (pstFuncSwitch->FloodLightFlag || pstFuncSwitch->AudioAlarmFlag || pstFuncSwitch->RedBlueLightEnable)
            {
                if (pstdisarmingParam->EnforcerLight && pstdisarmingParam->AlarmLight && pstdisarmingParam->Siren)
                {
                    rep.AddMember(ndAudioandelightalarm, 1);
                }
                else
                {
                    rep.AddMember(ndAudioandelightalarm, 0);
                }
            }

            if (pstFuncSwitch->u8IOAlarmOutNum > 0)
            {
                rep.AddMember(ndAlarmioenable, pstdisarmingParam->AlarmOut);
                hl::json::Value jvAlarmoutArray(hl::json::kArrayType);
                for (int i = 0; i < pstFuncSwitch->u8IOAlarmOutNum; i++)
                {
                    if (CHK_BIT(&pstdisarmingParam->Alarmoutchannel, i))
                        rep.AddMember(ndalarmioOutItem, i, &jvAlarmoutArray);
                }
                rep.AddMember(ndAlarmio, ndalarmioOutItem, jvAlarmoutArray);
            }

            hl::json::Value jvAlarmprivacyArray(hl::json::kArrayType);
            for (int i = 0; i < GetMaxChnNum(); i++)
            {
                if (CHK_BIT(&pstdisarmingParam->PrivacyModechannel, i))
                    rep.AddMember(ndPrivacymodeItem, i, &jvAlarmprivacyArray);
            }
            rep.AddMember(ndPrivacymode, ndPrivacymodeItem, jvAlarmprivacyArray);
        }
        else if (ACTION_SET == type)
        {
            httpoptlog::WebEventOptLog optlog(NET_CLT_DISARMING, atoi(user_name.c_str()), remoteip);

            IpcSysJsonPara::AlarmDisarming_Param_t stdisarmingParam, stdisarmingParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_DISARMING, stdisarmingParam);
            rs_memcpy_s(&stdisarmingParamBp, sizeof(stdisarmingParamBp), &stdisarmingParam, sizeof(stdisarmingParam));

            if (rep.FindMember(ndEnable, nValue))
            {
                stdisarmingParam.Enable = nValue;
            }
            if (rep.FindMember(ndEmail, nValue))
            {
                stdisarmingParam.Email = nValue;
            }
            if (rep.FindMember(ndMobilepush, nValue))
            {
                stdisarmingParam.MobilePush = nValue;
            }

            if ((pstFuncSwitch->FloodLightFlag || pstFuncSwitch->AudioAlarmFlag || pstFuncSwitch->RedBlueLightEnable) &&
                rep.FindMember(ndAudioandelightalarm, nValue))
            {
                stdisarmingParam.EnforcerLight = nValue;
                stdisarmingParam.AlarmLight = nValue;
                stdisarmingParam.Siren = nValue;

                for (int s32Index = 0; s32Index < pstFuncSwitch->FloodLightFlag; s32Index++)
                {
                    if (stdisarmingParam.Enable && stdisarmingParam.AlarmLight && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
                    {
                        auto it = ApiSessionManage::instanc()->m_ManualFlag.find("floodlight");
                        if (!it->second)
                        {
                            LightSiren_Manager::Instance()->remote_config_floodlight(s32Index, false);
                        }
                    }
                }
                if (stdisarmingParam.Enable && stdisarmingParam.EnforcerLight && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
                {
                    auto it = ApiSessionManage::instanc()->m_ManualFlag.find("enforcerlight");
                    if (!it->second)
                    {
                        LightSiren_Manager::Instance()->remote_config_enforcerlight(false, false);
                    }
                }
                if (stdisarmingParam.Enable && stdisarmingParam.Siren && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
                {
                    auto it = ApiSessionManage::instanc()->m_ManualFlag.find("siren");
                    if (!it->second)
                    {
                        LightSiren_Manager::Instance()->remote_config_siren(false, false);
                    }
                }
            }

            if (rep.FindMember(ndprivacymodeenable, nValue))
            {
                stdisarmingParam.PrivacyMode = nValue;
            }

            std::list<int> listAlarmdisarmingPr;
            if (rep.FindMember(ndPrivacymode, ndPrivacymodeItem, listAlarmdisarmingPr))
            {
                stdisarmingParam.PrivacyModechannel = 0;
                for (BOOST_AUTO(ptr, listAlarmdisarmingPr.begin()); ptr != listAlarmdisarmingPr.end(); ptr++)
                {
                    SET_BIT(&stdisarmingParam.PrivacyModechannel, *ptr);
                }
            }

            if (pstFuncSwitch->u8IOAlarmOutNum > 0)
            {
                if (rep.FindMember(ndAlarmioenable, nValue))
                {
                    stdisarmingParam.AlarmOut = nValue;
                }

                std::list<int> listAlarmdisarmingIo;
                if (rep.FindMember(ndAlarmio, ndalarmioOutItem, listAlarmdisarmingIo))
                {
                    stdisarmingParam.Alarmoutchannel = 0;
                    for (BOOST_AUTO(ptr, listAlarmdisarmingIo.begin()); ptr != listAlarmdisarmingIo.end(); ptr++)
                    {
                        SET_BIT(&stdisarmingParam.Alarmoutchannel, *ptr);
                    }
                }

                for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
                {
                    if (stdisarmingParam.Enable && stdisarmingParam.AlarmOut && CHK_BIT_UNINT(&stdisarmingParam.Alarmoutchannel, s32Index) && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
                    {
                        auto it = ApiSessionManage::instanc()->m_ManualFlag.find("IO");
                        if (!it->second)
                        {
                            AlarmIO::Instance()->RemoteCtrlOutput(s32Index, false);
                        }
                    }
                }
            }
            
            CDEBUG(DBG_COLOR_RED, "Set IPC Disarming!!!!");
            if (memcmp(&stdisarmingParam, &stdisarmingParamBp, sizeof(stdisarmingParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_DISARMING, stdisarmingParam, true);
            }

            DisarmManage::Instance()->SwitchToIpcDisarm();
        }

        return rep.SetRespond(1);
    }

    void action_rangeDisarmingAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DisarmingAlarm);
    }
    void action_getDisarmingAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_DisarmingAlarm);
    }
    void action_setDisarmingAlarmConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DisarmingAlarm);
    }

#if defined(_SUPPORT_COLLECTVOICE_)
    void action_VoiceTestConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (((ACTION_SET == type) || (ACTION_DEFAULT == type)) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, 1);
        ApiObjectNode ndChannelInfoItem("");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, 1);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiFixedNode<string, 3> ndStatus("status", list_of("Offline")("Online")("Nonsupport"), false, 0);

        ApiNode<bool> ndspeakerSwitch("speaker_switch");
        ApiNode<bool> ndmikeSwitch("microphone_switch");

        ApiRangeNode<int> ndInVolume("in_volume", 0, 10);
        ApiRangeNode<int> ndOutVolume("out_volume", 0, 10);

        ApiObjectNode ndSiren_type_content("siren_type_content");
        ApiRangeNode<string> ndSiren_file_name("siren_file_name", 0, 127);
        ApiRangeNode<string> ndSiren_custom_file("siren_file", 0, CVOICE_ENCODE_SIZE);
        ApiRangeNode<int> ndSirenTime("siren_time", 5, 180);

        ApiNode<bool> ndDelete_Button("delete_button");
        // ApiNode<bool> ndexport_Button("export_button");

        ApiFixedNode<string, 2> ndplay_button("play_button", list_of("stop")("start"), false, 0);
        ApiFixedNode<string, 2> ndcollVOI_Button("collect_button", list_of("stop")("start"), false, 0);
        ApiFixedNode<string, 2> ndexport_Button("export_button", list_of(".wav")(".pcm"), false, 0);

        const std::string sirenSupportFormat[] = {".wav", ".pcm"};
        ApiFixedNode<string, 2> ndSiren_support_format("siren_support_format");
        for (int st = 0; st < 2; st++)
        {
            ndSiren_support_format.AddValue(sirenSupportFormat[st], st);
        }

        ApiFixedNode<string, 3> ndSiren_type("siren_type");
        static const std::string sirenOrg[] = {"Alarm1", "Alarm2"};

        for (int st = 0; st < 3; st++)
        {
            if (st < 2)
            {
                ndSiren_type.AddValue(sirenOrg[st], st);
            }
            else
            {
                if ((access(CVOICE_PATH, F_OK) == 0) && (strlen(Collect_voice::Instance()->m_filename)))
                {
                    ndSiren_type.AddValue(Collect_voice::Instance()->m_filename, st);
                }
                else
                {
                    char str[128] = {0};
                    rs_sprintf_s(str, sizeof(str), "User-defined%d", st - 1);
                    ndSiren_type.AddValue(str, st);
                }
            }
        }

        ApiRangeNode<string> ndSiren_file_type("siren_file_type", 0, 127);

        bool bFind = false;
        string Transfer = "";

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, 1);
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
            {
                rep.AddItemsMemberRange(ndspeakerSwitch, &channelItem);
                // rep.AddItemsMemberRange(ndmikeSwitch, &channelItem);

                ndInVolume.SetDefaultValue(5);
                rep.AddItemsMemberRange(ndInVolume, &channelItem, "", "", AutoReply::MODE_R, true, true);
                ndOutVolume.SetDefaultValue(5);
                rep.AddItemsMemberRange(ndOutVolume, &channelItem, "", "", AutoReply::MODE_R, true, true);

                ndSirenTime.SetDefaultValue(10);
                rep.AddItemsMemberRange(ndSirenTime, &channelItem, "", "", AutoReply::MODE_R, true, true);

                rep.AddItemsMemberRange(ndSiren_custom_file, &channelItem);

                rep.AddItemsMemberRange(ndSiren_type, &channelItem);
                rep.AddItemsMemberRange(ndSiren_file_name, &channelItem);

                rep.AddItemsMemberRange(ndSiren_file_type, &channelItem);
                rep.AddItemsMemberRange(ndSiren_support_format, &channelItem, "", "", AutoReply::MODE_R, true, true);
            }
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

            const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
            GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
            const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
            GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);

            char isplay[8] = {0};
            char iscollect[8] = {0};

            if (!CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, LightSiren_Manager::LSM_MAX))
            {
                // playing
                if (pstFloodLightParam->SirenType < 2)
                    isplay[pstFloodLightParam->SirenType] = 1;
                else
                    isplay[2] = 1;
            }

            if (Collect_voice::Instance()->m_State)
            {
                iscollect[2] = 1;
            }

            if (pstFuncSwitch->AudioAlarmFlag)
            {
                rep.AddMember(ndspeakerSwitch, pstFloodLightParam->SirenSwitch, &objChannel);
                rep.AddMember(ndSirenTime, pstFloodLightParam->SirenTime, &objChannel);
                rep.AddMember(ndInVolume, pstVolumeParam->MicInVolume, &objChannel);
                rep.AddMember(ndOutVolume, pstVolumeParam->SirenVolume, &objChannel);

                hl::json::Value objtype(hl::json::kObjectType);
                hl::json::Value obj2(hl::json::kObjectType);

                for (int i = 0; i < 3; i++)
                {
                    if (i < 2)
                    {
                        ApiObjectNode ndSiren_type_content_info(sirenOrg[i]);
                        hl::json::Value obj1(hl::json::kObjectType);

                        rep.AddMember(ndplay_button, isplay[i], &obj1);
                        rep.AddMember(ndSiren_type_content_info, obj1, &obj2);
                    }
                    else
                    {
                        hl::json::Value obj1(hl::json::kObjectType);

                        if (access(CVOICE_PATH, F_OK) != 0)
                        {
                            char str[128] = {0};
                            rs_sprintf_s(str, sizeof(str), "User-defined%d", i - 1);
                            Transfer.clear();
                            Transfer.append(str);

                            ApiObjectNode ndSiren_type_content_info(Transfer);

                            rep.AddMember(ndcollVOI_Button, iscollect[2], &obj1);

                            rep.AddMember(ndSiren_file_name, Transfer, &obj1);
                            Transfer.clear();
                            rep.AddMember(ndSiren_custom_file, Transfer, &obj1);
                            rep.AddMember(ndSiren_type_content_info, obj1, &obj2);
                        }
                        else
                        {
                            char str[128] = {0};
                            if (strlen(Collect_voice::Instance()->m_filename))
                            {
                                rs_sprintf_s(str, sizeof(str), "%s", Collect_voice::Instance()->m_filename);
                            }
                            else
                            {
                                rs_sprintf_s(str, sizeof(str), "User-defined%d", i - 1);
                            }

                            Transfer.clear();
                            Transfer.append(str);
                            ApiObjectNode ndSiren_type_content_info(Transfer);

                            rep.AddMember(ndDelete_Button, true, &obj1);
                            rep.AddMember(ndexport_Button, 0, &obj1);

                            rep.AddMember(ndplay_button, isplay[i], &obj1);
                            rep.AddMember(ndcollVOI_Button, iscollect[2], &obj1);

                            rep.AddMember(ndSiren_type_content_info, obj1, &obj2);
                        }
                    }
                }

                rep.AddMember(ndSiren_type_content, obj2, &objChannel);
                {
                    rep.AddMember(ndSiren_type, pstFloodLightParam->SirenType, &objChannel);
                }

                if (pstFloodLightParam->SirenType >= 2)
                {
                    if (strlen(Collect_voice::Instance()->m_filename))
                    {
                        Transfer.clear();
                        Transfer.append(Collect_voice::Instance()->m_filename);
                    }
                    else
                    {
                        char str[128] = {0};
                        rs_sprintf_s(str, sizeof(str), "User-defined%d", 1);
                        Transfer.clear();
                        Transfer.append(str);
                    }
                }
                else
                {
                    Transfer = "";
                }
                rep.AddMember(ndSiren_file_name, Transfer, &objChannel);
            }
            rep.AddMember(vcNdChannel[0], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {
            int nValue;
            std::string Transfer;
            Transfer.clear();
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);
                if (bFind && objChannel.IsObject())
                {
                    if (pstFuncSwitch->AudioAlarmFlag)
                    {
                        IpcSysJsonPara::FloodLightParam_t stFloodLightParam[MAX_CHN_NUM], stFloodLightParamBp[MAX_CHN_NUM];
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);
                        rs_memcpy_s(stFloodLightParamBp, sizeof(stFloodLightParam), stFloodLightParam, sizeof(stFloodLightParam));

                        IpcSysJsonPara::VolumeParam_t stVolumeParam, stVolumeParamBp;
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
                        rs_memcpy_s(&stVolumeParamBp, sizeof(stVolumeParamBp), &stVolumeParam, sizeof(stVolumeParam));

                        if (rep.FindMember(ndspeakerSwitch, nValue, &objChannel))
                        {
                            stFloodLightParam[0].SirenSwitch = nValue;
                        }

                        if (rep.FindMember(ndInVolume, nValue, &objChannel))
                        {
                            stVolumeParam.MicInVolume = nValue;
                        }
                        if (rep.FindMember(ndOutVolume, nValue, &objChannel))
                        {
                            stVolumeParam.SirenVolume = nValue;
                        }

                        if (rep.FindMember(ndSiren_file_name, Transfer, &objChannel))
                        {
                            rs_strcpy_s(Collect_voice::Instance()->m_filename, sizeof(Collect_voice::Instance()->m_filename), Transfer.c_str());
                        }

                        if (rep.FindMember(ndSirenTime, nValue, &objChannel))
                        {
                            stFloodLightParam[0].SirenTime = nValue;
                        }

                        if (rep.FindMember(ndSiren_type, nValue, &objChannel))
                        {
                            stFloodLightParam[0].SirenType = nValue;
                        }

                        if (memcmp(stFloodLightParam, stFloodLightParamBp, sizeof(stFloodLightParam)))
                        {
                            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, true);
                            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParamBp, stFloodLightParam);
                        }

                        if (memcmp(&stVolumeParam, &stVolumeParamBp, sizeof(stVolumeParam)))
                        {
                            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, true);
                            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVolumeParamBp, &stVolumeParam);
                        }
                    }
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_ImportVoiceTestFile(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        string Transfer = "";
        ApiRangeNode<string> ndParam("file_data", 0, CVOICE_ENCODE_SIZE);
        ApiFixedNode<string, 2> ndState("state", list_of("Success")("Failed"), false, 0);
        ApiRangeNode<string> ndSiren_file_name("file_name", 0, 127);

        if (ACTION_SET == type)
        {
            ofstream outfile;
            RS_S32 s32RetValue = 0;

            boost::shared_ptr<char> importEncodeBuff((char *)malloc(CVOICE_ENCODE_SIZE), &free);
            rs_memset_s(importEncodeBuff.get(), CVOICE_ENCODE_SIZE, 0, CVOICE_ENCODE_SIZE);
            if (!rep.FindMember(ndParam, importEncodeBuff.get(), CVOICE_ENCODE_SIZE))
            {
                return rep.SetRespond(0, "The request handle error: Get Param Data Failure!");
            }

            boost::shared_ptr<char> importDecodeBuff((char *)malloc(CVOICE_ENCODE_SIZE), &free);
            rs_memset_s(importDecodeBuff.get(), CVOICE_ENCODE_SIZE, 0, CVOICE_ENCODE_SIZE);
            s32RetValue = base64_64_to_bits(importDecodeBuff.get(), importEncodeBuff.get());

            if (!s32RetValue)
            {
                return rep.SetRespond(0, "The request handle error: Import Param  Failure!");
            }

            if (rep.FindMember(ndSiren_file_name, Transfer))
            {
                rs_strcpy_s(Collect_voice::Instance()->m_filename, sizeof(Collect_voice::Instance()->m_filename), Transfer.c_str());
            }

            outfile.open(CVOICE_PATH, ios::out | ios::app); 
            outfile.write((const char *)importDecodeBuff.get(), s32RetValue);
            outfile.close();

            rep.AddMember(ndState, s32RetValue ? 0 : 1);
        }
        return rep.SetRespond(1);
    }

    void action_ExportVoiceTestFile(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        string Transfer;
        int nValue = 0;
        ApiRangeNode<string> ndParam("siren_file", 0, CVOICE_ENCODE_SIZE);
        ApiFixedNode<string, 2> ndexport_Button("export_button", list_of(".wav")(".pcm"), false, 0);

        if (ACTION_SET == type)
        {
            if (access(CVOICE_PATH, F_OK) == -1)
            {
                return rep.SetRespond(0, "Get IPC voice data failure! data is no exited", "server error", 501);
            }

            hl::json::Value strVal(rapidjson::kStringType);

            boost::shared_ptr<char> exportBuff((char *)malloc(CVOICE_ENCODE_SIZE), &free);
            rs_memset_s(exportBuff.get(), pIpcJParmManage().GetParamBlockSize(), 0, pIpcJParmManage().GetParamBlockSize());

            RS_S32 s32ExportSize = 0;

            s32ExportSize = Collect_voice::Instance()->read_file(CVOICE_PATH, (char *)exportBuff.get(), CVOICE_ENCODE_SIZE);

            if (s32ExportSize <= 0)
            {
                return rep.SetRespond(0, "Get IPC voice data failure! data is empty", "server error", 501);
            }

            boost::shared_ptr<char> exportEncodeData((char *)malloc(CVOICE_ENCODE_SIZE), &free);
            base64_bits_to_64((unsigned char *)exportEncodeData.get(), (unsigned char *)exportBuff.get(), s32ExportSize);

            strVal.SetString(exportEncodeData.get(), strlen(exportEncodeData.get()), rep.GetDoc().GetAllocator());
            rep.AddMember(ndParam, strVal);
            rep.AddMember(ndexport_Button, 0);
        }

        return rep.SetRespond(1);
    }

    void action_PlayVoiceTestFile(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        int nValue = 0;
        bool bFind = false;
        string Transfer = "";

        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, 1);
        ApiObjectNode ndChannelInfoItem("");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, 1);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiRangeNode<int> ndInVolume("in_volume", 0, 10);
        ApiRangeNode<int> ndOutVolume("out_volume", 0, 10);

        ApiRangeNode<int> ndSirenTime("siren_time", 5, 180);

        ApiFixedNode<string, 2> ndplay_button("play_button", list_of("stop")("start"), false, 0);

        ApiFixedNode<string, 3> ndSiren_type("siren_type");
        std::string sirenOrg[8] = {"Alarm1", "Alarm2"};

        for (int st = 0; st < 3; st++)
        {
            if (st < 2)
            {
                ndSiren_type.AddValue(sirenOrg[st], st);
            }
            else
            {
                if ((access(CVOICE_PATH, F_OK) != -1) && (strlen(Collect_voice::Instance()->m_filename)))
                {
                    ndSiren_type.AddValue(Collect_voice::Instance()->m_filename, st);
                    sirenOrg[st] = Collect_voice::Instance()->m_filename;
                }
                else
                {
                    char str[128] = {0};
                    rs_sprintf_s(str, sizeof(str), "User-defined%d", st - 1);
                    ndSiren_type.AddValue(str, st);
                    sirenOrg[st] = str;
                }
            }
        }

        ApiObjectNode ndSiren_type_content("siren_type_content");

        Transfer.clear();
        const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
        if (bFind && objChannelInfo.IsObject())
        {
            const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);
            if (bFind && objChannel.IsObject())
            {
                IpcSysJsonPara::FloodLightParam_t stFloodLightParam[MAX_CHN_NUM], stFloodLightParamBp[MAX_CHN_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);
                rs_memcpy_s(stFloodLightParamBp, sizeof(stFloodLightParam), stFloodLightParam, sizeof(stFloodLightParam));

                IpcSysJsonPara::VolumeParam_t stVolumeParam, stVolumeParamBp;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
                rs_memcpy_s(&stVolumeParamBp, sizeof(stVolumeParamBp), &stVolumeParam, sizeof(stVolumeParam));

                IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
                rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrlBp), stPreviewCtrl, sizeof(stPreviewCtrl));

                if (rep.FindMember(ndInVolume, nValue, &objChannel))
                {
                    stVolumeParam.MicInVolume = nValue;
                }
                if (rep.FindMember(ndOutVolume, nValue, &objChannel))
                {
                    stVolumeParam.SirenVolume = nValue;
                }

                if (rep.FindMember(ndSirenTime, nValue, &objChannel))
                {
                    stFloodLightParam[0].SirenTime = nValue;
                }

                if (rep.FindMember(ndSiren_type, nValue, &objChannel))
                {
                    stFloodLightParam[0].SirenType = nValue;
                }

                const hl::json::Value &objSiren_type_content = rep.FindMember(ndSiren_type_content, bFind, &objChannel);
                if (bFind && objSiren_type_content.IsObject())
                {
                    int playstate = 0;
                    for (int st = 0; st < 3; st++)
                    {
                        ApiObjectNode ndcontent_info(sirenOrg[st]);
                        const hl::json::Value &objsirentype = rep.FindMember(ndcontent_info, bFind, &objSiren_type_content);
                        if (bFind && objsirentype.IsObject())
                        {
                            if (rep.FindMember(ndplay_button, nValue, &objsirentype))
                            {
                                if (nValue)
                                {
                                    playstate = 1;
                                }
                            }
                        }
                    }

                    
                    if (playstate == 1)
                    {
                        stPreviewCtrl[0].AudioAlarmSwitch = 0;
                    }
                    else
                    {
                        stPreviewCtrl[0].AudioAlarmSwitch = 1;
                    }
                }

                if (memcmp(stFloodLightParam, stFloodLightParamBp, sizeof(stFloodLightParam)))
                {
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, true);
                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParamBp, stFloodLightParam);
                }

                if (memcmp(&stVolumeParam, &stVolumeParamBp, sizeof(stVolumeParam)))
                {
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, true);
                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVolumeParamBp, &stVolumeParam);
                }

                if (pstFuncSwitch->AudioAlarmFlag)
                {
                    if (stPreviewCtrl[0].AudioAlarmSwitch != stPreviewCtrlBp[0].AudioAlarmSwitch)
                    {
                        LightSiren_Manager::Instance()->remote_config_siren(stPreviewCtrl[0].AudioAlarmSwitch, false);
                    }
                }

                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, true);
            }

            return rep.SetRespond(1);
        }
    }
    void action_DeleteVoiceTestFile(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        RS_S8 str[128] = {0};
        rs_memset_s(str, sizeof(str), 0, sizeof(str));
        rs_sprintf_s(str, sizeof(str), "rm -rf %s &", CVOICE_PATH);

        Cmder::system(str);

        rs_memset_s(Collect_voice::Instance()->m_filename, sizeof(Collect_voice::Instance()->m_filename), 0, sizeof(Collect_voice::Instance()->m_filename));
        sleep(1);

        return rep.SetRespond(1);
    }

    void action_CheckVoiceTestFile(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        bool bFind = false;
        string Transfer = "";

        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, 1);
        ApiObjectNode ndChannelInfoItem("");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, 1);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiObjectNode ndSiren_type_content("siren_type_content");
        ApiRangeNode<string> ndSiren_file_name("siren_file_name", 0, 127);
        ApiRangeNode<string> ndSiren_custom_file("siren_file", 0, CVOICE_ENCODE_SIZE);

        ApiFixedNode<string, 2> ndplay_button("play_button", list_of("stop")("start"), false, 0);
        ApiFixedNode<string, 2> ndcollVOI_Button("collect_button", list_of("stop")("start"), false, 0);
        ApiFixedNode<string, 2> ndexport_Button("export_button", list_of(".wav")(".pcm"), false, 0);
        ApiNode<bool> ndDelete_Button("delete_button");

        static const std::string sirenOrg[] = {"Alarm1", "Alarm2"};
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

            char isplay[8] = {0};
            char iscollect[8] = {0};

            const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
            GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
            if (!CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, LightSiren_Manager::LSM_MAX))
            {
                // playing
                if (pstFloodLightParam->SirenType < 2)
                    isplay[pstFloodLightParam->SirenType] = 1;
                else
                    isplay[2] = 1;
            }

            if (Collect_voice::Instance()->m_State)
            {
                iscollect[2] = 1;
            }

            hl::json::Value objChannel(hl::json::kObjectType);
            if (pstFuncSwitch->AudioAlarmFlag)
            {
                hl::json::Value objtype(hl::json::kObjectType);
                hl::json::Value obj2(hl::json::kObjectType);

                for (int i = 0; i < 3; i++)
                {
                    if (i < 2)
                    {
                        ApiObjectNode ndSiren_type_content_info(sirenOrg[i]);
                        hl::json::Value obj1(hl::json::kObjectType);

                        rep.AddMember(ndplay_button, isplay[i], &obj1);
                        rep.AddMember(ndSiren_type_content_info, obj1, &obj2);
                    }
                    else
                    {
                        hl::json::Value obj1(hl::json::kObjectType);

                        if (access(CVOICE_PATH, F_OK) == -1)
                        {
                            char str[128] = {0};
                            rs_sprintf_s(str, sizeof(str), "User-defined%d", i - 1);
                            Transfer.clear();
                            Transfer.append(str);

                            ApiObjectNode ndSiren_type_content_info(Transfer);
                            // rep.AddMember(ndplay_button,	isplay[i], &obj1);
                            rep.AddMember(ndcollVOI_Button, iscollect[2], &obj1);

                            rep.AddMember(ndSiren_file_name, Transfer, &obj1);
                            Transfer.clear();
                            rep.AddMember(ndSiren_custom_file, Transfer, &obj1);

                            rep.AddMember(ndSiren_type_content_info, obj1, &obj2);
                        }
                        else
                        {
                            char str[128] = {0};
                            if (strlen(Collect_voice::Instance()->m_filename))
                            {
                                rs_sprintf_s(str, sizeof(str), "%s", Collect_voice::Instance()->m_filename);
                            }
                            else
                            {
                                rs_sprintf_s(str, sizeof(str), "User-defined%d", i - 1);
                            }

                            Transfer.clear();
                            Transfer.append(str);
                            ApiObjectNode ndSiren_type_content_info(Transfer);
                            rep.AddMember(ndplay_button, isplay[i], &obj1);
                            rep.AddMember(ndcollVOI_Button, iscollect[2], &obj1);
                            rep.AddMember(ndexport_Button, 0, &obj1);
                            rep.AddMember(ndDelete_Button, 0, &obj1);

                            rep.AddMember(ndSiren_type_content_info, obj1, &obj2);
                        }
                    }
                }
                rep.AddMember(ndSiren_type_content, obj2, &objChannel);
            }
            rep.AddMember(vcNdChannel[0], objChannel, pChannelInfo);
        }
        return rep.SetRespond(1);
    }

    void action_CollectVoiceTestFile(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        int nValue = 0;
        bool bFind = false;
        string Transfer = "";

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, 1);
        ApiObjectNode ndChannelInfoItem("");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, 1);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiFixedNode<string, 2> ndcollVOI_Button("collect_button", list_of("stop")("start"), false, 0);

        ApiFixedNode<string, 3> ndSiren_type("siren_type");
        std::string sirenOrg[8] = {"Alarm1", "Alarm2"};

        for (int st = 0; st < 3; st++)
        {
            if (st < 2)
            {
                ndSiren_type.AddValue(sirenOrg[st], st);
            }
            else
            {
                if ((access(CVOICE_PATH, F_OK) != -1) && (strlen(Collect_voice::Instance()->m_filename)))
                {
                    ndSiren_type.AddValue(Collect_voice::Instance()->m_filename, st);
                    sirenOrg[st] = Collect_voice::Instance()->m_filename;
                }
                else
                {
                    char str[128] = {0};
                    rs_sprintf_s(str, sizeof(str), "User-defined%d", st - 1);
                    ndSiren_type.AddValue(str, st);
                    sirenOrg[st] = str;
                }
            }
        }

        ApiObjectNode ndSiren_type_content("siren_type_content");

        Transfer.clear();
        const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
        if (bFind && objChannelInfo.IsObject())
        {
            const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);
            if (bFind && objChannel.IsObject())
            {
                const hl::json::Value &objSiren_type_content = rep.FindMember(ndSiren_type_content, bFind, &objChannel);
                if (bFind && objSiren_type_content.IsObject())
                {
                    int playstate = 0;
                    for (int st = 0; st < 3; st++)
                    {
                        ApiObjectNode ndcontent_info(sirenOrg[st]);
                        const hl::json::Value &objsirentype = rep.FindMember(ndcontent_info, bFind, &objSiren_type_content);
                        if (bFind && objsirentype.IsObject())
                        {
                            if (rep.FindMember(ndcollVOI_Button, nValue, &objsirentype))
                            {
                                if (nValue)
                                    playstate = 1;
                            }
                        }
                    }

                    
                    if (!playstate)
                        Collect_voice::Instance()->StartCollect();
                    else
                        Collect_voice::Instance()->StopCollect();
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeVoiceTestConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_TestVoice);
    }

    void action_getVoiceTestConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_TestVoice);
    }

    void action_setVoiceTestConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_TestVoice);
    }

    void action_importVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_ImportVoiceFile);
    }

    void action_exportVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_ExportVoiceFile);
    }

    void action_playVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_PlayVoiceFile);
    }
    void action_deleteVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DeleVoiceFile);
    }

    void action_checkVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_CheckVoiceFile);
    }

    void action_collectVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_collectVoiceFile);
    }
#endif

    void action_triggerAlarmByRemote(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
            printJson(*v);
        }
        AutoReply rep(*v, handle);

        int nValue;
        bool bFind = false;
        string Transfer;

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);

        ApiArrayNode ndAlarmInfo("alarm_info", 0, 5);
        ApiFixedNode<string, 1> ndAlarmType("alarm_type", list_of("motionSmd"), false, 0);
        ApiNode<bool> ndAlarmState("alarm_state");
        ApiFixedNode<string, 2> ndSmdType("smd_type", list_of("Pedestrian")("Vehicle"), false, 0);

        for (int ch = 0; ch < MAX_CHN_NUM; ch++)
        {
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                const hl::json::Value &alarmInfoArray = rep.FindMember(ndAlarmInfo, bFind, &objChannel);
                if (bFind && alarmInfoArray.IsArray())
                {
                    for (unsigned int i = 0; i < alarmInfoArray.Size(); i++)
                    {
                        const hl::json::Value &objAlarmInfo = alarmInfoArray[i];

                        if (rep.FindMember(ndAlarmType, Transfer, &objAlarmInfo))
                        {
#if defined(_SDK_SC327DE_128M_) || defined(_SDK_SC335X_16M_)
                            if (Transfer == "motionSmd")
                            {
                                if (rep.FindMember(ndAlarmState, nValue, &objAlarmInfo))
                                {
                                    if (nValue)
                                    {
                                        AlarmManage::Instance()->UploadAlarm(ALARM_MOTION, true, ch);
                                    }
                                    else
                                    {
                                        AlarmManage::Instance()->UploadAlarm(ALARM_MOTION, false, ch);
                                    }
                                }
                            }
#endif
                        }
                        else
                        {
                            return rep.SetRespond(0, "The request data error! Alarm type can not empty!");
                        }
                    }
                }
            }
        }

        rep.SetRespond(1);
    }
}
