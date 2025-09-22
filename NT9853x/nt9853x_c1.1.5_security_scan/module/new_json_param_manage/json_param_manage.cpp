#if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_UPGRADE_ENCRYPTION_)
#include "ciphermanage.h"
#endif
#if defined(_SUPPORT_PARAM_COMPRESS_) || defined(_SUPPORT_PARAM_ENCRYPTION_)
#include "json_config_store.h"
#ifdef __cplusplus
extern "C"
{
#endif
    extern int compress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
    extern int uncompress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
#ifdef __cplusplus
}
#endif
#endif

#include "flashmanage.h"
#include "rs_securec.h"
#include "commonfunc.h"
#include "json_param_manage.h"
#include "schedule_censor.h"
#include "systimemanage.h"
#include "bitoperation.h"
#include "lightsiren_manager.h"
#include "mainthread.h"
#if defined(_NEED_CONVERT_STRUCT_PARAM_)
#include "paramconvert.h"
#include <rsparammanage.h>
#endif
#include <fstream>
#include "cmder.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "internal_log_manage.h"
#include "mediamanage.h"
#include "pub_version.h"
#include "pub_customer.h"
#include <random>
#include "product_category_manage.h"


#define ASYNCSTROAGEFLAG1 "Thisis64bitsof"
#define ASYNCSTROAGEFLAG2 "'sasynchronousstorageenablementflgconfirm"
#define NEW_ASYNCSTROAGEFLAGE "51a8b229-9dad-4940-a0ca-75bedd8-3314-41c9-ad50-5255e21749d-ffff"
#define JSON_PARAM_VER_824 1
#define JSON_PARAM_VER_CLOUD_1_1 2
#define JSON_PARAM_VER_CLOUD_1_2 3

using namespace ipccommon;

namespace IpcSysJsonPara
{
    IpcJParmManage &IpcJParmManage::Instance()
    {
        static IpcJParmManage t_parm;
        return t_parm;
    }

    bool IpcJParmManage::LoadJsonAreaParm(int jsonParmAreaId, const std::string &jsonParm)
    {
        std::string tkeyName;
        IpcJsonParamSet tParamSet;
        bool ret = false;

        if (!_fg_init_areaKey)
            return false;

        ret = _getParmAreaKeyName(jsonParmAreaId, tkeyName);
        if (!ret)
        {
            DEBUG("_getParmAreaKeyName jsonParmAreaId[%d] failure!", jsonParmAreaId);
            return false;
        }

        if (jsonParmAreaId >= AREA_TY_PM_SYSTEM && jsonParmAreaId < AREA_TY_PM_JSTSCH_RECCAP)
        {
            ret = _getJAreaParmSet(jsonParmAreaId, tParamSet);
            if (!ret || tParamSet.empty())
            {
                DEBUG("_getJAreaParmSet jsonParmAreaId[%d] failure!", jsonParmAreaId);
                return false;
            }

            JsonParamArea *pJPArea = new JsonParamArea((JParamAreaType_E)(jsonParmAreaId), tkeyName, tParamSet); 
            pJPArea->SetStringJsonParam(jsonParm);                                                               // set json
            ret = pJPArea->LoadJsonParm2Struct(jsonParm);
            if (false == ret)
            {
                DEBUG("LoadJsonParm2Struct jsonParmAreaId[%d] failure!", jsonParmAreaId);
                delete pJPArea;
                return false;
            }
            _addJsonArea2Map(jsonParmAreaId, pJPArea);
        }
        else if (jsonParmAreaId >= AREA_TY_PM_JSTSCH_RECCAP && jsonParmAreaId < AREA_TY_PM_MAX)
        {
            ret = _getJSchAreaParmSet(jsonParmAreaId, tParamSet);
            if (!ret || tParamSet.empty())
            {
                DEBUG("_getJAreaParmSet jsonParmAreaId[%d] failure!", jsonParmAreaId);
                return false;
            }

            JsonScheduleParamArea *pJPSchArea = new JsonScheduleParamArea((JParamAreaType_E)(jsonParmAreaId), tkeyName, tParamSet);
            pJPSchArea->SetStringJsonParam(jsonParm); // set json
            ret = pJPSchArea->LoadJsonParm2Struct(jsonParm);
            if (false == ret)
            {
                DEBUG("LoadJsonParm2Struct jsonParmAreaId[%d] failure!", jsonParmAreaId);
                delete pJPSchArea;
                return false;
            }
            _addSchJsonArea2Map(jsonParmAreaId, pJPSchArea);
        }

        return true;
    }

    bool IpcJParmManage::GenerateJsonAreaParm(int jsonParmAreaId, std::string &jsonParm)
    {
        if (jsonParmAreaId >= AREA_TY_PM_SYSTEM && jsonParmAreaId < AREA_TY_PM_JSTSCH_RECCAP)
        {
            JsonParamArea *pjsonArea = NULL;
            IpcJParmAreaMap::iterator it_area;

            it_area = _parmAreaMap.find(jsonParmAreaId);
            if (it_area != _parmAreaMap.end())
            {
                pjsonArea = it_area->second;
                if (pjsonArea != NULL)
                {
                    std::string areaName;
                    _getParmAreaKeyName(jsonParmAreaId, areaName);
                    pjsonArea->StrucData2StrJson(areaName, jsonParm);
                    return true;
                }
            }
        }
        else if (jsonParmAreaId >= AREA_TY_PM_JSTSCH_RECCAP && jsonParmAreaId < AREA_TY_PM_MAX)
        {
            JsonScheduleParamArea *pjsonSchArea = NULL;
            IpcJScheduleParmAreaMap::iterator it_schArea;

            it_schArea = _scheduleParmAreaMap.find(jsonParmAreaId);
            if (it_schArea != _scheduleParmAreaMap.end())
            {
                pjsonSchArea = it_schArea->second;
                if (pjsonSchArea != NULL)
                {
                    std::string areaName;
                    _getParmAreaKeyName(jsonParmAreaId, areaName);
                    pjsonSchArea->StrucData2StrJson(areaName, jsonParm);
                    return true;
                }
            }
        }
        return false;
    }

    IpcJParmManage::IpcJParmManage() : _fg_init_areaKey(false), _fg_init_areaMapSet(false), _fg_init_structKey(false)
    {
        pthread_rwlock_init(&m_paraLock, NULL);
        pthread_rwlock_init(&m_backuparaLock, NULL);
        _parmAreaMap.clear();
        _parmAreaKeyMap.clear();
        _jAreaMapSet.clear();
        _parmStrucKeyStrMap.clear();
        _parmStrucKeyIntMap.clear();
        _jParamIpcSupportSet.clear();
        _needDefaultParamSet.clear();

        /*	schedule	*/
        _scheduleParmAreaMap.clear();
        _jSchAreaMapSet.clear();
        _schParmStrucKeyStrMap.clear();
        _schParmStrucKeyIntMap.clear();
        _jSchIpcSupportSet.clear();
        _dbSchSet.clear();
        /*	schedule	*/

        _initParmAreaKeyData();
        _initParmStructKeyData();

        /*	schedule	*/
        _initSchParmStructKeyData();
        /*	schedule	*/

        m_pstFuncSwitch = new FuncSwitch_t;
        rs_memset_s(m_pstFuncSwitch, sizeof(FuncSwitch_t), 0, sizeof(FuncSwitch_t));
        m_pIpcDeviceParam = new RsIpcDeviceParam_t;
        rs_memset_s(m_pIpcDeviceParam, sizeof(RsIpcDeviceParam_t), 0, sizeof(RsIpcDeviceParam_t));
        m_pstReadOnlyParamConfig = new readonly_param_handle;
        m_bMcuPmState = false;
        m_uLMcudataSize = 0;
        m_bWriteagain = false;
        _fg_is_param_occupancy = false;
    }

    IpcJParmManage::~IpcJParmManage()
    {
        pthread_rwlock_destroy(&m_paraLock);
        pthread_rwlock_destroy(&m_backuparaLock);
        delete m_pstFuncSwitch;
        delete m_pstReadOnlyParamConfig;
        delete m_pIpcDeviceParam;
    }

    bool IpcJParmManage::_initParmAreaKeyData(void)
    {
        if (true == _fg_init_areaKey)
            return false;

        _parmAreaKeyMap.clear();

        _parmAreaKeyMap["systemParm"] = AREA_TY_PM_SYSTEM;
        _parmAreaKeyMap["networkParm"] = AREA_TY_PM_NETWORK;
        _parmAreaKeyMap["recordParm"] = AREA_TY_PM_RECORD;
        _parmAreaKeyMap["streamParm"] = AREA_TY_PM_STREAM;
        _parmAreaKeyMap["eventParm"] = AREA_TY_PM_EVENT;
        _parmAreaKeyMap["aiParm"] = AREA_TY_PM_AI;
        _parmAreaKeyMap["deviceParm"] = AREA_TY_PM_DEVICE;
        _parmAreaKeyMap["liveParm"] = AREA_TY_PM_LIVE;
        _parmAreaKeyMap["jsonexpandParm"] = AREA_TY_PM_JSONEXPAND;
        _parmAreaKeyMap["jstSchRecCap"] = AREA_TY_PM_JSTSCH_RECCAP;
        _parmAreaKeyMap["jstSchEvtAlm"] = AREA_TY_PM_JSTSCH_EVTALM;
        _parmAreaKeyMap["jstSchElmFtp"] = AREA_TY_PM_JSTSCH_ELMFTP;
        _parmAreaKeyMap["jstSchVdlCld"] = AREA_TY_PM_JSTSCH_VDLCLD;
        _parmAreaKeyMap["jstSchCdvFlt"] = AREA_TY_PM_JSTSCH_CDVFLT;
        _parmAreaKeyMap["jstSchSrnEft"] = AREA_TY_PM_JSTSCH_SRNEFT;
        _parmAreaKeyMap["jstSchOther"] = AREA_TY_PM_JSTSCH_OTHER;

        _fg_init_areaKey = true;
        return true;
    }

    bool IpcJParmManage::_getParmAreaKeyName(int areaId, std::string &keyName)
    {
        TypeDataStrMap::iterator it;

        if (areaId >= AREA_TY_PM_SYSTEM && areaId < AREA_TY_PM_MAX)
        {
            for (it = _parmAreaKeyMap.begin(); it != _parmAreaKeyMap.end(); ++it)
            {
                if (it->second == areaId)
                {
                    keyName = it->first;
                    return true;
                }
            }
        }

        return false;
    }

    bool IpcJParmManage::ChkAreaPNameExsit(const std::string &areaName)
    {
        TypeDataStrMap::iterator it;

        it = _parmAreaKeyMap.find(areaName);
        if (it != _parmAreaKeyMap.end())
        {
            return true;
        }

        return false;
    }

     
    bool IpcJParmManage::_getJAreaParmSet(int areaId, IpcJsonParamSet &paramSet)
    {
        JAreaDataMapSet::iterator it_set;

        if (areaId >= AREA_TY_PM_SYSTEM && areaId < AREA_TY_PM_JSTSCH_RECCAP)
        {
            it_set = _jAreaMapSet.find(areaId);
            if (it_set != _jAreaMapSet.end())
            {
                paramSet = it_set->second;
                return true;
            }
        }

        return false;
    }

    bool IpcJParmManage::_getJSchAreaParmSet(int areaId, IpcJsonParamSet &paramSet)
    {
        JAreaDataMapSet::iterator it_set;

        if (areaId >= AREA_TY_PM_JSTSCH_RECCAP && areaId < AREA_TY_PM_MAX)
        {
            it_set = _jSchAreaMapSet.find(areaId);
            if (it_set != _jSchAreaMapSet.end())
            {
                paramSet = it_set->second;
                return true;
            }
        }

        return false;
    }

     
    bool IpcJParmManage::_getJAreaParamEnum(unsigned int paramType, unsigned int &areaId)
    {
        JAreaDataMapSet::iterator it_set;
        for (it_set = _jAreaMapSet.begin(); it_set != _jAreaMapSet.end(); ++it_set)
        {
            IpcJsonParamSet::iterator it = it_set->second.find(paramType);
            if (it != it_set->second.end())
            {
                areaId = it_set->first;
                return true;
            }
        }
        return false;
    }

    bool IpcJParmManage::_getJSchAreaParamEnum(unsigned int paramType, unsigned int &areaId)
    {
        JAreaDataMapSet::iterator it_set;
        for (it_set = _jSchAreaMapSet.begin(); it_set != _jSchAreaMapSet.end(); ++it_set)
        {
            IpcJsonParamSet::iterator it = it_set->second.find(paramType);
            if (it != it_set->second.end())
            {
                areaId = it_set->first;
                return true;
            }
        }
        return false;
    }

    bool IpcJParmManage::_addJsonArea2backImportmap(int areaId)
    {
        IpcJParmAreaMap::iterator it;
        std::string tkeyName;
        int ret = _getParmAreaKeyName(areaId, tkeyName);
        if (!ret)
        {
            DEBUG("_getParmAreaKeyName areaId[%d] failure!", areaId);
            return false;
        }
        IpcJsonParamSet tParamSet;
        ret = _getJAreaParmSet(areaId, tParamSet);
        if (!ret || tParamSet.empty())
        {
            DEBUG("_getJAreaParmSet areaId[%d] failure!", areaId);
            return false;
        }

        it = _import_pmAreaMap.find(areaId);
        if (it != _import_pmAreaMap.end())
        {
            DEBUG("delete areaId[%d] JsonParamArea point!", areaId);
            delete it->second;
            _import_pmAreaMap.erase(it);
        }
        JsonParamArea *pJPArea = new JsonParamArea((JParamAreaType_E)(areaId), tkeyName, tParamSet); 
#if 0
		pJPArea->SetStringJsonParam(""); //set json
		ret = pJPArea->LoadJsonParm2Struct("");
		if(false == ret)
		{
			DEBUG("_addJsonArea2backImportmap areaId[%d] failure!", areaId);
			delete pJPArea;
			return false;
		}
#endif
        _import_pmAreaMap.insert(std::pair<unsigned int, JsonParamArea *>(areaId, pJPArea));
        return true;
    }

    bool IpcJParmManage::_addJsonArea2Map(int areaId, JsonParamArea *pParmArea)
    {
        IpcJParmAreaMap::iterator it;

        if (pParmArea == NULL || areaId < AREA_TY_PM_SYSTEM || areaId >= AREA_TY_PM_JSTSCH_RECCAP)
        {
            return false;
        }

        it = _parmAreaMap.find(areaId);
        if (it != _parmAreaMap.end())
        {
            DEBUG("delete areaId[%d] JsonParamArea point!", areaId);
            delete it->second;
            _parmAreaMap.erase(it);
        }

        _parmAreaMap.insert(std::pair<unsigned int, JsonParamArea *>(areaId, pParmArea));
        _addJsonArea2backImportmap(areaId);
        return true;
    }

    bool IpcJParmManage::_addSchJsonArea2backImportMap(int areaId)
    {
        IpcJsonParamSet tParamSet;
        std::string tkeyName;
        int ret = _getJSchAreaParmSet(areaId, tParamSet);
        if (!ret || tParamSet.empty())
        {
            DEBUG("_getJAreaParmSet areaId[%d] failure!", areaId);
            return false;
        }

        ret = _getParmAreaKeyName(areaId, tkeyName);
        if (!ret)
        {
            DEBUG("_getParmAreaKeyName areaId[%d] failure!", areaId);
            return false;
        }

        IpcJScheduleParmAreaMap::iterator it = _import_schedPmareaMap.find(areaId);
        if (it != _import_schedPmareaMap.end())
        {
            DEBUG("delete areaId[%d] JsonParamArea point!", areaId);
            delete it->second;
            _import_schedPmareaMap.erase(it);
        }

        JsonScheduleParamArea *pJPSchArea = new JsonScheduleParamArea((JParamAreaType_E)(areaId), tkeyName, tParamSet);
#if 0
		pJPSchArea->SetStringJsonParam(""); //set json
		ret = pJPSchArea->LoadJsonParm2Struct("");
		if(false == ret)
		{
			DEBUG("LoadJsonParm2Struct areaId[%d] failure!", areaId);
			delete pJPSchArea;
			return false;
		}
#endif
        _import_schedPmareaMap.insert(std::pair<unsigned int, JsonScheduleParamArea *>(areaId, pJPSchArea));
        return true;
    }

    bool IpcJParmManage::_addSchJsonArea2Map(int areaId, JsonScheduleParamArea *pSchParmArea)
    {
        IpcJScheduleParmAreaMap::iterator it;

        if (pSchParmArea == NULL || areaId < AREA_TY_PM_JSTSCH_RECCAP || areaId >= AREA_TY_PM_MAX)
        {
            return false;
        }

        it = _scheduleParmAreaMap.find(areaId);
        if (it != _scheduleParmAreaMap.end())
        {
            DEBUG("delete areaId[%d] JsonParamArea point!", areaId);
            delete it->second;
            _scheduleParmAreaMap.erase(it);
        }

        _scheduleParmAreaMap.insert(std::pair<unsigned int, JsonScheduleParamArea *>(areaId, pSchParmArea));
        _addSchJsonArea2backImportMap(areaId);
        return true;
    }

    unsigned int IpcJParmManage::_processScheduleCheck(unsigned int type, unsigned char chn)
    {
        if (_jSchIpcSupportSet.empty())
        {
            return 0;
        }

        RS_S32 as32WeekIndex = 0;
        DateTime_t stDateTime = SysTimeManage::GetSysTime();

        if ((stDateTime.week > 0) && (stDateTime.week < 7))
        {
            as32WeekIndex = stDateTime.week;
        }

        RS_U32 u32HalfHourIndex = (stDateTime.minute / 30) ? (2 * stDateTime.hour + 1) : 2 * stDateTime.hour;

        return CheckScheduleParameter(type, as32WeekIndex, u32HalfHourIndex, chn);
    }

    unsigned int IpcJParmManage::_processSqlScheduleCheck(unsigned int type, unsigned int grpid, unsigned char chn)
    {
        if (_dbSchSet.empty())
        {
            return 0;
        }

        RS_S32 as32WeekIndex = 0;
        DateTime_t stDateTime = SysTimeManage::GetSysTime();

        if ((stDateTime.week > 0) && (stDateTime.week < 7))
        {
            as32WeekIndex = stDateTime.week;
        }

        RS_U32 u32HalfHourIndex = (stDateTime.minute / 30) ? (2 * stDateTime.hour + 1) : 2 * stDateTime.hour;

        return CheckScheduleParameter(grpid, type, as32WeekIndex, u32HalfHourIndex, chn);
    }

    bool IpcJParmManage::_initJAreaDataMapSet(void)
    {
         
        int pm_system[] = {TYPE_SYSTEM_GENERAL, TYPE_SYSTEM_NTP, TYPE_SYSTEM_DST, TYPE_SYSTEM_CAMERA, TYPE_SYSTEM_CAMERA_NIGHT,
                           TYPE_SYSTEM_USER, TYPE_AUTOFOCUS_INFO, TYPE_LOG_COLLECT, TYPE_SYSTEM_TEMR_CAMERA, TYPE_CONSUMERINFO_PARAM};

        int pm_network[] = {TYPE_NETWORK_GRNERAL, TYPE_NETWORK_DDNS, TYPE_NETWORK_RTSP, TYPE_NETWORK_P2P,
                            TYPE_NETWORK_FTPUPGRADE, TYPE_NETWORK_PUSH, TYPE_NETWORK_IPV6, TYPE_NETWORK_ONVIF, TYPE_NETWORK_IPEYE,
                            TYPE_NETWORK_SNMP, TYPE_NETWORK_VVPUSH, TYPE_NETWORK_HTTPS, TYPE_NETWORK_HTTPS_FILE, TYPE_NETWORK_EMAIL_NEW,
                            TYPE_NETWORK_FTP_NEW, TYPE_NETWORK_IPFILTER_NEW, TYPE_NETWORK_MULTICAST, TYPE_NETWORK_WIFI_NEW,
                            TYPE_NETWORK_PLATFORM, TYPE_NETWORK_3G, TYPE_NETWORK_CLOUD, TYPE_NETWORK_MOBILE, TYPE_IEEE8021X, 
                            TYPE_NETWORK_RTMP, TYPE_GB28181, TYPE_NETWORK_P2PSERVER, TYPE_NETWORK_TUTK, TYPE_NETWORK_RS485, 
                            TYPE_NETWORK_WIEGAND, TYPE_NETWORK_SIP};

        int pm_record[] = {TYPE_RECORD_GENERAL, TYPE_RECORD_COLOR, TYPE_BLACKWHITE_COLOR, TYPE_RECORD_VOLUME, TYPE_RECORD_CAPTURE};

        int pm_stream[] = {TYPE_STREAM_MAIN, TYPE_STREAM_SUB, TYPE_STREAM_MOBILE, TYPE_STREAM_ALARM, TYPE_STREAM_FOURTH, TYPE_STREAM_AREA};

        int pm_event[] = {TYPE_ALARM_IO, TYPE_ALARM_MOTION, TYPE_ALARM_OD, TYPE_ALARM_NET,
                          TYPE_ALARM_PIR_MOTION, TYPE_SOUND_DETECTION, TYPE_ALARM_EVENT, TYPE_ALARM_FIRE,
                          TYPE_ALARM_MEASURE, TYPE_ALARM_COMBINED, TYPE_ALARM_DISARMING};

        int pm_ai[] = {TYPE_ALARM_PEA_LINE, TYPE_ALARM_PEA_PERIMETER, TYPE_ALARM_OSC, TYPE_ALARM_PD, TYPE_ALARM_FD, TYPE_ALARM_CC,
                       TYPE_ALARM_HEATMAP, TYPE_ALARM_CROWDAREA, TYPE_ALARM_CROWDQUE, TYPE_ALARM_LPD, TYPE_ALARM_RSD, TYPE_AIFUNC_SCHEDULE,
                       TYPE_AIFACEATD, TYPE_AIFACEATT, TYPE_ALARM_INTRUSION, TYPE_ALARM_REGIONENTRANCE, TYPE_ALARM_REGIONEXITING, TYPE_ALARM_MULTITYPE};

        int pm_device[] = {TYPE_STORAGE_DEVICE, TYPE_PTZ_SETING, TYPE_PRESET_INFO_PARAM, TYPE_FISHEYE_SET, TYPE_FLOODLIGHT_PARAM,
                           TYPE_NETWORK_CLOUD_NEW, TYPE_NETWORK_URMETHTTP, TYPE_PTZ_SCHEDULE_SET, TYPE_NAS_DEVICE,
                           TYPE_HK_PTZ_INFO, TYPE_CUSTOM_RECORD, TYPE_MOBILE_PUSH, TYPE_DOORLOCK};

        int pm_live[] = {TYPE_LIVE_GENERAL, TYPE_LIVE_OSD, TYPE_LIVE_COVER, TYPE_LIVE_INT_MANAGE, TYPE_PREVIEW_CTRL};

        int pm_josnexpand[] = {TYPE_MOBILEINFO, TYPE_PEEKLIOCFG, TYPE_USERLOGININFO, TYPE_PUSHMSGPARAM, TYPE_PTZ,
                               TYPE_RECOVERPWD, TYPE_DETERRENCEPARAM, TYPE_LOGBLOCK, TYPE_SCHEDULE_TEMPLATE, TYPE_BABYMODE, TYPE_LEDSTATUS, TYPE_PTZ_CONSUMER};
        if (true == _fg_init_areaMapSet)
            return false;
        _jAreaMapSet.clear();

        IpcJsonParamSet system_set(pm_system, pm_system + sizeof(pm_system) / sizeof(*pm_system));
        IpcJsonParamSet network_set(pm_network, pm_network + sizeof(pm_network) / sizeof(*pm_network));
        IpcJsonParamSet record_set(pm_record, pm_record + sizeof(pm_record) / sizeof(*pm_record));
        IpcJsonParamSet stream_set(pm_stream, pm_stream + sizeof(pm_stream) / sizeof(*pm_stream));
        IpcJsonParamSet event_set(pm_event, pm_event + sizeof(pm_event) / sizeof(*pm_event));
        IpcJsonParamSet ai_set(pm_ai, pm_ai + sizeof(pm_ai) / sizeof(*pm_ai));
        IpcJsonParamSet device_set(pm_device, pm_device + sizeof(pm_device) / sizeof(*pm_device));
        IpcJsonParamSet josnexpand_set(pm_josnexpand, pm_josnexpand + sizeof(pm_josnexpand) / sizeof(*pm_josnexpand));
        IpcJsonParamSet live_set(pm_live, pm_live + sizeof(pm_live) / sizeof(*pm_live));

        _jAreaMapSet[AREA_TY_PM_SYSTEM] = system_set;
        _jAreaMapSet[AREA_TY_PM_NETWORK] = network_set;
        _jAreaMapSet[AREA_TY_PM_RECORD] = record_set;
        _jAreaMapSet[AREA_TY_PM_STREAM] = stream_set;
        _jAreaMapSet[AREA_TY_PM_EVENT] = event_set;
        _jAreaMapSet[AREA_TY_PM_AI] = ai_set;
        _jAreaMapSet[AREA_TY_PM_DEVICE] = device_set;
        _jAreaMapSet[AREA_TY_PM_LIVE] = live_set;
        _jAreaMapSet[AREA_TY_PM_JSONEXPAND] = josnexpand_set;

         
        for (auto it_area = _jAreaMapSet.begin(); it_area != _jAreaMapSet.end(); it_area++)
        {
            IpcJsonParamSet &paramset = it_area->second;
            for (auto it_set = paramset.begin(); it_set != paramset.end();)
            {
                if (!chkParamTypeIsSupport(*it_set))
                {
                    it_set = paramset.erase(it_set);
                }
                else
                {
                    ++it_set;
                }
            }
        }

        _fg_init_areaMapSet = true;
        return true;
    }

    bool IpcJParmManage::_configSupportParamType()
    {
        _jParamIpcSupportSet.clear();
        for (int i = TYPE_SYSTEM_GENERAL; i < TYPE_ALARM_EVENT; i++)
        {
            if ((i == TYPE_STREAM_MOBILE) && (0 == MediaManage::HasChnSupportMobileStream()))
            {
                continue;
            }

            if (i == TYPE_STREAM_FOURTH)
            {
#ifndef _SUPPORT_STREAM_FOURTH_
                continue;
#endif
            }

            _jParamIpcSupportSet.insert(i);
        }

#ifdef _SUPPORT_EVENTPUSH_
        _jParamIpcSupportSet.insert(TYPE_ALARM_EVENT);
#endif

#if defined(_SUPPORT_INT_V3_)
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_PEA_PERIMETER);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_PEA_LINE);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_OSC);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_PD);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_FD);

            if (m_pstFuncSwitch->SupportAIv2Analisys)
            {
                _jParamIpcSupportSet.insert(TYPE_AIFACEATD);
                _jParamIpcSupportSet.insert(TYPE_AIFACEATT);
            }
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_CC);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_HEATMAP))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_HEATMAP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_CROWDAREA);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_CROWDQUE);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_LPD);
        }
        if (m_pstFuncSwitch->SupportRSD)
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_RSD);
        }
        if (m_pstFuncSwitch->SupportAIFuncSchedule)
        {
            _jParamIpcSupportSet.insert(TYPE_AIFUNC_SCHEDULE);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_INTRUSION);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_REGIONENTRANCE);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_REGIONEXITING);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_MULTITYPE))
        {
            _jParamIpcSupportSet.insert(TYPE_ALARM_MULTITYPE);
        }
#endif

        for (int i = TYPE_STORAGE_DEVICE; i < TYPE_NETWORK_URMETHTTP; i++)
        {
            if (i == TYPE_FISHEYE_SET)
            {
#ifdef __PLATFORM_NT9853X__
                
                if ((RS_FALSE == m_pstFuncSwitch->FishEyeEnable) &&
                    (RS_FALSE == m_pstFuncSwitch->DoorBellFlag))
#endif
                {
                    continue;
                }
            }

            _jParamIpcSupportSet.insert(i);
        }

#ifdef _SUPPORT_URMETHTTP_
        _jParamIpcSupportSet.insert(TYPE_NETWORK_URMETHTTP);
#endif
#if defined(_SUPPORT_NETHDD_)
        _jParamIpcSupportSet.insert(TYPE_NAS_DEVICE);
#endif

        for (int i = TYPE_CUSTOM_RECORD; i < TYPE_PTZ; i++)
        {
            _jParamIpcSupportSet.insert(i);
        }

        if (m_pstFuncSwitch->IsRsDomeProduct)
        {
            _jParamIpcSupportSet.insert(TYPE_PTZ_SCHEDULE_SET);
            _jParamIpcSupportSet.insert(TYPE_HK_PTZ_INFO);
            _jParamIpcSupportSet.insert(TYPE_PTZ);
        }
#ifdef _SUPPORT_NETWORK_IEEE8021X_
        _jParamIpcSupportSet.insert(TYPE_IEEE8021X);
#endif

#if defined(_SUPPORT_RTMP_)
        _jParamIpcSupportSet.insert(TYPE_NETWORK_RTMP);
#endif
        _jParamIpcSupportSet.insert(TYPE_LOGBLOCK);
#ifdef _SUPPORT_NETWORK_GB28181_
        _jParamIpcSupportSet.insert(TYPE_GB28181);
#endif
        _jParamIpcSupportSet.insert(TYPE_NETWORK_P2PSERVER);
        _jParamIpcSupportSet.insert(TYPE_LOG_COLLECT);
#ifdef _SUPPORT_THERMAL_
        _jParamIpcSupportSet.insert(TYPE_SYSTEM_TEMR_CAMERA);
        _jParamIpcSupportSet.insert(TYPE_ALARM_FIRE);
        _jParamIpcSupportSet.insert(TYPE_ALARM_MEASURE);
#endif
#ifdef _SUPPORT_RS_CLOUD_
        _jParamIpcSupportSet.insert(TYPE_CONSUMERINFO_PARAM);
#endif
        _jParamIpcSupportSet.insert(TYPE_SCHEDULE_TEMPLATE);
#ifdef _SUPPORT_COMBINED_ALARM_
        _jParamIpcSupportSet.insert(TYPE_ALARM_COMBINED);
#endif
        _jParamIpcSupportSet.insert(TYPE_MOBILE_PUSH);

#ifdef __PLATFORM_NT9856X__
        if (m_pstFuncSwitch->SupportPTZ)
        {
            _jParamIpcSupportSet.insert(TYPE_BABYMODE);
            _jParamIpcSupportSet.insert(TYPE_LEDSTATUS);
            _jParamIpcSupportSet.insert(TYPE_PTZ_CONSUMER);
        }
#endif
        _jParamIpcSupportSet.insert(TYPE_ALARM_DISARMING);

#ifdef __PLATFORM_NT9853X__
        if (m_pstFuncSwitch->DoorBellFlag)
        {
            _jParamIpcSupportSet.insert(TYPE_DOORLOCK);
            _jParamIpcSupportSet.insert(TYPE_NETWORK_RS485);
            _jParamIpcSupportSet.insert(TYPE_NETWORK_WIEGAND);
            _jParamIpcSupportSet.insert(TYPE_NETWORK_SIP);
        }
#endif
        return true;
    }

    bool IpcJParmManage::_configSupportScheduleType()
    {
        _jSchIpcSupportSet.clear();

#ifdef _SUPPORT_EVENT_SCHEDULE_
        _jSchIpcSupportSet.insert(JST_EVT_NORMAL);
#endif

        if (m_pstFuncSwitch->RecToFileEnable)
        {
            _jSchIpcSupportSet.insert(JST_REC_NORMAL);
        }

        if (m_pstFuncSwitch->EmailEnable)
        {
            _jSchIpcSupportSet.insert(JST_ELM_NORMAL);
        }

        if (m_pstFuncSwitch->DropBoxEnable)
        {
            _jSchIpcSupportSet.insert(JST_CLD_NORMAL);

#ifdef _SUPPORT_VIDEO_UPLOAD_
            _jSchIpcSupportSet.insert(JST_CDV_NORMAL);
#endif
        }

        if (m_pstFuncSwitch->SupportImageSearch)
        {
            _jSchIpcSupportSet.insert(JST_CAP_NORMAL);
        }

        if (m_pstFuncSwitch->FloodLightFlag || m_pstFuncSwitch->RedBlueLightEnable)
        {
            _jSchIpcSupportSet.insert(JST_FUN_DETERRENCE);
        }

        if (m_pstFuncSwitch->u8IOAlarmOutNum || m_pstFuncSwitch->u8IOAlarmInNum)
        {
            _jSchIpcSupportSet.insert(JST_ALM_NORMAL);
            _jSchIpcSupportSet.insert(JST_REC_IO);
            _jSchIpcSupportSet.insert(JST_FUN_IO);
            _jSchIpcSupportSet.insert(JST_FUN_OUTPUT);
            _jSchIpcSupportSet.insert(JST_CAP_IO);
        }

        if (m_pstFuncSwitch->PirEnable)
        {
            _jSchIpcSupportSet.insert(JST_FUN_PIR);
        }

        if (m_pstFuncSwitch->AudioAlarmFlag)
        {
            _jSchIpcSupportSet.insert(JST_SRN_NORMAL);
        }

        if (m_pstFuncSwitch->SupportFullColorMode)
        {
            _jSchIpcSupportSet.insert(JST_FLT_NORMAL);
            _jSchIpcSupportSet.insert(JST_IMAGE_SET);
            _jSchIpcSupportSet.insert(JST_IRCUT_MODE);
        }
        else
        {
            _jSchIpcSupportSet.insert(JST_IMG_SCH);
        }

#ifdef _SUPPORT_AUDIODETECTION_
        _jSchIpcSupportSet.insert(JST_FUN_SOUND);
#endif

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_MD) ||
            CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SMD))
        {
            _jSchIpcSupportSet.insert(JST_FUN_MOTION);
            _jSchIpcSupportSet.insert(JST_REC_MOTION);
            _jSchIpcSupportSet.insert(JST_CAP_MOTION);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
        {
            _jSchIpcSupportSet.insert(JST_FUN_OD);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            _jSchIpcSupportSet.insert(JST_FUN_FD);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            _jSchIpcSupportSet.insert(JST_FUN_PVD);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            _jSchIpcSupportSet.insert(JST_FUN_PID);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            _jSchIpcSupportSet.insert(JST_FUN_LCD);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            _jSchIpcSupportSet.insert(JST_FUN_SOD);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            _jSchIpcSupportSet.insert(JST_FUN_CC);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            _jSchIpcSupportSet.insert(JST_FUN_CD);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            _jSchIpcSupportSet.insert(JST_FUN_QD);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            _jSchIpcSupportSet.insert(JST_FUN_LPD);
            _jSchIpcSupportSet.insert(JST_ALM_LPR);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_HEATMAP))
        {
            _jSchIpcSupportSet.insert(JST_FUN_HM);
        }
        if (m_pstFuncSwitch->SupportRSD)
        {
            _jSchIpcSupportSet.insert(JST_FUN_RSD);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
        {
            _jSchIpcSupportSet.insert(JST_FUN_INTRUSION);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
        {
            _jSchIpcSupportSet.insert(JST_FUN_REGIONENTRANCE);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
        {
            _jSchIpcSupportSet.insert(JST_FUN_REGIONEXITING);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            _jSchIpcSupportSet.insert(JST_ALM_FR);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_MULTITYPE))
        {
            _jSchIpcSupportSet.insert(JST_FUN_MULTITYPE);
        }
#endif
#ifdef _SUPPORT_THERMAL_
        _jSchIpcSupportSet.insert(JST_FUN_FIRE);
        _jSchIpcSupportSet.insert(JST_FUN_MEASURE);
#endif

#if defined(_SDK_NT98528_) || defined(__PLATFORM_MTK_SSC379G__)
        if (m_pstFuncSwitch->IsRsDomeProduct)
        {
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
            {
                _jSchIpcSupportSet.insert(JST_TRACK_PD);
            }
        }
#elif defined(_SDK_NT98529_)
        if (m_pstFuncSwitch->IsRsDomeProduct && m_pstFuncSwitch->SupportMcuDome)
        {
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
            {
                _jSchIpcSupportSet.insert(JST_TRACK_PD);
            }
        }
#endif
        _jSchIpcSupportSet.insert(JST_FUN_MOBILEPUSH);
        _jSchIpcSupportSet.insert(JST_FUM_DISARMING);
        _jSchIpcSupportSet.insert(JST_SCENARIOIZATION);
        return true;
    }

    bool IpcJParmManage::chkParamTypeIsSupport(unsigned int jType)
    {
        auto it = _jParamIpcSupportSet.find(jType);
        if (it != _jParamIpcSupportSet.end())
        {
            return true;
        }
        return false;
    }

    bool IpcJParmManage::chkSchTypeIsSupport(unsigned int schDataType)
    {
        auto it = _jSchIpcSupportSet.find(schDataType);
        if (it != _jSchIpcSupportSet.end())
        {
            return true;
        }
        return false;
    }

    bool IpcJParmManage::_initJSchAreaDataMapSet(void)
    {
        if (true == _fg_init_schAreaMapSet)
            return false;

        _jSchAreaMapSet.clear();
        IpcJsonParamSet reccap_set, evtalm_set, elmftp_set, vdlcld_set, cdvflt_set, srneft_set, other_set;

        for (int schTye = JST_REC_NORMAL; schTye <= JST_CAP_FIRE; schTye++)
        {
            if (chkSchTypeIsSupport(schTye))
            {
                reccap_set.insert(schTye);
            }
        }

        for (int schTye = JST_EVT_NORMAL; schTye <= JST_ALM_FIRE; schTye++)
        {
            if (chkSchTypeIsSupport(schTye))
            {
                evtalm_set.insert(schTye);
            }
        }

        for (int schTye = JST_ELM_NORMAL; schTye <= JST_FTP_FIRE; schTye++)
        {
            if (chkSchTypeIsSupport(schTye))
            {
                elmftp_set.insert(schTye);
            }
        }

        for (int schTye = JST_VDL_NORMAL; schTye <= JST_CLD_FIRE; schTye++)
        {
            if (chkSchTypeIsSupport(schTye))
            {
                vdlcld_set.insert(schTye);
            }
        }

        for (int schTye = JST_CDV_NORMAL; schTye <= JST_FLT_FIRE; schTye++)
        {
            if (chkSchTypeIsSupport(schTye))
            {
                cdvflt_set.insert(schTye);
            }
        }

        for (int schTye = JST_SRN_NORMAL; schTye <= JST_EFT_FIRE; schTye++)
        {
            if (chkSchTypeIsSupport(schTye))
            {
                srneft_set.insert(schTye);
            }
        }

        for (int schTye = JST_IMAGE_SET; schTye <= JST_MAX; schTye++)
        {
            if (chkSchTypeIsSupport(schTye))
            {
                other_set.insert(schTye);
            }
        }

        _jSchAreaMapSet[AREA_TY_PM_JSTSCH_RECCAP] = reccap_set;
        _jSchAreaMapSet[AREA_TY_PM_JSTSCH_EVTALM] = evtalm_set;
        _jSchAreaMapSet[AREA_TY_PM_JSTSCH_ELMFTP] = elmftp_set;
        _jSchAreaMapSet[AREA_TY_PM_JSTSCH_VDLCLD] = vdlcld_set;
        _jSchAreaMapSet[AREA_TY_PM_JSTSCH_CDVFLT] = cdvflt_set;
        _jSchAreaMapSet[AREA_TY_PM_JSTSCH_SRNEFT] = srneft_set;
        _jSchAreaMapSet[AREA_TY_PM_JSTSCH_OTHER] = other_set;

        _fg_init_schAreaMapSet = true;

        return true;
    }

    bool IpcJParmManage::_initParmStructKeyData(void)
    {
        int tsz = 0, i = 0;
        if (true == _fg_init_structKey)
            return false;

        struct ParmTypeIdx
        {
            char _name[32];
            int _type;
        };

         
        ParmTypeIdx t_Typeidx[] = {
            /*SYSTEM*/
            {"sysGeneral", TYPE_SYSTEM_GENERAL},
            {"sysNtp", TYPE_SYSTEM_NTP},
            {"sysDst", TYPE_SYSTEM_DST},
            {"sysCamera", TYPE_SYSTEM_CAMERA},
            {"sysCamera_night", TYPE_SYSTEM_CAMERA_NIGHT},
            {"sysUser", TYPE_SYSTEM_USER},
            {"sysAutoFocus", TYPE_AUTOFOCUS_INFO},
            {"sysLogCollect", TYPE_LOG_COLLECT},
            {"sysTemrCamera", TYPE_SYSTEM_TEMR_CAMERA},
            {"sysConsumerInfo", TYPE_CONSUMERINFO_PARAM},
            /*SYSTEM*/
            /*NETWORK*/
            {"netGeneral", TYPE_NETWORK_GRNERAL},
            {"netDdns", TYPE_NETWORK_DDNS},
            {"netNetRtsp", TYPE_NETWORK_RTSP},
            {"netP2p", TYPE_NETWORK_P2P},
            {"netFtpup", TYPE_NETWORK_FTPUPGRADE},
            {"netNetpush", TYPE_NETWORK_PUSH},
            {"netNetIpv6", TYPE_NETWORK_IPV6},
            {"netOnvif", TYPE_NETWORK_ONVIF},
            {"netIpeye", TYPE_NETWORK_IPEYE},
            {"netSnmp", TYPE_NETWORK_SNMP},
            {"netVvpush", TYPE_NETWORK_VVPUSH},
            {"netHttps", TYPE_NETWORK_HTTPS},
            {"netHttpsfile", TYPE_NETWORK_HTTPS_FILE},
            {"netNewFtp", TYPE_NETWORK_FTP_NEW},
            {"netNewEmail", TYPE_NETWORK_EMAIL_NEW},
            {"netIpfilter", TYPE_NETWORK_IPFILTER_NEW},
            {"netMulticast", TYPE_NETWORK_MULTICAST},
            {"netNewWifi", TYPE_NETWORK_WIFI_NEW},
            {"netMobile", TYPE_NETWORK_MOBILE},
            {"netPlatform", TYPE_NETWORK_PLATFORM},
            {"net3G", TYPE_NETWORK_3G},
            {"netCloud", TYPE_NETWORK_CLOUD},
            {"IEEE8021X", TYPE_IEEE8021X},
            {"netRtmp", TYPE_NETWORK_RTMP},
            {"netGb28181", TYPE_GB28181},
            {"netServerp2p", TYPE_NETWORK_P2PSERVER},
            {"netTutk", TYPE_NETWORK_TUTK},
            {"netRS485", TYPE_NETWORK_RS485},
            {"netWiegand", TYPE_NETWORK_WIEGAND},
            {"netSIP", TYPE_NETWORK_SIP},
            /*NETWORK*/
            /*RECORD*/
            {"recGeneral", TYPE_RECORD_GENERAL},
            {"recColor", TYPE_RECORD_COLOR},
            {"recBlackwhite", TYPE_BLACKWHITE_COLOR},
            {"recVolume", TYPE_RECORD_VOLUME},
            {"recCapture", TYPE_RECORD_CAPTURE},
            /*RECORD*/
            /*STREAM*/
            {"streamMain", TYPE_STREAM_MAIN},
            {"streamAlarm", TYPE_STREAM_ALARM},
            {"streamSub", TYPE_STREAM_SUB},
            {"streamMobile", TYPE_STREAM_MOBILE},
            {"streamFourth", TYPE_STREAM_FOURTH},
            {"streamArea", TYPE_STREAM_AREA},
            /*STREAM*/
            /*EVENT*/
            {"alarmIO", TYPE_ALARM_IO},
            {"alarmMotion", TYPE_ALARM_MOTION},
            {"alarmOd", TYPE_ALARM_OD},
            {"alarmNet", TYPE_ALARM_NET},
            {"alarmPirmotion", TYPE_ALARM_PIR_MOTION},
            {"alarmEventpush", TYPE_ALARM_EVENT},
            {"alarmSd", TYPE_SOUND_DETECTION},
            {"alarmFire", TYPE_ALARM_FIRE},
            {"alarmMeasure", TYPE_ALARM_MEASURE},
            {"alarmCombined", TYPE_ALARM_COMBINED},
            {"alarmDisarming", TYPE_ALARM_DISARMING},
            /*EVENT*/
            /*AI*/
            {"aiLcd", TYPE_ALARM_PEA_LINE},
            {"aiPid", TYPE_ALARM_PEA_PERIMETER},
            {"aiIntrusion", TYPE_ALARM_INTRUSION},
            {"aiRegionEntrance", TYPE_ALARM_REGIONENTRANCE},
            {"aiRegionExiting", TYPE_ALARM_REGIONEXITING},
            {"aiSod", TYPE_ALARM_OSC},
            {"aiPd", TYPE_ALARM_PD},
            {"aiFd", TYPE_ALARM_FD},
            {"aiCc", TYPE_ALARM_CC},
            {"aiHeatmap", TYPE_ALARM_HEATMAP},
            {"aiCD", TYPE_ALARM_CROWDAREA},
            {"aiQD", TYPE_ALARM_CROWDQUE},
            {"aiLPD", TYPE_ALARM_LPD},
            {"aiRSD", TYPE_ALARM_RSD},
            {"aiFunSch", TYPE_AIFUNC_SCHEDULE},
            {"aiFaceAtd", TYPE_AIFACEATD},
            {"aiFaceAttribute", TYPE_AIFACEATT},
            {"aiMultitype", TYPE_ALARM_MULTITYPE},
            /*AI*/
            /*DEVICE*/
            {"deviceStorage", TYPE_STORAGE_DEVICE},
            {"devicePtzseting", TYPE_PTZ_SETING},
            {"devicePreset", TYPE_PRESET_INFO_PARAM},
            {"deviceFisheye", TYPE_FISHEYE_SET},
            {"devicefloodlight", TYPE_FLOODLIGHT_PARAM},
            {"deviceCloudnew", TYPE_NETWORK_CLOUD_NEW},
            {"deviceUrmethttp", TYPE_NETWORK_URMETHTTP},
            {"devicePTZschedule", TYPE_PTZ_SCHEDULE_SET},
            {"deviceNasdevice", TYPE_NAS_DEVICE},
            {"devicePTZinfo", TYPE_HK_PTZ_INFO},
            {"deviceCustomrecord", TYPE_CUSTOM_RECORD},
            {"mobilePush", TYPE_MOBILE_PUSH},
            {"deviceDoorLock", TYPE_DOORLOCK},
            /*DEVICE*/
            /*LIVE*/
            {"rsLiveGeneral", TYPE_LIVE_GENERAL},
            {"rsLiveOsd", TYPE_LIVE_OSD},
            {"rsLiveCover", TYPE_LIVE_COVER},
            {"rsLiveIntManage", TYPE_LIVE_INT_MANAGE},
            {"rsLivePreviewCtrl", TYPE_PREVIEW_CTRL},
            /*LIVE*/
            /*EXPAND*/
            {"MobileInfo", TYPE_MOBILEINFO},
            {"PeeklioCfg", TYPE_PEEKLIOCFG},
            {"jsonexUserinfo", TYPE_USERLOGININFO},
            {"jsonexPushpm", TYPE_PUSHMSGPARAM},
            {"jsonexPTZ", TYPE_PTZ},
            {"RecoverPwd", TYPE_RECOVERPWD},
            {"jsonexDeterrenceparam", TYPE_DETERRENCEPARAM},
            {"jsonexLogBlockparam", TYPE_LOGBLOCK},
            {"jsonexScheduleTemplateparam", TYPE_SCHEDULE_TEMPLATE},
            /*{"OpdParam", JPT_OPD_SMART},*/ {"jsonexBabyMode", TYPE_BABYMODE},
            {"jsonexLedStatus", TYPE_LEDSTATUS},
            {"jsonexPTZConsumer", TYPE_PTZ_CONSUMER},
            /*EXPAND*/
        };
        tsz = (int)(sizeof(t_Typeidx) / sizeof(*t_Typeidx));
        for (i = 0; i < tsz; i++)
        {
            _parmStrucKeyStrMap[t_Typeidx[i]._name] = t_Typeidx[i]._type;
            _parmStrucKeyIntMap[t_Typeidx[i]._type] = t_Typeidx[i]._name;
        }

        _fg_init_structKey = true;
        return true;
    }

    bool IpcJParmManage::_initSchParmStructKeyData()
    {
        int tsz = 0, i = 0;
        if (true == _fg_init_schStructKey)
            return false;

        struct ParmTypeIdx
        {
            char _name[32];
            int _type;
        };

         
        ParmTypeIdx t_Typeidx[] = {/* record */
                                   {"Rec_Normal", JST_REC_NORMAL},
                                   {"Rec_Motion", JST_REC_MOTION},
                                   {"Rec_IO", JST_REC_IO},
                                   {"Rec_PIR", JST_REC_PIR},
                                   {"Rec_Smart", JST_REC_SMART},
                                   {"Rec_SoundDetection", JST_REC_SD},
                                   {"Rec_VT", JST_REC_VT},
                                   {"Rec_PID", JST_REC_PID},
                                   {"Rec_LCD", JST_REC_LCD},
                                   {"Rec_SOD", JST_REC_SOD},
                                   {"Rec_PD", JST_REC_PD},
                                   {"Rec_FD", JST_REC_FD},
                                   {"Rec_CC", JST_REC_CC},
                                   {"Rec_FR", JST_REC_FR},
                                   {"Rec_FATT", JST_REC_FATT},
                                   {"Rec_CD", JST_REC_CD},
                                   {"Rec_QD", JST_REC_QD},
                                   {"Rec_LPD", JST_REC_LPD},
                                   {"Rec_LPR", JST_REC_LPR},
                                   {"Rec_RSD", JST_REC_RSD},
                                   {"Rec_Intrusion", JST_REC_INTRUSION},
                                   {"Rec_RegionEntrance", JST_REC_REGIONENTRANCE},
                                   {"Rec_RegionExiting", JST_REC_REGIONEXITING},
                                   {"Rec_Fire", JST_REC_FIRE},
                                   {"Rec_Measure", JST_REC_MEASURE},
                                   {"Rec_MultiTypeRecognition", JST_REC_MULTITYPE},
                                   /* capture */
                                   {"Cap_Normal", JST_CAP_NORMAL},
                                   {"Cap_Motion", JST_CAP_MOTION},
                                   {"Cap_IO", JST_CAP_IO},
                                   {"Cap_PIR", JST_CAP_PIR},
                                   {"Cap_Smart", JST_CAP_SMART},
                                   {"Cap_SoundDetection", JST_CAP_SD},
                                   {"Cap_VT", JST_CAP_VT},
                                   {"Cap_PID", JST_CAP_PID},
                                   {"Cap_LCD", JST_CAP_LCD},
                                   {"Cap_SOD", JST_CAP_SOD},
                                   {"Cap_PD", JST_CAP_PD},
                                   {"Cap_FD", JST_CAP_FD},
                                   {"Cap_CC", JST_CAP_CC},
                                   {"Cap_FR", JST_CAP_FR},
                                   {"Cap_FATT", JST_CAP_FATT},
                                   {"Cap_CD", JST_CAP_CD},
                                   {"Cap_QD", JST_CAP_QD},
                                   {"Cap_LPD", JST_CAP_LPD},
                                   {"Cap_LPR", JST_CAP_LPR},
                                   {"Cap_RSD", JST_CAP_RSD},
                                   {"Cap_Intrusion", JST_CAP_INTRUSION},
                                   {"Cap_RegionEntrance", JST_CAP_REGIONENTRANCE},
                                   {"Cap_RegionExiting", JST_CAP_REGIONEXITING},
                                   {"Cap_Fire", JST_CAP_FIRE},
                                   {"Cap_Measure", JST_CAP_MEASURE},
                                   {"Cap_MultiTypeRecognition", JST_CAP_MULTITYPE},
                                   /* event */
                                   {"Evt_Normal", JST_EVT_NORMAL},
                                   {"Evt_Motion", JST_EVT_MOTION},
                                   {"Evt_IO", JST_EVT_IO},
                                   {"Evt_PIR", JST_EVT_PIR},
                                   {"Evt_Smart", JST_EVT_SMART},
                                   {"Evt_SoundDetection", JST_EVT_SD},
                                   {"Evt_VT", JST_EVT_VT},
                                   {"Evt_PID", JST_EVT_PID},
                                   {"Evt_LCD", JST_EVT_LCD},
                                   {"Evt_SOD", JST_EVT_SOD},
                                   {"Evt_PD", JST_EVT_PD},
                                   {"Evt_FD", JST_EVT_FD},
                                   {"Evt_CC", JST_EVT_CC},
                                   {"Evt_FR", JST_EVT_FR},
                                   {"Evt_FATT", JST_EVT_FATT},
                                   {"Evt_CD", JST_EVT_CD},
                                   {"Evt_QD", JST_EVT_QD},
                                   {"Evt_LPD", JST_EVT_LPD},
                                   {"Evt_LPR", JST_EVT_LPR},
                                   {"Evt_RSD", JST_EVT_RSD},
                                   {"Evt_Intrusion", JST_EVT_INTRUSION},
                                   {"Evt_RegionEntrance", JST_EVT_REGIONENTRANCE},
                                   {"Evt_RegionExiting", JST_EVT_REGIONEXITING},
                                   {"EVT_Fire", JST_EVT_FIRE},
                                   {"EVT_Measure", JST_EVT_MEASURE},
                                   {"EVT_MultiTypeRecognition", JST_EVT_MULTITYPE},
                                   /* alarm out */
                                   {"Alm_Normal", JST_ALM_NORMAL},
                                   {"Alm_Motion", JST_ALM_MOTION},
                                   {"Alm_IO", JST_ALM_IO},
                                   {"Alm_PIR", JST_ALM_PIR},
                                   {"Alm_Smart", JST_ALM_SMART},
                                   {"Alm_SoundDetection", JST_ALM_SD},
                                   {"Alm_VT", JST_ALM_VT},
                                   {"Alm_PID", JST_ALM_PID},
                                   {"Alm_LCD", JST_ALM_LCD},
                                   {"Alm_SOD", JST_ALM_SOD},
                                   {"Alm_PD", JST_ALM_PD},
                                   {"Alm_FD", JST_ALM_FD},
                                   {"Alm_CC", JST_ALM_CC},
                                   {"Alm_FR", JST_ALM_FR},
                                   {"Alm_FATT", JST_ALM_FATT},
                                   {"Alm_CD", JST_ALM_CD},
                                   {"Alm_QD", JST_ALM_QD},
                                   {"Alm_LPD", JST_ALM_LPD},
                                   {"Alm_LPR", JST_ALM_LPR},
                                   {"Alm_RSD", JST_ALM_RSD},
                                   {"Alm_Intrusion", JST_ALM_INTRUSION},
                                   {"Alm_RegionEntrance", JST_ALM_REGIONENTRANCE},
                                   {"Alm_RegionExiting", JST_ALM_REGIONEXITING},
                                   {"Alm_Fire", JST_ALM_FIRE},
                                   {"Alm_Measure", JST_ALM_MEASURE},
                                   {"Alm_MultiTypeRecognition", JST_ALM_MULTITYPE},
                                   /*elm*/
                                   {"Elm_Normal", JST_ELM_NORMAL},
                                   {"Elm_Motion", JST_ELM_MOTION},
                                   {"Elm_IO", JST_ELM_IO},
                                   {"Elm_PIR", JST_ELM_PIR},
                                   {"Elm_Smart", JST_ELM_SMART},
                                   {"Elm_SoundDetection", JST_ELM_SD},
                                   {"Elm_VT", JST_ELM_VT},
                                   {"Elm_PID", JST_ELM_PID},
                                   {"Elm_LCD", JST_ELM_LCD},
                                   {"Elm_SOD", JST_ELM_SOD},
                                   {"Elm_PD", JST_ELM_PD},
                                   {"Elm_FD", JST_ELM_FD},
                                   {"Elm_CC", JST_ELM_CC},
                                   {"Elm_FR", JST_ELM_FR},
                                   {"Elm_FATT", JST_ELM_FATT},
                                   {"Elm_CD", JST_ELM_CD},
                                   {"Elm_QD", JST_ELM_QD},
                                   {"Elm_LPD", JST_ELM_LPD},
                                   {"Elm_LPR", JST_ELM_LPR},
                                   {"Elm_RSD", JST_ELM_RSD},
                                   {"Elm_Intrusion", JST_ELM_INTRUSION},
                                   {"Elm_RegionEntrance", JST_ELM_REGIONENTRANCE},
                                   {"Elm_RegionExiting", JST_ELM_REGIONEXITING},
                                   {"Elm_Fire", JST_ELM_FIRE},
                                   {"Elm_Measure", JST_ELM_MEASURE},
                                   {"Elm_MultiTypeRecognition", JST_ELM_MULTITYPE},
                                   /*FTP*/
                                   {"Ftp_Normal", JST_FTP_NORMAL},
                                   {"Ftp_Motion", JST_FTP_MOTION},
                                   {"Ftp_IO", JST_FTP_IO},
                                   {"Ftp_PIR", JST_FTP_PIR},
                                   {"Ftp_Smart", JST_FTP_SMART},
                                   {"Ftp_SoundDetection", JST_FTP_SD},
                                   {"Ftp_VT", JST_FTP_VT},
                                   {"Ftp_PID", JST_FTP_PID},
                                   {"Ftp_LCD", JST_FTP_LCD},
                                   {"Ftp_SOD", JST_FTP_SOD},
                                   {"Ftp_PD", JST_FTP_PD},
                                   {"Ftp_FD", JST_FTP_FD},
                                   {"Ftp_CC", JST_FTP_CC},
                                   {"Ftp_FR", JST_FTP_FR},
                                   {"Ftp_FATT", JST_FTP_FATT},
                                   {"Ftp_CD", JST_FTP_CD},
                                   {"Ftp_QD", JST_FTP_QD},
                                   {"Ftp_LPD", JST_FTP_LPD},
                                   {"Ftp_LPR", JST_FTP_LPR},
                                   {"Ftp_RSD", JST_FTP_RSD},
                                   {"Ftp_Intrusion", JST_FTP_INTRUSION},
                                   {"Ftp_RegionEntrance", JST_FTP_REGIONENTRANCE},
                                   {"Ftp_RegionExiting", JST_FTP_REGIONEXITING},
                                   {"Ftp_Fire", JST_FTP_FIRE},
                                   {"Ftp_Measure", JST_FTP_MEASURE},
                                   {"Ftp_MultiTypeRecognition", JST_FTP_MULTITYPE},
                                   /*vdl*/
                                   {"Vdl_Normal", JST_VDL_NORMAL},
                                   {"Vdl_Motion", JST_VDL_MOTION},
                                   {"Vdl_IO", JST_VDL_IO},
                                   {"Vdl_PIR", JST_VDL_PIR},
                                   {"Vdl_Smart", JST_VDL_SMART},
                                   {"Vdl_SoundDetection", JST_VDL_SD},
                                   {"Vdl_VT", JST_VDL_VT},
                                   {"Vdl_PID", JST_VDL_PID},
                                   {"Vdl_LCD", JST_VDL_LCD},
                                   {"Vdl_SOD", JST_VDL_SOD},
                                   {"Vdl_PD", JST_VDL_PD},
                                   {"Vdl_FD", JST_VDL_FD},
                                   {"Vdl_CC", JST_VDL_CC},
                                   {"Vdl_FR", JST_VDL_FR},
                                   {"Vdl_FATT", JST_VDL_FATT},
                                   {"Vdl_CD", JST_VDL_CD},
                                   {"Vdl_QD", JST_VDL_QD},
                                   {"Vdl_LPD", JST_VDL_LPD},
                                   {"Vdl_LPR", JST_VDL_LPR},
                                   {"Vdl_RSD", JST_VDL_RSD},
                                   {"Vdl_Intrusion", JST_VDL_INTRUSION},
                                   {"Vdl_RegionEntrance", JST_VDL_REGIONENTRANCE},
                                   {"Vdl_RegionExiting", JST_VDL_REGIONEXITING},
                                   {"Vdl_Fire", JST_VDL_FIRE},
                                   {"Vdl_Measure", JST_VDL_MEASURE},
                                   {"Vdl_MultiTypeRecognition", JST_VDL_MULTITYPE},
                                   /*cld*/
                                   {"Cld_Normal", JST_CLD_NORMAL},
                                   {"Cld_Motion", JST_CLD_MOTION},
                                   {"Cld_IO", JST_CLD_IO},
                                   {"Cld_PIR", JST_CLD_PIR},
                                   {"Cld_Smart", JST_CLD_SMART},
                                   {"Cld_SoundDetection", JST_CLD_SD},
                                   {"Cld_VT", JST_CLD_VT},
                                   {"Cld_PID", JST_CLD_PID},
                                   {"Cld_LCD", JST_CLD_LCD},
                                   {"Cld_SOD", JST_CLD_SOD},
                                   {"Cld_PD", JST_CLD_PD},
                                   {"Cld_FD", JST_CLD_FD},
                                   {"Cld_CC", JST_CLD_CC},
                                   {"Cld_FR", JST_CLD_FR},
                                   {"Cld_FATT", JST_CLD_FATT},
                                   {"Cld_CD", JST_CLD_CD},
                                   {"Cld_QD", JST_CLD_QD},
                                   {"Cld_LPD", JST_CLD_LPD},
                                   {"Cld_LPR", JST_CLD_LPR},
                                   {"Cld_RSD", JST_CLD_RSD},
                                   {"Cld_Intrusion", JST_CLD_INTRUSION},
                                   {"Cld_RegionEntrance", JST_CLD_REGIONENTRANCE},
                                   {"Cld_RegionExiting", JST_CLD_REGIONEXITING},
                                   {"Cld_Fire", JST_CLD_FIRE},
                                   {"Cld_Measure", JST_CLD_MEASURE},
                                   {"Cld_MultiTypeRecognition", JST_CLD_MULTITYPE},
                                   /*cdv*/
                                   {"Cdv_Normal", JST_CDV_NORMAL},
                                   {"Cdv_Motion", JST_CDV_MOTION},
                                   {"Cdv_IO", JST_CDV_IO},
                                   {"Cdv_PIR", JST_CDV_PIR},
                                   {"Cdv_Smart", JST_CDV_SMART},
                                   {"Cdv_SoundDetection", JST_CDV_SD},
                                   {"Cdv_VT", JST_CDV_VT},
                                   {"Cdv_PID", JST_CDV_PID},
                                   {"Cdv_LCD", JST_CDV_LCD},
                                   {"Cdv_SOD", JST_CDV_SOD},
                                   {"Cdv_PD", JST_CDV_PD},
                                   {"Cdv_FD", JST_CDV_FD},
                                   {"Cdv_CC", JST_CDV_CC},
                                   {"Cdv_FR", JST_CDV_FR},
                                   {"Cdv_FATT", JST_CDV_FATT},
                                   {"Cdv_CD", JST_CDV_CD},
                                   {"Cdv_QD", JST_CDV_QD},
                                   {"Cdv_LPD", JST_CDV_LPD},
                                   {"Cdv_LPR", JST_CDV_LPR},
                                   {"Cdv_RSD", JST_CDV_RSD},
                                   {"Cdv_Intrusion", JST_CDV_INTRUSION},
                                   {"Cdv_RegionEntrance", JST_CDV_REGIONENTRANCE},
                                   {"Cdv_RegionExiting", JST_CDV_REGIONEXITING},
                                   {"Cdv_Fire", JST_CDV_FIRE},
                                   {"Cdv_Measure", JST_CDV_MEASURE},
                                   {"Cdv_MultiTypeRecognition", JST_CDV_MULTITYPE},
                                   /*flt*/
                                   {"Flt_Normal", JST_FLT_NORMAL},
                                   {"Flt_Motion", JST_FLT_MOTION},
                                   {"Flt_IO", JST_FLT_IO},
                                   {"Flt_PIR", JST_FLT_PIR},
                                   {"Flt_Smart", JST_FLT_SMART},
                                   {"Flt_SoundDetection", JST_FLT_SD},
                                   {"Flt_VT", JST_FLT_VT},
                                   {"Flt_PID", JST_FLT_PID},
                                   {"Flt_LCD", JST_FLT_LCD},
                                   {"Flt_SOD", JST_FLT_SOD},
                                   {"Flt_PD", JST_FLT_PD},
                                   {"Flt_FD", JST_FLT_FD},
                                   {"Flt_CC", JST_FLT_CC},
                                   {"Flt_FR", JST_FLT_FR},
                                   {"Flt_FATT", JST_FLT_FATT},
                                   {"Flt_CD", JST_FLT_CD},
                                   {"Flt_QD", JST_FLT_QD},
                                   {"Flt_LPD", JST_FLT_LPD},
                                   {"Flt_LPR", JST_FLT_LPR},
                                   {"Flt_RSD", JST_FLT_RSD},
                                   {"Flt_Intrusion", JST_FLT_INTRUSION},
                                   {"Flt_RegionEntrance", JST_FLT_REGIONENTRANCE},
                                   {"Flt_RegionExiting", JST_FLT_REGIONEXITING},
                                   {"Flt_Fire", JST_FLT_FIRE},
                                   {"Flt_Measure", JST_FLT_MEASURE},
                                   {"Flt_MultiTypeRecognition", JST_FLT_MULTITYPE},
                                   /*srn*/
                                   {"Srn_Normal", JST_SRN_NORMAL},
                                   {"Srn_Motion", JST_SRN_MOTION},
                                   {"Srn_IO", JST_SRN_IO},
                                   {"Srn_PIR", JST_SRN_PIR},
                                   {"Srn_Smart", JST_SRN_SMART},
                                   {"Srn_SoundDetection", JST_SRN_SD},
                                   {"Srn_VT", JST_SRN_VT},
                                   {"Srn_PID", JST_SRN_PID},
                                   {"Srn_LCD", JST_SRN_LCD},
                                   {"Srn_SOD", JST_SRN_SOD},
                                   {"Srn_PD", JST_SRN_PD},
                                   {"Srn_FD", JST_SRN_FD},
                                   {"Srn_CC", JST_SRN_CC},
                                   {"Srn_FR", JST_SRN_FR},
                                   {"Srn_FATT", JST_SRN_FATT},
                                   {"Srn_CD", JST_SRN_CD},
                                   {"Srn_QD", JST_SRN_QD},
                                   {"Srn_LPD", JST_SRN_LPD},
                                   {"Srn_LPR", JST_SRN_LPR},
                                   {"Srn_RSD", JST_SRN_RSD},
                                   {"Srn_Intrusion", JST_SRN_INTRUSION},
                                   {"Srn_RegionEntrance", JST_SRN_REGIONENTRANCE},
                                   {"Srn_RegionExiting", JST_SRN_REGIONEXITING},
                                   {"Srn_Fire", JST_SRN_FIRE},
                                   {"Srn_Measure", JST_SRN_MEASURE},
                                   {"Srn_MultiTypeRecognition", JST_SRN_MULTITYPE},
                                   /*eft*/
                                   {"Eft_Normal", JST_EFT_NORMAL},
                                   {"Eft_Motion", JST_EFT_MOTION},
                                   {"Eft_IO", JST_EFT_IO},
                                   {"Eft_PIR", JST_EFT_PIR},
                                   {"Eft_Smart", JST_EFT_SMART},
                                   {"Eft_SoundDetection", JST_EFT_SD},
                                   {"Eft_VT", JST_EFT_VT},
                                   {"Eft_PID", JST_EFT_PID},
                                   {"Eft_LCD", JST_EFT_LCD},
                                   {"Eft_SOD", JST_EFT_SOD},
                                   {"Eft_PD", JST_EFT_PD},
                                   {"Eft_FD", JST_EFT_FD},
                                   {"Eft_CC", JST_EFT_CC},
                                   {"Eft_FR", JST_EFT_FR},
                                   {"Eft_FATT", JST_EFT_FATT},
                                   {"Eft_CD", JST_EFT_CD},
                                   {"Eft_QD", JST_EFT_QD},
                                   {"Eft_LPD", JST_EFT_LPD},
                                   {"Eft_LPR", JST_EFT_LPR},
                                   {"Eft_RSD", JST_EFT_RSD},
                                   {"Eft_Intrusion", JST_EFT_INTRUSION},
                                   {"Eft_RegionEntrance", JST_EFT_REGIONENTRANCE},
                                   {"Eft_RegionExiting", JST_EFT_REGIONEXITING},
                                   {"Eft_Fire", JST_EFT_FIRE},
                                   {"Eft_Measure", JST_EFT_MEASURE},
                                   {"Eft_MultiTypeRecognition", JST_EFT_MULTITYPE},
                                   /*other*/
                                   {"Sch_Image", JST_IMAGE_SET},
                                   {"Sch_IRmode", JST_IRCUT_MODE},
                                   {"Fun_FD", JST_FUN_FD},
                                   {"Fun_PVD", JST_FUN_PVD},
                                   {"Fun_PID", JST_FUN_PID},
                                   {"Fun_LCD", JST_FUN_LCD},
                                   {"Fun_SOD", JST_FUN_SOD},
                                   {"Fun_CC", JST_FUN_CC},
                                   {"Fun_HM", JST_FUN_HM},
                                   {"Fun_CD", JST_FUN_CD},
                                   {"Fun_QD", JST_FUN_QD},
                                   {"Fun_LPD", JST_FUN_LPD},
                                   {"Fun_RSD", JST_FUN_RSD},
                                   {"Track_PD", JST_TRACK_PD},
                                   {"Fun_Intrusion", JST_FUN_INTRUSION},
                                   {"Fun_RegionEntrance", JST_FUN_REGIONENTRANCE},
                                   {"Fun_RegionExiting", JST_FUN_REGIONEXITING},
                                   {"Fun_FireDetec", JST_FUN_FIRE},
                                   {"Fun_Measure", JST_FUN_MEASURE},
                                   {"Fun_Deterrence", JST_FUN_DETERRENCE},
                                   {"Fun_IO", JST_FUN_IO},
                                   {"Fun_Motion", JST_FUN_MOTION},
                                   {"Fun_OD", JST_FUN_OD},
                                   {"Fun_Sound", JST_FUN_SOUND},
                                   {"Sch_Image_normal", JST_IMG_SCH},
                                   {"Sch_Moblie_Push", JST_FUN_MOBILEPUSH},
                                   {"FUN_OUTPUT", JST_FUN_OUTPUT},
                                   {"Sch_Alarm_Disarming", JST_FUM_DISARMING},
                                   {"Sch_Scenarioization", JST_SCENARIOIZATION},
                                   {"Sch_MultiTypeRecognition", JST_FUN_MULTITYPE},
                                   {"Fun_Pir", JST_FUN_PIR}};

        tsz = (int)(sizeof(t_Typeidx) / sizeof(*t_Typeidx));
        for (i = 0; i < tsz; i++)
        {
            _schParmStrucKeyStrMap[t_Typeidx[i]._name] = t_Typeidx[i]._type;
            _schParmStrucKeyIntMap[t_Typeidx[i]._type] = t_Typeidx[i]._name;
        }

        _fg_init_schStructKey = true;
        return true;
    }

    bool IpcJParmManage::GetParmStructName(unsigned int tyIdx, std::string &structName)
    {
        TypeDataIntMap::iterator it;

        it = _parmStrucKeyIntMap.find(tyIdx);
        if (it != _parmStrucKeyIntMap.end())
        {
            structName = it->second;
            return true;
        }

        return false;
    }

    std::string IpcJParmManage::GetParmStructName(unsigned int tyIdx)
    {
        std::string tstr;

        if (true == GetParmStructName(tyIdx, tstr))
        {
            return tstr;
        }

        return std::string("UnknowTyIdx");
    }

    /* schedule */
    bool IpcJParmManage::GetSchParmStructName(unsigned int tyIdx, std::string &structName)
    {
        TypeDataIntMap::iterator it;

        it = _schParmStrucKeyIntMap.find(tyIdx);
        if (it != _schParmStrucKeyIntMap.end())
        {
            structName = it->second;
            return true;
        }

        return false;
    }

    std::string IpcJParmManage::GetSchParmStructName(unsigned int tyIdx)
    {
        std::string tstr;

        if (true == GetSchParmStructName(tyIdx, tstr))
        {
            return tstr;
        }

        return std::string("UnknowTyIdx");
    }

    bool IpcJParmManage::GetSchParmStructIndex(const std::string &structName, unsigned int &tyIdx)
    {
        TypeDataStrMap::iterator it;
        it = _schParmStrucKeyStrMap.find(structName);
        if (it != _schParmStrucKeyStrMap.end())
        {
            tyIdx = (unsigned int)(it->second);
            return true;
        }

        return false;
    }

    bool IpcJParmManage::ChkSupportSchType(unsigned int jsAreaParamType, unsigned int schedType)
    {
        JAreaDataMapSet::iterator it_set = _jSchAreaMapSet.find(jsAreaParamType);
        if (it_set != _jSchAreaMapSet.end())
        {
            IpcJsonParamSet::iterator it = it_set->second.find(schedType);
            if (it != it_set->second.end())
            {
                return true;
            }
        }

        return false;
    }

    /* schedule */

    void IpcJParmManage::AddNeedDefaultParamType(int type)
    {
        _needDefaultParamSet.insert(type);
    }

    bool IpcJParmManage::GetParmStructIndex(const std::string &structName, unsigned int &tyIdx)
    {
        TypeDataStrMap::iterator it;

        it = _parmStrucKeyStrMap.find(structName);
        if (it != _parmStrucKeyStrMap.end())
        {
            tyIdx = (unsigned int)(it->second);
            return true;
        }

        return false;
    }

    void IpcJParmManage::InitSysParam()
    {
        _configSupportParamType();
        _configSupportScheduleType();
        _initJAreaDataMapSet();    
        _initJSchAreaDataMapSet(); 
        New_InitManageSys();

        ReadOnlyparam_t stReadOnlyParam = {0};
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
        IpcSysJsonPara::AUTO_FOCUS_INFO_T stAutoFocusInfo[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusInfo);
        unsigned int u32ChnParamBit = 0;

#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            if (stReadOnlyParam.ChnsCalibValue[s32Chn].ztoc == 1)
            {
                stAutoFocusInfo[s32Chn].ZoomPos = stReadOnlyParam.ChnsCalibValue[s32Chn].zoompos;
                stAutoFocusInfo[s32Chn].FocusPos = stReadOnlyParam.ChnsCalibValue[s32Chn].focuspos;
                stReadOnlyParam.ChnsCalibValue[s32Chn].ztoc = 0;
                SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            }
        }
#else
        if (stReadOnlyParam.CalibValue.ztoc == 1)
        {
            stAutoFocusInfo[0].ZoomPos = stReadOnlyParam.CalibValue.zoompos;
            stAutoFocusInfo[0].FocusPos = stReadOnlyParam.CalibValue.focuspos;
            stReadOnlyParam.CalibValue.ztoc = 0;
            SET_BIT_UNINT(&u32ChnParamBit, 0);
        }
#endif

        if (u32ChnParamBit)
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusInfo, u32ChnParamBit, true);
            pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam);
        }

        IpcSysJsonPara::UserParam_t userParam[MAX_USER_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam);
        if (0 == userParam[0].FirstLoginFlag && 0 == userParam[0].RecoverPasswordFlag)
        {
            const IpcSysJsonPara::RecoverPwd_Param_t *pstRecoverPwd = NULL;
            GetStructPtrM(pstRecoverPwd, IpcSysJsonPara::RecoverPwd_Param_t, IpcSysJsonPara::TYPE_RECOVERPWD);
            
            if (pstRecoverPwd->_useAnswer || pstRecoverPwd->_useEmail || pstRecoverPwd->_useCertificate || pstRecoverPwd->_useSuperPwd)
            {
                userParam[0].RecoverPasswordFlag = 1;
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam, false);
            }
        }
    }

    void IpcJParmManage::jsonDefaultVoiceAlarm()
    {
        IpcSysJsonPara::FloodLightParam_t NewFloodParam[MAX_CHN_NUM];
        this->GetParameterWithoutLock(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, NewFloodParam);

        for (int chn = 0; chn < MAX_CHN_NUM; chn++)
        {
            NewFloodParam[chn].SirenSwitch = SWITCH_OFF;
            NewFloodParam[chn].SirenTime = 10;

#ifdef __PLATFORM_NT9856X__
            NewFloodParam[chn].SirenType = 0;
#else
            if (m_pstFuncSwitch->AudioAlarmFlag) 
            {
                NewFloodParam[chn].SirenType = 0;

                std::shared_ptr<SirenDataInfo_t> Siren_HeadInfo = std::make_shared<SirenDataInfo_t>();
                Siren_HeadInfo.get()->num = 0;
                std::vector<char> vHeadWrite(WRITE_BLOCK_SIZE, 0x0);

                for (int i = 0; i < 3; i++) 
                {
                    Siren_HeadInfo.get()->data[i].size[0] = (unsigned long int)-1;
                    Siren_HeadInfo.get()->data[i].size[1] = (unsigned long int)-1;
                    Siren_HeadInfo.get()->data[i].pos = 0xffffffff;
                    rs_sprintf_s(Siren_HeadInfo.get()->data[i].name, sizeof(Siren_HeadInfo.get()->data[i].name), "User-defined%d", i + 1);
                    rs_memset_s(Siren_HeadInfo.get()->data[i].integrality, sizeof(Siren_HeadInfo.get()->data[i].integrality), 0, sizeof(Siren_HeadInfo.get()->data[i].integrality));
                }

                rs_memcpy_s(vHeadWrite.data(), vHeadWrite.size(), Siren_HeadInfo.get(), sizeof(SirenDataInfo_t));
                LightSiren_Manager::Instance()->WriteVoiceToFlash(vHeadWrite, 0);
            }
#endif
        }

        this->SetParameterWithoutLock(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, NewFloodParam);
    }

    void IpcJParmManage::GetParameter(unsigned int jtype, void *param, int opertype)
    {
        pthread_rwlock_rdlock(&m_paraLock);
        GetParameterWithoutLock(jtype, param, opertype);
        pthread_rwlock_unlock(&m_paraLock);
    }

    void IpcJParmManage::GetParameterWithoutLock(unsigned int jtype, void *param, int opertype)
    {
        if (jtype == TYPE_KEY)
        {
            rs_memcpy_s(param, sizeof(KeyParam_t), &IpcJParmManage::Instance().m_pIpcDeviceParam->KeyParam, sizeof(KeyParam_t));
            return;
        }

        unsigned int areaId;
        bool getAreaEnum = _getJAreaParamEnum(jtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetParmStructName(jtype).c_str());
            return;
        }

        auto it_area = _parmAreaMap.find(areaId);
        if (it_area != _parmAreaMap.end())
        {
            JsonParamArea *pjsonArea = it_area->second;
            if (pjsonArea != NULL)
            {
                pjsonArea->GetBaseParamStructData(jtype, param, opertype);
            }
        }
    }

    void IpcJParmManage::SetParameter(const char *CallerName, int line, unsigned int jtype, void *param, bool bSaveToFlash, void (*cb)(bool))
    {
        pthread_rwlock_wrlock(&m_paraLock);
        SetParameterWithoutLock(jtype, param);
        pthread_rwlock_unlock(&m_paraLock);

        if (bSaveToFlash)
        {
            writeToFlash(CallerName, line, FLASH_PARAM_ALL, cb);
        }
    }

    void IpcJParmManage::SetParameterWithoutLock(unsigned int jtype, void *param, unsigned char indexbit)
    {
        if (jtype == TYPE_KEY)
        {
            if (NULL != param)
            {
                rs_memcpy_s(&IpcJParmManage::Instance().m_pIpcDeviceParam->KeyParam, sizeof(KeyParam_t), param, sizeof(KeyParam_t));
            }
            return;
        }

        unsigned int areaId;
        bool getAreaEnum = _getJAreaParamEnum(jtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetParmStructName(jtype).c_str());
            return;
        }

        auto it_area = _parmAreaMap.find(areaId);
        if (it_area != _parmAreaMap.end())
        {
            JsonParamArea *pjsonArea = it_area->second;
            if (pjsonArea != NULL)
            {
                pjsonArea->SetBaseParamStructData(jtype, param, indexbit);

                std::string areaName, jsonParm;
                _getParmAreaKeyName(areaId, areaName);
                pjsonArea->StrucData2StrJson(areaName, jsonParm);
                pjsonArea->SetStringJsonParam(jsonParm);
            }
        }
    }

    void IpcJParmManage::SetChnParameter(const char *CallerName, int line, unsigned int jtype, void *param, unsigned char indexbit, bool bSaveToFlash, void (*cb)(bool))
    {
        pthread_rwlock_wrlock(&m_paraLock);
        SetParameterWithoutLock(jtype, param, indexbit);
        pthread_rwlock_unlock(&m_paraLock);

        if (bSaveToFlash)
        {
            writeToFlash(CallerName, line, FLASH_PARAM_ALL, cb);
        }
    }

    void IpcJParmManage::SaveParameter(const char *CallerName, int line, const SaveParamType_E saveParamType, void (*cb)(bool))
    {
        writeToFlash(CallerName, line, (HandleFlashType_E)saveParamType, cb);
    }

    unsigned int IpcJParmManage::getParamstructSize(unsigned int jtype)
    {
        if (jtype == TYPE_KEY)
        {
            return sizeof(IpcJParmManage::Instance().m_pIpcDeviceParam->KeyParam);
        }

        unsigned int areaId;
        bool getAreaEnum = _getJAreaParamEnum(jtype, areaId);
        if (!getAreaEnum)
        {
            CDEBUG(DBG_COLOR_YELLOW, "Please attention, param [%s] get enum failed, may not exist", GetParmStructName(jtype).c_str());
            return 0;
        }

        auto it_area = _parmAreaMap.find(areaId);
        if (it_area != _parmAreaMap.end())
        {
            JsonParamArea *pjsonArea = it_area->second;
            if (pjsonArea != NULL)
            {
                return pjsonArea->GetBaseParamStructSize(jtype);
            }
        }

        return 0;
    }

    void IpcJParmManage::DefaultParameter(unsigned int jtype)
    {
        pthread_rwlock_wrlock(&m_paraLock);
        if (jtype == TYPE_VoiceAlarm_PARAM)
        {
            jsonDefaultVoiceAlarm();
            pthread_rwlock_unlock(&m_paraLock);
            return;
        }

        unsigned int areaId;
        bool getAreaEnum = _getJAreaParamEnum(jtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s)%u called failure!!!",
                  IpcJParmManage::Instance().GetParmStructName(jtype).c_str(), jtype);
            pthread_rwlock_unlock(&m_paraLock);
            return;
        }

        auto it_area = _parmAreaMap.find(areaId);
        if (it_area != _parmAreaMap.end())
        {
            JsonParamArea *pjsonArea = it_area->second;
            if (pjsonArea != NULL)
            {
                pjsonArea->DefaultBaseParamStructData(jtype);

                std::string areaName, jsonParm;
                _getParmAreaKeyName(areaId, areaName);
                pjsonArea->StrucData2StrJson(areaName, jsonParm);
                pjsonArea->SetStringJsonParam(jsonParm);
            }
        }
        pthread_rwlock_unlock(&m_paraLock);
    }

    void IpcJParmManage::DefaultParameter(unsigned int jtype, unsigned char chn)
    {
        pthread_rwlock_wrlock(&m_paraLock);
        if (jtype == TYPE_VoiceAlarm_PARAM)
        {
            jsonDefaultVoiceAlarm();
            pthread_rwlock_unlock(&m_paraLock);
            return;
        }

        unsigned int areaId;
        bool getAreaEnum = _getJAreaParamEnum(jtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s)%u called failure!!!",
                  IpcJParmManage::Instance().GetParmStructName(jtype).c_str(), jtype);
            pthread_rwlock_unlock(&m_paraLock);
            return;
        }

        auto it_area = _parmAreaMap.find(areaId);
        if (it_area != _parmAreaMap.end())
        {
            JsonParamArea *pjsonArea = it_area->second;
            if (pjsonArea != NULL)
            {
                pjsonArea->DefaultBaseParamStructData(jtype, chn);

                std::string areaName, jsonParm;
                _getParmAreaKeyName(areaId, areaName);
                pjsonArea->StrucData2StrJson(areaName, jsonParm);
                pjsonArea->SetStringJsonParam(jsonParm);
            }
        }
        pthread_rwlock_unlock(&m_paraLock);
    }

    void IpcJParmManage::ValidateAllParam()
    {
        for (auto it = _parmAreaMap.begin(); it != _parmAreaMap.end(); ++it)
        {
            if (it->first >= AREA_TY_PM_SYSTEM && it->first < AREA_TY_PM_JSTSCH_RECCAP)
            {
                JsonParamArea *pjsonArea = it->second;
                if (pjsonArea != NULL)
                {
                    pjsonArea->ValidateAreaParam();
                }
            }
        }
    }

    void IpcJParmManage::DefaultAllParam(bool ignoreVoiceAlarm)
    {
        for (unsigned int i = TYPE_SYSTEM_GENERAL; i < JPT_MAX; i++)
        {
            if (i == TYPE_VoiceAlarm_PARAM && ignoreVoiceAlarm)
                continue;
            DefaultParameter(i);
        }

#if __RS_DOME__
        IpcSysJsonPara::DomeParam_t stDomeParam;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);

        for (RS_U8 i = 0; i < MAX_COVER_NUM; i++)
        {
            stDomeParam.stDomePrivateParam.stPrivate_point[i].PresetBusy = 0;
        }

        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
#endif

        if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
        {
            DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
            CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_CMD_DEFAULT, &PtzCtrlInfo);
        }
    }

    void IpcJParmManage::LoadAllDefaultParam(bool ignoreVoiceAlarm)
    {
        for (int arearID = AREA_TY_PM_SYSTEM; arearID < AREA_TY_PM_MAX; arearID++)
        {
            TypeDataStrMap::iterator it;
            for (it = _parmAreaKeyMap.begin(); it != _parmAreaKeyMap.end(); ++it)
            {
                if (it->second == arearID)
                {
                    LoadJsonAreaParm(arearID, "");
                }
            }
        }

        DefaultAllParam(ignoreVoiceAlarm);
        std::vector<unsigned int> DefaultScheduleVec;
        for (int index = IpcSysJsonPara::TYPE_SCHEDULE_IMAGE; index < IpcSysJsonPara::TYPE_SCHEDULE_MAX; index++)
        {
            DefaultScheduleVec.clear();
            pIpcJParmManage().GetDefaultScheduleVec((IpcSysJsonPara::DefaultScheduleType)index, DefaultScheduleVec);

            for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
            {
                pIpcJParmManage().DefaultScheduleParameter(DefaultScheduleVec, s32Chn);
            }
        }
        ValidateAllParam();
    }

    bool IpcJParmManage::_initDbSchSet()
    {
#if defined(_SUPPORT_INT_V3_)
        if (m_pstFuncSwitch->SupportAIv2Analisys)
        {
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
            {
                if (m_pstFuncSwitch->u8IOAlarmOutNum)
                {
                    _dbSchSet.insert(JST_ALM_FR);
                }
                if (m_pstFuncSwitch->EmailEnable)
                {
                    _dbSchSet.insert(JST_ELM_FR);
                }
                if (m_pstFuncSwitch->FtpEnable)
                {
                    _dbSchSet.insert(JST_FTP_FR);
                }
                if (m_pstFuncSwitch->DropBoxEnable)
                {
                    _dbSchSet.insert(JST_CLD_FR);
                }
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
            {
                if (m_pstFuncSwitch->u8IOAlarmOutNum)
                {
                    _dbSchSet.insert(JST_ALM_LPR);
                }
                if (m_pstFuncSwitch->EmailEnable)
                {
                    _dbSchSet.insert(JST_ELM_LPR);
                }
                if (m_pstFuncSwitch->FtpEnable)
                {
                    _dbSchSet.insert(JST_FTP_LPR);
                }
                if (m_pstFuncSwitch->DropBoxEnable)
                {
                    _dbSchSet.insert(JST_CLD_LPR);
                }
            }
        }
#endif

        return true;
    }

    bool IpcJParmManage::checkDbSchtype(unsigned int jschtype)
    {
        auto it = _dbSchSet.find(jschtype);
        if (it != _dbSchSet.end())
        {
            return true;
        }
        return false;
    }

    bool IpcJParmManage::GetScheduleParameter(unsigned int jschtype, std::vector<schedule_group_data> &param, unsigned char chn, int opertype)
    {
        unsigned int areaId;
        bool getAreaEnum = _getJSchAreaParamEnum(jschtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
            return false;
        }

        JsonScheduleParamArea *pjsonSchArea = NULL;
        auto it_area = _scheduleParmAreaMap.find(areaId);
        if (it_area != _scheduleParmAreaMap.end())
        {
            pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                pjsonSchArea->GetBaseScheduleParameter(jschtype, param, chn, opertype);
            }
        }
        return true;
    }

    bool IpcJParmManage::SetScheduleParameter(unsigned int jschtype, std::vector<schedule_group_data> &param, unsigned char chn, bool bSaveToFlash)
    {
        unsigned int areaId;

        auto it = _jSchIpcSupportSet.find(jschtype);
        if (it == _jSchIpcSupportSet.end())
        {
            return false;
        }

        bool getAreaEnum = _getJSchAreaParamEnum(jschtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
            return false;
        }

        pthread_rwlock_wrlock(&m_paraLock);
        auto it_area = _scheduleParmAreaMap.find(areaId);
        if (it_area != _scheduleParmAreaMap.end())
        {
            JsonScheduleParamArea *pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                pjsonSchArea->SetBaseScheduleParameter(jschtype, param, chn);

                std::string areaName, jsonParm;
                _getParmAreaKeyName(areaId, areaName);
                pjsonSchArea->StrucData2StrJson(areaName, jsonParm);
                pjsonSchArea->SetStringJsonParam(jsonParm);
            }
        }
        pthread_rwlock_unlock(&m_paraLock);

        if (bSaveToFlash)
        {
            writeToFlash(__func__, __LINE__, FLASH_PARAM_ALL);
        }
        return true;
    }

    bool IpcJParmManage::GetScheduleParameter(unsigned int grpid, unsigned int jschtype, std::vector<schedule_group_data> &param, unsigned char chn)
    {
        unsigned int areaId;
        bool getAreaEnum = _getJSchAreaParamEnum(jschtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
            return false;
        }

        JsonScheduleParamArea *pjsonSchArea = NULL;
        auto it_area = _scheduleParmAreaMap.find(areaId);
        if (it_area != _scheduleParmAreaMap.end())
        {
            pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                if (checkDbSchtype(jschtype))
                    pjsonSchArea->GetBaseScheduleParameterGrp(grpid, jschtype, param, chn);
            }
        }
        return true;
    }

    bool IpcJParmManage::SetScheduleParameter(unsigned int grpid, unsigned int jschtype, std::vector<schedule_group_data> &param, unsigned char chn, bool bSaveToFlash)
    {
        unsigned int areaId;

        auto it = _jSchIpcSupportSet.find(jschtype);
        if (it == _jSchIpcSupportSet.end())
        {
            return false;
        }

        bool getAreaEnum = _getJSchAreaParamEnum(jschtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
            return false;
        }

        pthread_rwlock_wrlock(&m_paraLock);
        JsonScheduleParamArea *pjsonSchArea = NULL;
        auto it_area = _scheduleParmAreaMap.find(areaId);
        if (it_area != _scheduleParmAreaMap.end())
        {
            pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                pjsonSchArea->SetBaseScheduleParameterGrp(grpid, jschtype, param, chn);

                std::string areaName, jsonParm;
                _getParmAreaKeyName(areaId, areaName);
                pjsonSchArea->StrucData2StrJson(areaName, jsonParm);
                pjsonSchArea->SetStringJsonParam(jsonParm);
            }
        }
        pthread_rwlock_unlock(&m_paraLock);

        if (bSaveToFlash)
        {
            writeToFlash(__func__, __LINE__, FLASH_PARAM_ALL);
        }
        return true;
    }

    void IpcJParmManage::GetScheduleType(unsigned int &jschtype)
    {
        if (jschtype >= JST_REC_NORMAL && jschtype <= JST_REC_RSD)
        {
            if (jschtype != JST_REC_IO && jschtype != JST_REC_MOTION)
            {
                jschtype = JST_REC_NORMAL;
            }
        }
        else if (jschtype >= JST_CAP_NORMAL && jschtype <= JST_CAP_RSD)
        {
            if (jschtype != JST_CAP_IO && jschtype != JST_CAP_MOTION)
            {
                jschtype = JST_CAP_NORMAL;
            }
        }
        else if (jschtype >= JST_EVT_NORMAL && jschtype <= JST_EVT_RSD)
        {
            jschtype = JST_EVT_NORMAL;
        }
        else if (jschtype >= JST_ALM_NORMAL && jschtype <= JST_ALM_RSD)
        {
            jschtype = JST_ALM_NORMAL;
        }
        else if (jschtype >= JST_ELM_NORMAL && jschtype <= JST_ELM_RSD)
        {
            jschtype = JST_ELM_NORMAL;
        }
        else if (jschtype >= JST_FTP_NORMAL && jschtype <= JST_FTP_RSD)
        {
            jschtype = JST_FTP_NORMAL;
        }
        else if (jschtype >= JST_VDL_NORMAL && jschtype <= JST_VDL_RSD)
        {
            jschtype = JST_VDL_NORMAL;
        }
        else if (jschtype >= JST_CLD_NORMAL && jschtype <= JST_CLD_RSD)
        {
            jschtype = JST_CLD_NORMAL;
        }
        else if (jschtype >= JST_CDV_NORMAL && jschtype <= JST_CDV_RSD)
        {
            jschtype = JST_CDV_NORMAL;
        }
        else if (jschtype >= JST_FLT_NORMAL && jschtype <= JST_FLT_RSD)
        {
            jschtype = JST_FUN_DETERRENCE;
        }
        else if (jschtype >= JST_SRN_NORMAL && jschtype <= JST_SRN_RSD)
        {
            jschtype = JST_SRN_NORMAL;
        }
        else if (jschtype >= JST_EFT_NORMAL && jschtype <= JST_EFT_RSD)
        {
            jschtype = JST_FUN_DETERRENCE;
        }
    }

    bool IpcJParmManage::GetScheduleParameter(unsigned int jschtype, RS_U8 param[8][48], unsigned char chn)
    {
        GetScheduleType(jschtype); 
        unsigned int areaId;
        bool getAreaEnum = _getJSchAreaParamEnum(jschtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
            return false;
        }

        JsonScheduleParamArea *pjsonSchArea = NULL;
        auto it_area = _scheduleParmAreaMap.find(areaId);
        if (it_area != _scheduleParmAreaMap.end())
        {
            pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                pjsonSchArea->GetBaseScheduleParameter(jschtype, param, chn);
            }
        }
        return true;
    }

    bool IpcJParmManage::SetScheduleParameter(unsigned int jschtype, RS_U8 param[8][48], unsigned char chn, bool bSaveToFlash)
    {
        unsigned int areaId;
        GetScheduleType(jschtype); 

        auto it = _jSchIpcSupportSet.find(jschtype);
        if (it == _jSchIpcSupportSet.end())
        {
            return false;
        }

        bool getAreaEnum = _getJSchAreaParamEnum(jschtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
            return false;
        }

        pthread_rwlock_wrlock(&m_paraLock);
        auto it_area = _scheduleParmAreaMap.find(areaId);
        if (it_area != _scheduleParmAreaMap.end())
        {
            JsonScheduleParamArea *pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                pjsonSchArea->SetBaseScheduleParameter(jschtype, param, chn);

                std::string areaName, jsonParm;
                _getParmAreaKeyName(areaId, areaName);
                pjsonSchArea->StrucData2StrJson(areaName, jsonParm);
                pjsonSchArea->SetStringJsonParam(jsonParm);
            }
        }
        pthread_rwlock_unlock(&m_paraLock);

        if (bSaveToFlash)
        {
            writeToFlash(__func__, __LINE__, FLASH_PARAM_ALL);
        }
        return true;
    }

    bool IpcJParmManage::GetScheduleParameter(unsigned int grpid, unsigned int jschtype, RS_U8 param[8][48], unsigned char chn)
    {
        GetScheduleType(jschtype); 
        unsigned int areaId;
        bool getAreaEnum = _getJSchAreaParamEnum(jschtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
            return false;
        }

        JsonScheduleParamArea *pjsonSchArea = NULL;
        auto it_area = _scheduleParmAreaMap.find(areaId);
        if (it_area != _scheduleParmAreaMap.end())
        {
            pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                if (checkDbSchtype(jschtype))
                    pjsonSchArea->GetBaseScheduleParameterGrp(grpid, jschtype, param, chn);
            }
        }
        return true;
    }

    bool IpcJParmManage::SetScheduleParameter(unsigned int grpid, unsigned int jschtype, RS_U8 param[8][48], unsigned char chn, bool bSaveToFlash)
    {
        GetScheduleType(jschtype); 
        unsigned int areaId;

        auto it = _jSchIpcSupportSet.find(jschtype);
        if (it == _jSchIpcSupportSet.end())
        {
            return false;
        }

        bool getAreaEnum = _getJSchAreaParamEnum(jschtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
            return false;
        }

        pthread_rwlock_wrlock(&m_paraLock);
        JsonScheduleParamArea *pjsonSchArea = NULL;
        auto it_area = _scheduleParmAreaMap.find(areaId);
        if (it_area != _scheduleParmAreaMap.end())
        {
            pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                pjsonSchArea->SetBaseScheduleParameterGrp(grpid, jschtype, param, chn);

                std::string areaName, jsonParm;
                _getParmAreaKeyName(areaId, areaName);
                pjsonSchArea->StrucData2StrJson(areaName, jsonParm);
                pjsonSchArea->SetStringJsonParam(jsonParm);
            }
        }
        pthread_rwlock_unlock(&m_paraLock);

        if (bSaveToFlash)
        {
            writeToFlash(__func__, __LINE__, FLASH_PARAM_ALL);
        }
        return true;
    }

    void IpcJParmManage::GetDefaultScheduleVec(DefaultScheduleType type, std::vector<unsigned int> &DefaultScheduleVec)
    {
        int i = 0;
        if (type == TYPE_SCHEDULE_IMAGE)
        {
            DefaultScheduleVec.push_back(JST_IMAGE_SET);
            DefaultScheduleVec.push_back(JST_IRCUT_MODE);
            DefaultScheduleVec.push_back(JST_FLT_NORMAL); 
            DefaultScheduleVec.push_back(JST_IMG_SCH);
        }
        else if (type == TYPE_SCHEDULE_NORMALRECORD)
        {
            DefaultScheduleVec.push_back(JST_REC_NORMAL);
            DefaultScheduleVec.push_back(JST_REC_MOTION);
            DefaultScheduleVec.push_back(JST_REC_IO);
        }
        else if (type == TYPE_SCHEDULE_CAPTURE)
        {
            DefaultScheduleVec.push_back(JST_CAP_NORMAL);
            DefaultScheduleVec.push_back(JST_CAP_MOTION);
            DefaultScheduleVec.push_back(JST_CAP_IO);
        }
        else if (type == TYPE_SCHEDULE_EVENT)
        {
            DefaultScheduleVec.push_back(JST_EVT_NORMAL);
            DefaultScheduleVec.push_back(JST_FUN_DETERRENCE);
            DefaultScheduleVec.push_back(JST_SRN_NORMAL);
            DefaultScheduleVec.push_back(JST_FUN_IO);
            DefaultScheduleVec.push_back(JST_FUN_OUTPUT);
            DefaultScheduleVec.push_back(JST_FUM_DISARMING);
            DefaultScheduleVec.push_back(JST_FUN_PIR);
        }
        else if (type == TYPE_SCHEDULE_INT)
        {
            DefaultScheduleVec.push_back(JST_FUN_MOTION);
            for (i = JST_FUN_FD; i <= JST_FUN_MULTITYPE; i++)
            {
                DefaultScheduleVec.push_back(i);
            }

            DefaultScheduleVec.push_back(JST_FUN_OD);
#ifdef _SUPPORT_AUDIODETECTION_
            DefaultScheduleVec.push_back(JST_FUN_SOUND);
#endif

#if defined(_SDK_NT98528_) || defined(__PLATFORM_MTK_SSC379G__)
            if (m_pstFuncSwitch->IsRsDomeProduct)
            {
                DefaultScheduleVec.push_back(JST_TRACK_PD);
            }
#elif defined(_SDK_NT98529_)
            if (m_pstFuncSwitch->IsRsDomeProduct && m_pstFuncSwitch->SupportMcuDome)
            {
                DefaultScheduleVec.push_back(JST_TRACK_PD);
            }
#endif
        }
        else if (type == TYPE_SCHEDULE_NETWORK)
        {
            DefaultScheduleVec.push_back(JST_ELM_NORMAL);
        }
        else if (type == TYPE_SCHEDULE_DEVICE)
        {
            DefaultScheduleVec.push_back(JST_CLD_NORMAL);
            DefaultScheduleVec.push_back(JST_CDV_NORMAL);
            DefaultScheduleVec.push_back(JST_FUN_MOBILEPUSH);
        }
    }

    bool IpcJParmManage::DefaultScheduleParameter(std::vector<unsigned int> DefaultScheduleVec, unsigned char chn)
    {
        if (DefaultScheduleVec.empty())
        {
            CDEBUG(DBG_COLOR_RED, "[CH%d] DefaultScheduleVec is empty", chn + 1);
            return false;
        }

        pthread_rwlock_wrlock(&m_paraLock);
        for (auto it_area = _scheduleParmAreaMap.begin(); it_area != _scheduleParmAreaMap.end(); it_area++)
        {
            JsonScheduleParamArea *pjsonSchArea = NULL;
            pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                pjsonSchArea->DefaultBaseScheduleParameter(DefaultScheduleVec, chn);

                std::string areaName, jsonParm;
                _getParmAreaKeyName(it_area->first, areaName);
                pjsonSchArea->StrucData2StrJson(areaName, jsonParm);
                pjsonSchArea->SetStringJsonParam(jsonParm);
            }
        }
        pthread_rwlock_unlock(&m_paraLock);
        return true;
    }

    bool IpcJParmManage::CheckScheduleParameter(unsigned int jschtype, unsigned int weekIndex, unsigned int halfHourIndex, unsigned char chn)
    {
        unsigned int areaId;
        bool getAreaEnum = _getJSchAreaParamEnum(jschtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
            return false;
        }

        JsonScheduleParamArea *pjsonSchArea = NULL;
        auto it_area = _scheduleParmAreaMap.find(areaId);
        if (it_area != _scheduleParmAreaMap.end())
        {
            pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                return pjsonSchArea->CheckBaseScheduleParameter(jschtype, weekIndex, halfHourIndex, chn);
            }
        }
        return false;
    }

    bool IpcJParmManage::CheckScheduleParameter(unsigned int grpid, unsigned int jschtype, unsigned int weekIndex, unsigned int halfHourIndex, unsigned char chn)
    {
        unsigned int areaId;
        bool getAreaEnum = _getJSchAreaParamEnum(jschtype, areaId);
        if (!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                  IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
            return false;
        }

        JsonScheduleParamArea *pjsonSchArea = NULL;
        auto it_area = _scheduleParmAreaMap.find(areaId);
        if (it_area != _scheduleParmAreaMap.end())
        {
            pjsonSchArea = it_area->second;
            if (pjsonSchArea != NULL)
            {
                return pjsonSchArea->CheckBaseScheduleParameterGrp(grpid, jschtype, weekIndex, halfHourIndex, chn);
            }
        }
        return false;
    }

    unsigned int IpcJParmManage::GetTimeScheduleVaule(unsigned int enScheduleType, unsigned char chn)
    {
        return Schedule::Instance()->GetScheduleValue(chn, enScheduleType);
    }

    unsigned int IpcJParmManage::GetTimeScheduleVaule(qint64 grpid, unsigned int enScheduleType, unsigned char chn)
    {
        return Schedule::Instance()->GrpGetScheduleValue(chn, enScheduleType, grpid);
    }

    unsigned int IpcJParmManage::ModifySqlSchedule(qint64 grpid, bool add_grp, bool rm_grp, unsigned char chn)
    {
        return 0; // ipccommon::paramter::schedule_censor::modify_sql_schedule(grpid, add_grp, rm_grp, chn);
    }

    RS_BOOL IpcJParmManage::LoadConfigFile()
    {
        std::ifstream fs("/mnt/config");
        if (!fs)
        {
            DEBUG("Not found config file");
            return RS_FALSE;
        }

        FuncSwitch_t *pstFuncSwitch = const_cast<FuncSwitch_t *>(m_pstFuncSwitch);

        std::string str;
        while (std::getline(fs, str))
        {
            if (str.empty() || (str[0] == '#'))
            {
                continue;
            }

            std::size_t start_pos, end_pos = str.find_first_of(";");
            if (end_pos == std::string::npos)
            {
                continue;
            }

            if (std::string::npos != str.find("LogoVersion="))
            {
                start_pos = strlen("LogoVersion=");
                std::string sub_str = str.substr(start_pos, end_pos - start_pos);
                if (sub_str.empty())
                {
                    continue;
                }

                rs_memset_s(pstFuncSwitch->LogoVersion, sizeof(pstFuncSwitch->LogoVersion), 0, sizeof(pstFuncSwitch->LogoVersion));
                rs_strcpy_s(pstFuncSwitch->LogoVersion, sizeof(pstFuncSwitch->LogoVersion), sub_str.c_str());
            }
            else if (std::string::npos != str.find("AppVersion="))
            {
                start_pos = strlen("AppVersion=");
                std::string sub_str = str.substr(start_pos, end_pos - start_pos);
				std::ostringstream osAppVersion;

                if (sub_str.empty())
                {
                    continue;
                }

                if (_IE_CUSTOMER_ == CUSTOMER_EVERFOCUS)
                {
                    rs_sprintf_s(pstFuncSwitch->AppVersion, sizeof(pstFuncSwitch->AppVersion), "%s%s", "V1.0.1_20", &sub_str[9]);  
                }
                else
                {
                	osAppVersion << RSIPC_MACHINE_VERSION << "." << RSIPC_FUNCTION_VERSION << &sub_str[9];
					rs_memcpy_s(pstFuncSwitch->AppVersion, sizeof(pstFuncSwitch->AppVersion), osAppVersion.str().c_str(), 
						osAppVersion.str().size() > sizeof(pstFuncSwitch->AppVersion) ? sizeof(pstFuncSwitch->AppVersion) : osAppVersion.str().size())
                }
            }
            else if (std::string::npos != str.find("IEVersion="))
            {
                if (0 == access("/plugs/version", F_OK | R_OK))
                {
                    FILE *pfWversion = NULL;
                    SGVector<char> rvWversion(24, 0);

                    if ((pfWversion = fopen("/plugs/version", "r")))
                    {
                        fread(rvWversion.data(), rvWversion.size(), 1, pfWversion);

                        RS_S8 *pStrStart = strstr(rvWversion.data(), "");
                        RS_S8 *pStrEnd = strstr(rvWversion.data(), "\n");

                        rs_memcpy_s(pstFuncSwitch->IEVersion, sizeof(pstFuncSwitch->IEVersion), rvWversion.data(), pStrEnd - pStrStart);

                        if (pfWversion)
                        {
                            fclose(pfWversion);
                        }

                        continue;
                    }

                    if (pfWversion)
                    {
                        fclose(pfWversion);
                    }
                }

                start_pos = strlen("IEVersion=");
                std::string sub_str = str.substr(start_pos, end_pos - start_pos);
                if (sub_str.empty())
                {
                    continue;
                }

                rs_memset_s(pstFuncSwitch->IEVersion, sizeof(pstFuncSwitch->IEVersion), 0, sizeof(pstFuncSwitch->IEVersion));
                rs_strcpy_s(pstFuncSwitch->IEVersion, sizeof(pstFuncSwitch->IEVersion), sub_str.c_str());
            }
            else if (std::string::npos != str.find("UpgradePrefix="))
            {
                start_pos = strlen("UpgradePrefix=");
                std::string sub_str = str.substr(start_pos, end_pos - start_pos);
                if (sub_str.empty())
                {
                    continue;
                }

                rs_memset_s(pstFuncSwitch->UpgradePrefix, sizeof(pstFuncSwitch->UpgradePrefix), 0, sizeof(pstFuncSwitch->UpgradePrefix));
                rs_strcpy_s(pstFuncSwitch->UpgradePrefix, sizeof(pstFuncSwitch->UpgradePrefix), sub_str.c_str());
            }
            /*else if (std::string::npos != str.find("CloudCustomer="))
            {
                start_pos = strlen("CloudCustomer=");
                std::string sub_str = str.substr(start_pos, end_pos - start_pos);
                if (sub_str.empty())
                {
                    continue;
                }

                rs_memset_s(pstFuncSwitch->cloud_device_customer, sizeof(pstFuncSwitch->cloud_device_customer), 0, sizeof(pstFuncSwitch->cloud_device_customer));
                rs_strcpy_s(pstFuncSwitch->cloud_device_customer, sizeof(pstFuncSwitch->cloud_device_customer), sub_str.c_str());
            }*/
            else if (std::string::npos != str.find("OTADirName="))
            {
                start_pos = strlen("OTADirName=");
                std::string sub_str = str.substr(start_pos, end_pos - start_pos);
                if (sub_str.empty())
                {
                    continue;
                }

                rs_memset_s(pstFuncSwitch->cloud_ota_dirname, sizeof(pstFuncSwitch->cloud_ota_dirname), 0, sizeof(pstFuncSwitch->cloud_ota_dirname));
                rs_strcpy_s(pstFuncSwitch->cloud_ota_dirname, sizeof(pstFuncSwitch->cloud_ota_dirname), sub_str.c_str());
            }
            /*else if (std::string::npos != str.find("ProductCode="))
            {
                start_pos = strlen("ProductCode=");
                std::string sub_str = str.substr(start_pos, end_pos - start_pos);
                if (sub_str.empty())
                {
                    continue;
                }

                rs_memset_s(pstFuncSwitch->product_code, sizeof(pstFuncSwitch->product_code), 0, sizeof(pstFuncSwitch->product_code));
                rs_strcpy_s(pstFuncSwitch->product_code, sizeof(pstFuncSwitch->product_code), sub_str.c_str());
            }*/
        }
        fs.close();
        return RS_TRUE;
    }

    bool IpcJParmManage::writeToFlash(const char *CallerName, int line, HandleFlashType_E writeType, void (*cb)(bool))
    {
        CDEBUG(DBG_COLOR_YELLOW, "CallerName is: %s  line is:%d ", CallerName, line);
        if (_fg_is_param_occupancy)
        {
            CDEBUG(DBG_COLOR_YELLOW, "param_is_occupancy is:%s, return false", _fg_is_param_occupancy ? "true" : "false");
            return false;
        }

        DateTime_t stDateTime = SysTimeManage::GetSysTime();

        
        if (VALID_YEAR(stDateTime.year - 2000) && VALID_MONTH(stDateTime.month) && VALID_DAY(stDateTime.day) &&
            VALID_HOUR(stDateTime.hour) && VALID_MINUTE(stDateTime.minute) && VALID_SECOND(stDateTime.second))
        {
            SysGeneralParam_t stSysParam;
            GetParameter(TYPE_SYSTEM_GENERAL, &stSysParam);
            stSysParam.SystemDateTime[0] = stDateTime.year - 2000;
            stSysParam.SystemDateTime[1] = stDateTime.month;
            stSysParam.SystemDateTime[2] = stDateTime.day;
            stSysParam.SystemDateTime[3] = stDateTime.hour;
            stSysParam.SystemDateTime[4] = stDateTime.minute;
            stSysParam.SystemDateTime[5] = stDateTime.second;
            SetParameter(__func__, __LINE__, TYPE_SYSTEM_GENERAL, &stSysParam, false);

            CDEBUG(DBG_COLOR_BLUE, "Save date time [20%02d-%02d-%02d %02d:%02d:%02d]",
                   stSysParam.SystemDateTime[0], stSysParam.SystemDateTime[1], stSysParam.SystemDateTime[2],
                   stSysParam.SystemDateTime[3], stSysParam.SystemDateTime[4], stSysParam.SystemDateTime[5]);
        }

        std::string ori_json_param{};
        if (FLASH_PARAM_NORMAL == writeType || FLASH_PARAM_BACKUP == writeType || FLASH_PARAM_ALL == writeType)
        {
            InternalLogManage::instance().AddFlashWriteCnt();
            SGVector<char> write_param{};
            SyncKeyParam(IpcJParmManage::Instance().m_pIpcDeviceParam);
            pthread_rwlock_rdlock(&m_paraLock);
            GenerateHeadandComprAreaParams(write_param);
            pthread_rwlock_unlock(&m_paraLock);
            json_config_store::async_write(write_param.data(), write_param.size(), cb); 
            json_config_store::async_write(write_param.data(), write_param.size(), cb); 
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "write flash Type failed !!");
        }

        return true;
    }

    bool IpcJParmManage::readFromFlash(HandleFlashType_E readType, const RsIpcDeviceParam_t *pstIpcParam)
    {
        unsigned long uLOffset = 0;
        if (FLASH_PARAM_NORMAL == readType || FLASH_PARAM_BACKUP == readType)
        {
            hl::shared_buffer read_buff = ipccommon::json_config_store::sync_read();
            if (!read_buff.size())
            {
                DEBUG("sync_read error ...");
                return false;
            }

            if ((pstIpcParam->KeyParam.ParamType == ParamType_Compress) || (pstIpcParam->KeyParam.ParamType == ParamType_EncryptCompress))
            {
                JsonBlockHead_t BlockHead{};
                rs_memcpy_s(&BlockHead, sizeof(JsonBlockHead_t), read_buff.data(), sizeof(JsonBlockHead_t));
                uLOffset += sizeof(JsonBlockHead_t);
                if (BlockHead.jsonMagic != JSON_MAGIC)
                {
                    DEBUG("jsonMagic mismatch ...");
                    return false;
                }

                JsonBlockDescInfo_t *BlockDescInfos = new JsonBlockDescInfo_t[BlockHead.jsonBlocks];
                rs_memcpy_s(BlockDescInfos, BlockHead.jsonBlocks * BlockHead.preBlkDescSize, (unsigned char *)read_buff.data() + uLOffset, BlockHead.jsonBlocks * BlockHead.preBlkDescSize);
                uLOffset += BlockHead.jsonBlocks * BlockHead.preBlkDescSize;
                 
                std::map<int, int> extId;
                for (unsigned int i = 0; i < BlockHead.jsonBlocks; i++)
                {
                    if (BlockDescInfos[i].jBlkMagic != JSON_BLK_MAGIC)
                    {
                        continue;
                    }

                    if (BlockDescInfos[i].jParmAreaID >= AREA_TY_PM_SYSTEM && BlockDescInfos[i].jParmAreaID < AREA_TY_PM_MAX)
                    {
                        unsigned long uLUncomprJsSize = BlockDescInfos[i].uncomprSize;
                        SGVector<char> json_areaparam(uLUncomprJsSize + 1, 0x0);
                        if (uncompress((unsigned char *)json_areaparam.data(), &uLUncomprJsSize, (unsigned char *)read_buff.data() + uLOffset,
                                       BlockDescInfos[i].comprSize))
                        {
                            CDEBUG(DBG_COLOR_RED, "param uncompress error ...");
                            return false;
                        }

                        LoadJsonAreaParm(BlockDescInfos[i].jParmAreaID, json_areaparam.data());
                        uLOffset += BlockDescInfos[i].comprSize;
                        extId[BlockDescInfos[i].jParmAreaID] = 1;
                    }
                }

                for (int arearID = AREA_TY_PM_SYSTEM; arearID < AREA_TY_PM_MAX; arearID++)
                {
                    auto it_extid = extId.find(arearID);
                    if (it_extid != extId.end())
                        continue;

                    TypeDataStrMap::iterator it;
                    for (it = _parmAreaKeyMap.begin(); it != _parmAreaKeyMap.end(); ++it)
                    {
                        if (it->second == arearID)
                        {
                            LoadJsonAreaParm(arearID, "");
                        }
                    }
                }

                 
                for (auto param_it = _needDefaultParamSet.begin(); param_it != _needDefaultParamSet.end(); ++param_it)
                {
                    DefaultParameter(*param_it);
                }
                _needDefaultParamSet.clear();
#if defined(_NEED_CONVERT_STRUCT_PARAM_)
                if (pstIpcParam->u8JsonParmVer == JSON_PARAM_VER_824)
                {
                    PreValidateParamOldToNew();
                }
#endif
                ValidateAllParam();
                delete[] BlockDescInfos;
            }
            else if (pstIpcParam->KeyParam.ParamType < ParamType_Compress)
            {
                DEBUG("pIpcParam->KeyParam.ParamType < ParamType_Compress, not compress or Encrypt, copy it directly ...");
                return false;
            }
            else
            {
                DEBUG("pIpcParam->KeyParam.ParamType = %d ...", pstIpcParam->KeyParam.ParamType);
                return false;
            }
        }

        return true;
    }

    bool IpcJParmManage::GenerateHeadandComprAreaParams(SGVector<char> &allParam, Compress_info_t *info)
    {
        unsigned int i = 0, uAllOffset = 0, uDescoffset = 0; 
        unsigned int allsize = 0;
        unsigned long uLHeadOffsetLen = 0;
        RS_ULONG uLBlockSize = GetParamBlockSize(FLASH_PARAM_ALL);
         
        JsonBlockHead_t BlockHead{};
        BlockHead.jsonMagic = JSON_MAGIC;
        BlockHead.preBlkDescSize = sizeof(JsonBlockDescInfo_t);
        BlockHead.jsonBlocks = _parmAreaMap.size() + _scheduleParmAreaMap.size();

        uLHeadOffsetLen = sizeof(JsonBlockHead_t) + BlockHead.jsonBlocks * BlockHead.preBlkDescSize;
        uDescoffset += uLHeadOffsetLen;
        allsize = uLHeadOffsetLen;

         
        JsonBlockDescInfo_t *BlockDescInfos = new JsonBlockDescInfo_t[BlockHead.jsonBlocks];
        memset(BlockDescInfos, 0, sizeof(JsonBlockDescInfo_t) * BlockHead.jsonBlocks);
        IpcJParmAreaMap::iterator desc_iter = _parmAreaMap.begin();
        for (; desc_iter != _parmAreaMap.end(); desc_iter++)
        {
            JsonParamArea *pjsonArea = desc_iter->second;
            if (pjsonArea != NULL)
            {
                BlockDescInfos[i].jBlkMagic = JSON_BLK_MAGIC;
                BlockDescInfos[i].comprSize = pjsonArea->GetSaveJParmStrBuf()->GetCompLen();
                BlockDescInfos[i].uncomprSize = pjsonArea->GetSaveJParmStrBuf()->GetOrgLen();
                BlockDescInfos[i].jParmAreaID = pjsonArea->GetCurrentAreaId();
                uDescoffset += BlockDescInfos[i].comprSize;
                allsize += BlockDescInfos[i].uncomprSize;
                i++;
            }
        }

        /******Schedule*******/
        IpcJScheduleParmAreaMap::iterator schdesc_iter = _scheduleParmAreaMap.begin();
        for (; schdesc_iter != _scheduleParmAreaMap.end(); schdesc_iter++)
        {
            JsonScheduleParamArea *pjsonSchArea = schdesc_iter->second;
            if (pjsonSchArea != NULL)
            {
                BlockDescInfos[i].jBlkMagic = JSON_BLK_MAGIC;
                BlockDescInfos[i].comprSize = pjsonSchArea->GetSaveJParmStrBuf()->GetCompLen();
                BlockDescInfos[i].uncomprSize = pjsonSchArea->GetSaveJParmStrBuf()->GetOrgLen();
                BlockDescInfos[i].jParmAreaID = pjsonSchArea->GetCurrentAreaId();
                uDescoffset += BlockDescInfos[i].comprSize;
                allsize += BlockDescInfos[i].uncomprSize;
                i++;
            }
        }

        allParam.resize(uDescoffset);
        rs_memcpy_s(allParam.data(), sizeof(JsonBlockHead_t), &BlockHead, sizeof(JsonBlockHead_t));

        uAllOffset += sizeof(JsonBlockHead_t);
        for (int j = 0; j < BlockHead.jsonBlocks; j++)
        {
            rs_memcpy_s(allParam.data() + uAllOffset, sizeof(JsonBlockDescInfo_t), &BlockDescInfos[j], sizeof(JsonBlockDescInfo_t));
            uAllOffset += sizeof(JsonBlockDescInfo_t);
        }

         
        IpcJParmAreaMap::iterator iter = _parmAreaMap.begin();
        for (; iter != _parmAreaMap.end(); iter++)
        {
            JsonParamArea *pjsonArea = iter->second;
            if (pjsonArea != NULL)
            {
                rs_memcpy_s(allParam.data() + uAllOffset, pjsonArea->GetSaveJParmStrBuf()->GetCompLen(), pjsonArea->GetSaveJParmStrBuf()->GetBufPtr(), pjsonArea->GetSaveJParmStrBuf()->GetCompLen());
                uAllOffset += pjsonArea->GetSaveJParmStrBuf()->GetCompLen();
            }
        }

        /******Schedule*******/
        IpcJScheduleParmAreaMap::iterator schIter = _scheduleParmAreaMap.begin();
        for (; schIter != _scheduleParmAreaMap.end(); schIter++)
        {
            JsonScheduleParamArea *pjsonSchArea = schIter->second;
            if (pjsonSchArea != NULL)
            {
                rs_memcpy_s(allParam.data() + uAllOffset, pjsonSchArea->GetSaveJParmStrBuf()->GetCompLen(), pjsonSchArea->GetSaveJParmStrBuf()->GetBufPtr(), pjsonSchArea->GetSaveJParmStrBuf()->GetCompLen());
                uAllOffset += pjsonSchArea->GetSaveJParmStrBuf()->GetCompLen();
            }
        }

        if (info != NULL)
        {
            info->comprSize = uDescoffset;
            info->uncomprSize = allsize;
        }

        delete[] BlockDescInfos;
        return true;
    }

    void IpcJParmManage::SyncKeyParam(RsIpcDeviceParam_t *pParam)
    {
        if (!pParam)
        {
            return;
        }
        const RS_S8 *pKeyMagic = KEY_USED_MAGIC;
#ifdef _SUPPORT_PARAM_ENCRYPTION_
        pParam->KeyParam.ParamType = ParamType_EncryptCompress;
#elif defined(_SUPPORT_PARAM_COMPRESS_)
        pParam->KeyParam.ParamType = ParamType_Compress;
#else
        pParam->KeyParam.ParamType = ParamType_NO;
#endif
        pParam->KeyParam.KeyUsedMagic[sizeof(pParam->KeyParam.KeyUsedMagic) - 1] = 0;
        pParam->KeyParam.LanguageMask = m_pstFuncSwitch->LanguageMask;
        pParam->KeyParam.ExtendIELangMask = m_pstFuncSwitch->LanguageMaskExtend;
        pParam->KeyParam.IECustom = m_pstFuncSwitch->IECustomer;
        pParam->KeyParam.TvSystem = 1; // NTSC
        pParam->KeyParam.SupportSdCard = m_pstFuncSwitch->RecToFileEnable;
        if (strcmp(pParam->KeyParam.KeyUsedMagic, pKeyMagic) != 0)
        {
            pParam->KeyParam.CurLanguage = m_pstFuncSwitch->CurLanguage;
            rs_memcpy_s(pParam->KeyParam.DeviceName, sizeof(pParam->KeyParam.DeviceName), "CH29XH3_16M", strlen("CH29XH3_16M"));
            rs_memcpy_s(pParam->KeyParam.DeviceType, sizeof(pParam->KeyParam.DeviceType), "IP CAMERA", strlen("IP CAMERA"));
            rs_memset_s(pParam->KeyParam.KeyUsedMagic, sizeof(pParam->KeyParam.KeyUsedMagic), 0, sizeof(pParam->KeyParam.KeyUsedMagic));
            rs_memcpy_s(pParam->KeyParam.KeyUsedMagic, sizeof(pParam->KeyParam.KeyUsedMagic), pKeyMagic, strlen(pKeyMagic));
        }
    }

    void IpcJParmManage::New_InitManageSys()
    {
        json_config_store::init(New_SyncGetStorageBlockSize, New_SyncWriteParam, New_SyncReadParam, New_SyncEncryptParam, New_SyncDecryptParam);
        New_SyncOldVerParam();
    }

    void IpcJParmManage::New_SyncOldVerParam()
    {
        DEBUG("OK");
        int ret = SyncHandleParam(FlashManage::MainNormalParam_E); 
        if (-1 == ret || -2 == ret)
        {
            DEBUG("Main param is abnormal!!!");
            ret = SyncHandleParam(FlashManage::BackupNormalParam_E); 
            if (-1 == ret || -2 == ret)
            {
                DEBUG("Backup param is abnormal!!!");
                pIpcJParmManage().LoadAllDefaultParam();
                MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
                WRITE_JSON_TO_FLASH(pIpcJParmManage(), FLASH_PARAM_ALL, MainThread::blocked_restart_callback);
                while (MainThread::Instance()->m_bBlockedRestart)
                    sleep(2);
                if (-1 == ret)
                {
                    Cmder::system("reboot -f");
                }
            }
        }
        return;
    }

     
    int IpcJParmManage::SyncHandleParam(int param_type)
    {
        DEBUG(" param_type:[%d] ", param_type);
        SGVector<char> device_param(sizeof(RsIpcDeviceParam_t), 0x0);
        if (!FlashManage::Instance()->ReadFlash((FlashManage::DataPartType_E)param_type, (RS_VOID *)device_param.data(), device_param.size()))
        {
            DEBUG("param_type:[%d] read error, default all param ...", param_type);
            return -2;
        }

        RsIpcDeviceParam_t *pstIpcDeviceParam = (RsIpcDeviceParam_t *)device_param.data();
        if (0 != memcmp(pstIpcDeviceParam->u8AsyncFlag, NEW_ASYNCSTROAGEFLAGE, sizeof(NEW_ASYNCSTROAGEFLAGE)))
        {
            DEBUG("  !=  NEW_ASYNCSTROAGEFLAGE   ");
            bool bAsynStorageFlag = true;
            if (0 == strncmp((char *)pstIpcDeviceParam->u8AsyncFlag, ASYNCSTROAGEFLAG1, strlen(ASYNCSTROAGEFLAG1)))
            {
                if (0 == strncmp((char *)pstIpcDeviceParam->u8AsyncFlag + strlen(ASYNCSTROAGEFLAG1) + 8, ASYNCSTROAGEFLAG2, strlen(ASYNCSTROAGEFLAG2)))
                {
                    bAsynStorageFlag = false;
                }
            }

            if (bAsynStorageFlag)
            {
                DEBUG("  bAsynStorageFlag = false!!!   ");
                hl::shared_buffer read_buff = ipccommon::json_config_store::sync_read();
                if (!read_buff.size()) 
                {
                    return -2;
                }
                else
                {
                    if (!readFromFlash(FLASH_PARAM_NORMAL, pstIpcDeviceParam))
                    {
                        return -1;
                    }
#if defined(_NEED_CONVERT_STRUCT_PARAM_)
                    if (pstIpcDeviceParam->u8JsonParmVer == JSON_PARAM_VER_824)
                    {
                        ParamOldToNew();
                    }
                    else if (pstIpcDeviceParam->u8JsonParmVer == JSON_PARAM_VER_CLOUD_1_1)
                    {
                        ParamOldToNew_Cloud1_1();
                    }
#endif
                }
            }
            else
            {
                DEBUG("  bAsynStorageFlag = true!!!   ");
                
                
#if defined(_NEED_CONVERT_STRUCT_PARAM_)
#if defined(__PLATFORM_MTK_SSC369G__) || defined(_SUPPORT_THERMAL_)
                return -2;
#else
                pIpcJParmManage().LoadAllDefaultParam(true);
                ParamOldConvertNew();
                Cmder::system("reboot -f");
#endif
#endif
            }
        }
        else
        {
            DEBUG("  ==  NEW_ASYNCSTROAGEFLAGE   ");
            if (!readFromFlash(FLASH_PARAM_NORMAL, pstIpcDeviceParam))
            {
                return -1;
            }
#if defined(_NEED_CONVERT_STRUCT_PARAM_)
            if (pstIpcDeviceParam->u8JsonParmVer == JSON_PARAM_VER_824)
            {
                ParamOldToNew();
            }
            else if (pstIpcDeviceParam->u8JsonParmVer == JSON_PARAM_VER_CLOUD_1_1)
            {
                ParamOldToNew_Cloud1_1();
            }
#endif
        }

        DEBUG("OK");
        return 0;
    }

    static void printf_gcm(void *pdata, unsigned int dsz)
    {
        for (int i = 0; i < dsz; i++)
        {
            printf("0x%x ", ((unsigned char *)pdata)[i]);
            // CDEBUG(DBG_COLOR_BLUE, "0x%x ", ((unsigned char*)pdata)[i]);
        }
        printf("\r\n");
    }

    bool IpcJParmManage::New_SyncWriteParam(bool main_block, const RS_VOID *buf, size_t size, RS_VOID *pgcm, bool cp_key) 
    {
        std::lock_guard<std::mutex> lock(IpcJParmManage::Instance().m_paraFlashLock);
        RsIpcDeviceParam_t stIpcDeviceParam;
        rs_memset_s(&stIpcDeviceParam, sizeof(RsIpcDeviceParam_t), 0, sizeof(RsIpcDeviceParam_t));

#if defined(_SDK_SC335X_16M_)
        SGVector<char> write_param(NORMAL_PARAM_SIZE, 0x0);
#else
        SGVector<char> write_param(size + sizeof(RsIpcDeviceParam_t), 0x0); // NORMAL_PARAM_SIZE
#endif

        stIpcDeviceParam.u8JsonParmVer = JSON_PARAM_VER_CLOUD_1_2;
        stIpcDeviceParam.u8ParmEncryptVer = 1;
        rs_memcpy_s(stIpcDeviceParam.u8AsyncFlag, sizeof(stIpcDeviceParam.u8AsyncFlag), NEW_ASYNCSTROAGEFLAGE, sizeof(NEW_ASYNCSTROAGEFLAGE));
        rs_memcpy_s(&stIpcDeviceParam.KeyParam, sizeof(KeyParam_t), &IpcJParmManage::Instance().m_pIpcDeviceParam->KeyParam, sizeof(KeyParam_t));

        // printf("KeyParam_t gcm value:\r\n");
        // printf_gcm(stIpcDeviceParam.KeyParam.GcmSalt, 16);
        // printf_gcm(stIpcDeviceParam.KeyParam.GcmTag, 16);
        // printf("Buf gcm value: \r\n");
        // printf_gcm((unsigned char*)pgcm, 16);
        // printf_gcm((unsigned char*)pgcm+16, 16);

        rs_memcpy_s(stIpcDeviceParam.KeyParam.GcmSalt, sizeof(stIpcDeviceParam.KeyParam.GcmSalt), pgcm, sizeof(stIpcDeviceParam.KeyParam.GcmSalt));
        rs_memcpy_s(stIpcDeviceParam.KeyParam.GcmTag, sizeof(stIpcDeviceParam.KeyParam.GcmTag), (unsigned char *)pgcm + 16, sizeof(stIpcDeviceParam.KeyParam.GcmTag));

        stIpcDeviceParam.KeyParam.IpcParamSize = 0;       
        stIpcDeviceParam.KeyParam.IpcParamComprSize = 0;  
        rs_memcpy_s(write_param.data() + sizeof(RsIpcDeviceParam_t), size, buf, size);
        rs_memcpy_s(write_param.data(), write_param.size(), &stIpcDeviceParam, sizeof(RsIpcDeviceParam_t));

        DEBUG("param size:%#x, total size:%#x.", size, size + sizeof(RsIpcDeviceParam_t));

        if (!FlashManage::Instance()->WriteFlash((main_block ? FlashManage::MainNormalParam_E : FlashManage::BackupNormalParam_E), write_param.data(), size + sizeof(RsIpcDeviceParam_t)))
        {
            DEBUG("write flash failed!");
            return false;
        }
        // sync();

        if ((stIpcDeviceParam.KeyParam.UpgradeAddr != 0xffffffff && stIpcDeviceParam.KeyParam.UpgradeAddr != 0x00000000) && !main_block)
        {
            if (!FlashManage::Instance()->WriteFlash(FlashManage::MainNormalParam_E, write_param.data(), size + sizeof(RsIpcDeviceParam_t)))
            {
                DEBUG("write flash failed!");
                return false;
            }
            // sync();
        }

        if (IpcJParmManage::Instance().Getvalue4Writeagain())
        {
            if (!FlashManage::Instance()->WriteFlash((!main_block ? FlashManage::MainNormalParam_E : FlashManage::BackupNormalParam_E), write_param.data(), size + sizeof(RsIpcDeviceParam_t)))
            {
                DEBUG("write flash failed!");
                return false;
            }
            // sync();
        }

        return true;
    }

    bool IpcJParmManage::New_SyncReadParam(bool main_block, RS_VOID *buf, size_t size, RS_VOID *pgcm, bool cp_key)
    {
        std::lock_guard<std::mutex> lock(IpcJParmManage::Instance().m_paraFlashLock);
        SGVector<char> read_param(NORMAL_PARAM_SIZE, 0x0);
        RsIpcDeviceParam_t *pstRsParam = IpcJParmManage::Instance().m_pIpcDeviceParam;
        if (!FlashManage::Instance()->ReadFlash((main_block ? FlashManage::MainNormalParam_E : FlashManage::BackupNormalParam_E), read_param.data(), NORMAL_PARAM_SIZE))
        {
            DEBUG("read failed!");
            return false;
        }

        if (cp_key)
        {
            rs_memcpy_s(IpcJParmManage::Instance().m_pIpcDeviceParam, sizeof(RsIpcDeviceParam_t), read_param.data(), sizeof(RsIpcDeviceParam_t));
        }
        rs_memcpy_s(buf, size, read_param.data() + sizeof(RsIpcDeviceParam_t), size);
        // printf_gcm(pstRsParam->KeyParam.GcmSalt, 16);
        // printf_gcm(pstRsParam->KeyParam.GcmTag, 16);

        return true;
    }

    bool IpcJParmManage::New_SyncDecryptParam(void *buf, size_t size)
    {
#if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_UPGRADE_ENCRYPTION_)
        RsIpcDeviceParam_t *pstRsParam = IpcJParmManage::Instance().m_pIpcDeviceParam;
        if (pstRsParam->KeyParam.ParamType == ParamType_EncryptCompress)
        {
            RsCipherParam_t stCipherParam = {0};
            rs_memcpy_s(stCipherParam.GcmSalt, sizeof(stCipherParam.GcmSalt), pstRsParam->KeyParam.GcmSalt, sizeof(stCipherParam.GcmSalt));
            rs_memcpy_s(stCipherParam.GcmTag, sizeof(stCipherParam.GcmTag), pstRsParam->KeyParam.GcmTag, sizeof(stCipherParam.GcmTag));
            if (1 != CCipherManange::Instance()->RsCipherDecrypt(RsAES_GCM_CT, (RS_U8 *)buf, (RS_U8 *)buf, size, stCipherParam.GcmTag,
                                                                 NULL, NULL, stCipherParam.GcmSalt, NULL, 0))
            {
                DEBUG("param RsCipherDecrypt error ...");
                return false;
            }
        }
#endif

        return true;
    }

    bool IpcJParmManage::New_SyncEncryptParam(void *buf, size_t size)
    {
#if defined(_SUPPORT_PARAM_ENCRYPTION_)
        RsCipherParam_t stCipherParam = {0};
        unsigned char *pgcm_salt = NULL;
        unsigned char *pgcm_tag = NULL;
        if (1 != CCipherManange::Instance()->RsCipherEncrypt(RsAES_GCM_CT, (RS_U8 *)buf, (RS_U8 *)buf, size, stCipherParam.GcmTag, NULL, NULL, stCipherParam.GcmSalt, NULL, 0))
        {
            DEBUG("param RsCipherEncrypt error ...");
            return false;
        }

        pthread_rwlock_wrlock(&IpcJParmManage::Instance().m_paraLock);
        rs_memcpy_s(IpcJParmManage::Instance().m_pIpcDeviceParam->KeyParam.GcmSalt, sizeof(stCipherParam.GcmSalt), stCipherParam.GcmSalt, sizeof(stCipherParam.GcmSalt));
        rs_memcpy_s(IpcJParmManage::Instance().m_pIpcDeviceParam->KeyParam.GcmTag, sizeof(stCipherParam.GcmTag), stCipherParam.GcmTag, sizeof(stCipherParam.GcmTag));
        pthread_rwlock_unlock(&IpcJParmManage::Instance().m_paraLock);
        pgcm_salt = (unsigned char *)buf + size;
        pgcm_tag = (unsigned char *)buf + size + sizeof(stCipherParam.GcmSalt);
        rs_memcpy_s(pgcm_salt, sizeof(stCipherParam.GcmSalt), stCipherParam.GcmSalt, sizeof(stCipherParam.GcmSalt));
        rs_memcpy_s(pgcm_tag, sizeof(stCipherParam.GcmTag), stCipherParam.GcmTag, sizeof(stCipherParam.GcmTag));

        mSleep(500);
#endif
        return true;
    }

    size_t IpcJParmManage::New_SyncGetStorageBlockSize()
    {
        return IpcJParmManage::Instance().GetParamBlockSize(FLASH_PARAM_ALL) - sizeof(RsIpcDeviceParam_t);
    }

    RS_ULONG IpcJParmManage::GetParamBlockSize(HandleFlashType_E dataType)
    {
        if (FLASH_DATA_LOG == dataType)
        {
            return 64 * 1024;
        }
        else if (FLASH_PARAM_NORMAL == dataType || FLASH_PARAM_BACKUP == dataType || FLASH_PARAM_ALL == dataType)
        {
            return NORMAL_PARAM_SIZE;
        }
        else
        {
            return 0;
        }
    }

    RS_BOOL IpcJParmManage::readonly_param_handle::ReadBackupParam(ReadOnlyparam_t *pstParam)
    {
        if (m_isValid && pstParam)
        {
            rs_memcpy_s(pstParam, sizeof(ReadOnlyparam_t), &m_stParam, sizeof(ReadOnlyparam_t));
        }
        else
        {
            if (!FlashManage::Instance()->ReadFlash(FlashManage::ReadOnlyParam_E, &m_stParam, sizeof(ReadOnlyparam_t)))
            {
                return RS_FALSE;
            }
#ifdef _SDK_FLASH_NAND_
            /*	     ReadOnlyParam_E         ，     beta   cmd-executor   flash，
                    beta   cmd-executor  ，          ，      ，            block 。*/
            if (0 != memcmp(m_stParam.KeyUsedMagic, KEY_USED_MAGIC, strlen(KEY_USED_MAGIC))) 
            {
                ReadOnlyparam_t tmpParam{};
                unsigned long long readOnlyPartSize = FlashManage::Instance()->GetDataPartSize(FlashManage::ReadOnlyParam_E);
                if (0 != readOnlyPartSize)
                {
                    unsigned long long offset = 128 * 1024;
                    do
                    {
                        if (!FlashManage::Instance()->ReadFlash(FlashManage::ReadOnlyParam_E, &tmpParam, sizeof(ReadOnlyparam_t), offset))
                        {
                            return RS_FALSE;
                        }

                        if (0 == memcmp(tmpParam.KeyUsedMagic, KEY_USED_MAGIC, strlen(KEY_USED_MAGIC)))
                        {
                            break;
                        }

                        offset += 128 * 1024;
                    } while (offset < readOnlyPartSize);
                }

                 
                if (0 == memcmp(tmpParam.KeyUsedMagic, KEY_USED_MAGIC, strlen(KEY_USED_MAGIC)))
                {
                    rs_memcpy_s(&m_stParam, sizeof(ReadOnlyparam_t), &tmpParam, sizeof(ReadOnlyparam_t));
                }
            }
#endif
            if (pstParam)
            {
                rs_memcpy_s(pstParam, sizeof(ReadOnlyparam_t), &m_stParam, sizeof(ReadOnlyparam_t));
            }

            m_isValid = true;
        }

        return RS_TRUE;
    }

    RS_BOOL IpcJParmManage::readonly_param_handle::WriteBackupParam(ReadOnlyparam_t *pstParam)
    {
        if (!pstParam)
        {
            pstParam = &m_stParam;
        }

        modCommon::AutoLock lock(m_mxLock);
        CheckReadOnlyPara(pstParam);
        if (!FlashManage::Instance()->WriteFlash(FlashManage::ReadOnlyParam_E, pstParam, sizeof(ReadOnlyparam_t)))
        {
            m_isValid = false;
            rs_memset_s(&m_stParam, sizeof(ReadOnlyparam_t), 0, sizeof(ReadOnlyparam_t));
            return RS_FALSE;
        }

        m_isValid = true;
        rs_memcpy_s(&m_stParam, sizeof(ReadOnlyparam_t), pstParam, sizeof(ReadOnlyparam_t));

        return RS_TRUE;
    }

    RS_BOOL IpcJParmManage::readonly_param_handle::CheckReadOnlyPara(ReadOnlyparam_t *pstParam)
    {
        if (!pstParam)
        {
            return RS_FALSE;
        }

        RS_S32 s8RetValue = 0;

        do
        {
            unsigned int mac = 0;
            for (int i = 0; i < 6; i++)
            {
                mac += pstParam->MacAddr[i];
            }

            if ((mac == 0) || (mac == (0xff * 6)))
            {
                struct timespec t;
                clock_gettime(CLOCK_MONOTONIC, &t);
                
                unsigned char *ptime = (unsigned char *)&t.tv_nsec;

                pstParam->MacAddr[0] = 0x00;
                pstParam->MacAddr[1] = 0x23;
                pstParam->MacAddr[2] = 0x63;
                pstParam->MacAddr[3] = ptime[0]%178;
                pstParam->MacAddr[4] = ptime[1]%226;
                pstParam->MacAddr[5] = ptime[2]%234;
                s8RetValue += -1;
            }
        } while (0);

        if ((strlen(pstParam->DeviceType) >= sizeof(pstParam->DeviceType)) || (pstParam->DeviceType[0] == 0xFF) || ((pstParam->DeviceType[0] < 0x20) && (pstParam->DeviceType[0] != 0x00)) || (pstParam->DeviceType[0] > 0x7F)) // wy 0x18
        {
            rs_memset_s(pstParam->DeviceType, sizeof(pstParam->DeviceType), 0, sizeof(pstParam->DeviceType));
            s8RetValue += -1;
        }
        if ((strlen(pstParam->DeviceName) >= sizeof(pstParam->DeviceName)) || (pstParam->DeviceName[0] == 0xFF) || ((pstParam->DeviceName[0] < 0x20) && (pstParam->DeviceName[0] != 0x00))) // wy
        {
            rs_memset_s(pstParam->DeviceName, sizeof(pstParam->DeviceName), 0, sizeof(pstParam->DeviceName));
            s8RetValue += -1;
        }
        if ((strlen(pstParam->ProductType) >= sizeof(pstParam->ProductType)) || (pstParam->ProductType[0] == 0xFF))
        {
            rs_memset_s(pstParam->ProductType, sizeof(pstParam->ProductType), 0, sizeof(pstParam->ProductType));
            s8RetValue += -1;
        }
        if ((strlen(pstParam->FuncCodeUsedFlag) >= sizeof(pstParam->FuncCodeUsedFlag)) || (pstParam->FuncCodeUsedFlag[0] == 0xFF))
        {
            rs_memset_s(pstParam->FuncCodeUsedFlag, sizeof(pstParam->FuncCodeUsedFlag), 0, sizeof(pstParam->FuncCodeUsedFlag));
            s8RetValue += -1;
        }
        if (strlen(pstParam->FunctionCode) >= sizeof(pstParam->FunctionCode))
        {
            rs_memset_s(pstParam->FunctionCode, sizeof(pstParam->FunctionCode), 0, sizeof(pstParam->FunctionCode));
            s8RetValue += -1;
        }

        if (pstParam->ProductType[0] == '\0')
        {
#ifdef _SDK_HI_3516D_
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH292H3C-36W"); /* default: OV4689 */
#elif defined(_SDK_HI_3516C_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH381H3K-W28PW"); /* default: IMX290 */
#elif defined(_SDK_HI_3519V101_)
#ifdef _SDK_HI_3519_32M_M256M_
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH221H2CG-W36PW"); /* default: IMX307 */
#else /* not _SDK_HI_3519_32M_M256M_ */
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH341HKA-28PW"); /* default: IMX274 */
#endif
#elif defined(_SDK_HI_3516EV200_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CA225FCK-L36W"); /* default: SC2238H */
#elif defined(_SDK_HI_3516EV300_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH258H1CG-L36PW"); /* default: SC5235 */
#elif defined(_SDK_HI_3516DV300_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH651H7RB-LW36PW"); /* default: IMX335 */
#elif defined(_SDK_HI_3516CV500_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH321H4KGB-LW36PW"); /* default: IMX307 */
#elif defined(_SDK_HI_3519AV100_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH340H6MCA-W36PW"); /* default: IMX415 */
#elif defined(_SDK_SC327DE_128M_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH421M4DC-LW36PW"); /* default: IMX307 */
#elif defined(_SDK_SC339G_128M_) || defined(_SDK_SC338G_128M_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH240M4ND-36PW"); /* default: IMX415 */
#elif defined(_SDK_NT98529_) && defined(_SUPPORT_DSENSOR_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH346N6DSE-HL-LF28PW"); /* default: 98529_DSENSOR */
#elif defined(_SDK_SC338Q_64M_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH348M7MCA-DF-2812PW-A"); /* default: SC8238 */
#elif defined(_SDK_SC30KQ_128M_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH281M8CK-TF-LW36PW-M"); /* default: IMX307 */
#elif defined(_SDK_SC30KD_64M_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH281M2ND-DF-WA2812PW"); /* default: IMX307 */
#elif defined(_SDK_CH256_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH256MCG-36PW"); /* default: SC5035 */
#elif defined(_SDK_CH226_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH226MCG-36PW"); /* default: SC2235 */
#elif defined(_SDK_NT98528_)
#ifdef _SUPPORT_THERMAL_
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CT252N6TNA-HAL-ALW3236PW"); /* default: OS05A20 */
#else
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH240N3ND-DF-WA2812PW"); /* default: IMX415 */
#endif
#elif defined(_SDK_NT98529_) && defined(_SDK_MEM_768M_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH2122N3CK-TF-36PW-M"); /* default: OV12895_12M */
#elif defined(_SDK_NT98529_) && defined(_SDK_MEM_512M_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH296N4NI-LDF-LFWA2812PW"); /* default: SC4210 */
#elif defined(_SDK_NT98525_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH628N4FG-DF-WA2812PW"); /* default: SC200AI */
#elif defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH222M6CK-TF-28PW-M"); /* default: SP2305 */
#elif defined(_SDK_AX620_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH241A4NK-HALTF-LFW36PW"); /* default: OS04A10 */
#elif defined(__PLATFORM_NT9856X__) && defined(_SDK_NT98566_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RCA00-CH298N6CW-TLA-LF36PW"); /* default: SC401AI */
#elif defined(__PLATFORM_NT9856X__) && defined(_SDK_NT98566_F16M_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH248N5CUF-HLTF-L28PW"); /* default: sc8238 */
#elif defined(_SDK_SC369G_128M_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH948M8PVA-LDF-LFWA2812PW"); /* default: SC850SL */
#elif defined(_SDK_SC379G_128M_)
#ifdef _SUPPORT_THERMAL_
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CT252M8TNC-HAL-ALW3236PW"); /* default: OS05A20 */
#else
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH848M6CC37-HLA-AP"); /* default: 850 */
#endif
#elif defined(_SDK_NT98538_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH256N0CK-TF-LW36PW"); /* default: SC500AI */
#elif defined(_SDK_NT98539_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CH342N6KPB-HALTF-LFW28PW"); /* default: OS08C10 */
#elif defined(_SDK_NT98539_E8G_)
            rs_sprintf_s(pstParam->ProductType, sizeof(pstParam->ProductType), "%s", "RS-CB748N6DH-H-W20PB"); /* default: SC835HAI */
#endif

            ProductType::Instance()->ParseProductType(pstParam->ProductType);
            ProductType::Instance()->GetSensorAndChipInfo(pstParam->SensorType, pstParam->ChipType);
            s8RetValue += -1;
        }
        if ((strlen(pstParam->SensorType) >= sizeof(pstParam->SensorType)) || (pstParam->SensorType[0] == 0xFF))
        {
            rs_memset_s(pstParam->SensorType, sizeof(pstParam->SensorType), 0, sizeof(pstParam->SensorType));
            s8RetValue += -1;
        }
        if ((strlen(pstParam->MainBoardType) >= sizeof(pstParam->MainBoardType)) || (pstParam->MainBoardType[0] == 0xFF) || ((pstParam->MainBoardType[0] < 0x20) && (pstParam->MainBoardType[0] != 0x00)) || (pstParam->MainBoardType[0] > 0x7F)) // wy 0xffff 0x18
        {
            rs_memset_s(pstParam->MainBoardType, sizeof(pstParam->MainBoardType), 0, sizeof(pstParam->MainBoardType));
            s8RetValue += -1;
        }
        if ((strlen(pstParam->ChipType) >= sizeof(pstParam->ChipType)) || (pstParam->ChipType[0] == 0xFF))
        {
            rs_memset_s(pstParam->ChipType, sizeof(pstParam->ChipType), 0, sizeof(pstParam->ChipType));
            s8RetValue += -1;
        }
        if ((strlen(pstParam->serialNum) >= sizeof(pstParam->serialNum)) || (pstParam->serialNum[0] == 0xFF) || ((pstParam->serialNum[0] < 0x20) && (pstParam->serialNum[0] != 0x00)) || (pstParam->serialNum[0] > 0x7F)) // wy 0xffff 0x18
        {
            rs_memset_s(pstParam->serialNum, sizeof(pstParam->serialNum), 0, sizeof(pstParam->serialNum));
            s8RetValue += -1;
        }

        if ((strlen(pstParam->CustomType) >= sizeof(pstParam->CustomType)) || (pstParam->CustomType[0] == 0xFF) || ((pstParam->CustomType[0] < 0x20) && (pstParam->CustomType[0] != 0x00)) || (pstParam->CustomType[0] > 0x7F)) // wy 0xffff 0x18
        {
            rs_memset_s(pstParam->CustomType, sizeof(pstParam->CustomType), 0, sizeof(pstParam->CustomType));
            s8RetValue += -1;
        }
        if ((strlen(pstParam->CustomTypeUsedFlag) >= sizeof(pstParam->CustomTypeUsedFlag)) || (pstParam->CustomTypeUsedFlag[0] == 0xFF))
        {
            rs_memset_s(pstParam->CustomTypeUsedFlag, sizeof(pstParam->CustomTypeUsedFlag), 0, sizeof(pstParam->CustomTypeUsedFlag));
            s8RetValue += -1;
        }
        if ((strlen(pstParam->KeyUsedMagic) >= sizeof(pstParam->KeyUsedMagic)) || (pstParam->KeyUsedMagic[0] == 0xFF))
        {
            rs_memset_s(pstParam->KeyUsedMagic, sizeof(pstParam->KeyUsedMagic), 0, sizeof(pstParam->KeyUsedMagic));
            s8RetValue += -1;
        }
        if ((strlen((char *)pstParam->OrderDeviceId) >= sizeof(pstParam->OrderDeviceId)) || (pstParam->OrderDeviceId[0] == 0xFF) || ((pstParam->OrderDeviceId[0] < 0x20) && (pstParam->OrderDeviceId[0] != 0x00)) || (pstParam->OrderDeviceId[0] > 0x7F))
        {
            rs_memset_s(pstParam->OrderDeviceId, sizeof(pstParam->OrderDeviceId), 0, sizeof(pstParam->OrderDeviceId));
            s8RetValue += -1;
        }

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            if ((pstParam->ChnsCalibValue[s32Chn].NewZoomFocusShift == 0xFFFF) ||
                (pstParam->ChnsCalibValue[s32Chn].CalibShiftPostion == 0xFFFF))
            {
                pstParam->ChnsCalibValue[s32Chn].NewZoomFocusShift = 0;
                pstParam->ChnsCalibValue[s32Chn].CalibShiftPostion = 0;
                s8RetValue += -1;
            }
        }

        if ((pstParam->CalibValue.NewZoomFocusShift == 0xFFFF) || (pstParam->CalibValue.CalibShiftPostion == 0xFFFF))
        {
            pstParam->CalibValue.NewZoomFocusShift = 0;
            pstParam->CalibValue.CalibShiftPostion = 0;
            s8RetValue += -1;
        }

        if (pstParam->u32ParamReadOnlyUseFirst == 0xFFFFFFFF)
        {
            pstParam->u32ParamReadOnlyUseFirst = 0;
            s8RetValue += -1;
        }
        if (pstParam->AngleRotation > 3)
        {
            pstParam->AngleRotation = 0;
            s8RetValue += -1;
        }
#if defined(_SDK_HI_3519_32M_) || defined(_SDK_HI_3519_) || defined(_SDK_HI_3516DV300_)
        if (pstParam->DeviceDDRSize != 2)
        {
            pstParam->DeviceDDRSize = 2;
            s8RetValue += -1;
        }
#elif defined(_SDK_HI_3519_32M_M256M_) || defined(_SDK_HI_3519_256M_) || defined(_SDK_HI_3516CV500_)
        if (pstParam->DeviceDDRSize != 1)
        {
            pstParam->DeviceDDRSize = 1;
            s8RetValue += -1;
        }
#endif

        if ((strlen(pstParam->ProductCode) >= sizeof(pstParam->ProductCode)) || (pstParam->ProductCode[0] == 0xFF))
        {
            rs_memset_s(pstParam->ProductCode, sizeof(pstParam->ProductCode), 0, sizeof(pstParam->ProductCode));
            // rs_sprintf_s(pstParam->ProductCode, sizeof(pstParam->ProductCode), "%s", pIpcJParmManage().getFuncSwitch()->product_code);
            s8RetValue += -1;
        }
        if ((strlen(pstParam->CloudId) >= sizeof(pstParam->CloudId)) || (pstParam->CloudId[0] == 0xFF))
        {
            rs_memset_s(pstParam->CloudId, sizeof(pstParam->CloudId), 0, sizeof(pstParam->CloudId));
            s8RetValue += -1;
        }
        if ((strlen(pstParam->CloudIdSecret) >= sizeof(pstParam->CloudIdSecret)) || (pstParam->CloudIdSecret[0] == 0xFF))
        {
            rs_memset_s(pstParam->CloudIdSecret, sizeof(pstParam->CloudIdSecret), 0, sizeof(pstParam->CloudIdSecret));
            s8RetValue += -1;
        }
        if ((strlen((char *)pstParam->SnNum) >= sizeof(pstParam->SnNum)) || (pstParam->SnNum[0] == 0xFF))
        {
            rs_memset_s(pstParam->SnNum, sizeof(pstParam->SnNum), 0, sizeof(pstParam->SnNum));
            s8RetValue += -1;
        }

#ifdef __PLATFORM_NT9856X__
        if ((pstParam->ptz_max_step[0] == 0) || (pstParam->ptz_max_step[0] == 0xffffffff))
        {
            if (0 == strcmp(pstParam->ProductCode, "RPW1B"))
            {
                pstParam->ptz_max_step[0] = 45440;
            }
        }

        if ((pstParam->ptz_max_step[1] == 0) || (pstParam->ptz_max_step[1] == 0xffffffff))
        {
            if (0 == strcmp(pstParam->ProductCode, "RPW1B"))
            {
                pstParam->ptz_max_step[1] = 7424;
            }
        }

        for (int i = 0; i < 2; i++)
        {
            if ((pstParam->ptz_reference_pos[i] < 0) || (pstParam->ptz_reference_pos[i] > pstParam->ptz_max_step[i]))
            {
                pstParam->ptz_reference_pos[i] = pstParam->ptz_max_step[i] / 2;
            }
        }

        if ((pstParam->ptz_max_ctrl_step[0] <= 0) || (pstParam->ptz_max_ctrl_step[0] > pstParam->ptz_max_step[0]))
        {
            pstParam->ptz_max_ctrl_step[0] = pstParam->ptz_max_step[0];
        }

        if ((pstParam->ptz_max_ctrl_step[1] <= 0) || (pstParam->ptz_max_ctrl_step[1] > pstParam->ptz_max_step[1]))
        {
            if (0 == strcmp(pstParam->ProductCode, "RPW1B"))
            {
                pstParam->ptz_max_ctrl_step[1] = 4608;
            }
        }
#endif

        return (s8RetValue < 0) ? RS_FALSE : RS_TRUE;
    }

}
