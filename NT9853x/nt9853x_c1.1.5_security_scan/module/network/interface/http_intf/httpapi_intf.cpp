#define BOOST_BIND_GLOBAL_PLACEHOLDERS

#include <hl/singleton.h>
#include <hl/smart_buffer.h>
#include "lightsiren_manager.h"
#include "netinterface.h"
#include "filemanage.h"
#include "base64.h"
#include "snapmanager.h"
#include "api_heartbeat.h"
#include "serial_redirect.h"
#include "httpapi_common.h"
#include "httpapi_network.h"
#include "httpapi_intelligent.h"
#include "httpapi_chnstream.h"
#include "httpapi_alarm.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "httpapi_rscloud.h"
#endif
#ifdef _SUPPORT_EMAIL_
#include "emailmanage.h"
#endif
#include "httpapi_system.h"
#include "httpapi_optlog.h"
#include "httpapi_upgrade.h"
#include "httpapi_previewside.h"
#include "rskeyagreement.h"
#include "usermanage.h"
#include "speakermanage.h"
#include "hddmanage.h"
#include "recordmanage.h"
#ifdef _SUPPORT_AUDITLOG_TO_TMP_
#include "cauditlog.h"
#include "cwritelog.h"
#endif
#include "lightsiren_manager.h"
#include "alarmio.h"
#include "linkrecord.h"
#include "sensormanage.h"
#include "httpapi_download.h"
#ifdef _SUPPORT_FTP_
#include "ftpuploader.h"
#endif
#ifdef _SUPPORT_CLOUDSTORAGE_
#include "cloudcontroller.h"
#endif
#ifdef _SUPPORT_INT_V3_
#include "int_analyse.h"
#include "aidbengine.h"
#include "acsdbengine.h"
#endif
#ifdef _SUPPORT_THERMAL_
#include "httpapi_thermal.h"
#endif
#ifdef _SUPPORT_OSD_TWINKLE_
#include "osd_twinkle.h"
#endif
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
#include "dropboxcontroller.h"
#include "videowriter.h"
#endif
#ifdef _SUPPORT_MOTIONSEARCH_
#include "motionsearch.h"
#endif
#ifdef _SUPPORT_NETHDD_
#include "nasmanage.h"
#endif
#include "sgstringlist.h"
#ifdef _SUPPORT_RSP2P_
#include "rs_p2p_intf.h"
#endif
#ifdef _SUPPORT_STRESSTEST_
#include "stresstest.h"
#endif
#if defined(__PLATFORM_AX620__)
#include "cmder.h"
#endif
#include "json_param_manage.h"
#include "log.h"
#if defined(_SUPPORT_RTMP_)
#include "rtmp_ipc_av.h"
#endif
#include "ciphermanage.h"
#include "unixsocket.h"
#if defined(_SUPPORT_CLOUDSTORAGE_)
#include "dropbox.h"
#endif
#include "rsapplyparams.h"
#include "json_param.h"
#include "httpapi_eventconfig.h"
#ifdef _SUPPORT_RSPUSH_
#include <dev_cloud/dev_push_service.h>
#include "rs_push_manage.h"
#endif
#ifdef _SUPPORT_SYSTEM_LULLABY_
#include "lullabymanage.h"
#endif
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
#include "ledmanage.h"
#endif
#ifdef _SUPPORT_NETWORK_WIFI_56X_
#include <sl/crypto/base64.h>
#include <sl/crypto/ed25519_signature.h>
#include "wifimanage.h"
#endif
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_cloud.h"
#endif
#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
#include "voicebroadcast.h"
#endif
#include "sdkcp_api.h"
#include "mediamanage.h"
#include "httpapi_previewside.h"
#include "systimemanage.h"
#include "mediamanage.h"
#include "disarmmanage.h"
#ifdef _SUPPORT_SDCAPTURE_
#include "hddCapturer.h"
#endif
#include "audioplay_user.h"
#include "httpapi_access_control.h"

#ifdef SUPPORT_AUXILIARY_WINDOW_ENCODE
extern std::map<unsigned int, const boost::shared_ptr<rs_buffer::asyn_read>> g_syncReaderId[MAX_CHN_NUM];
#endif

#if !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__) && !defined(__PLATFORM_MTK_SSC379G__)
#include "operationfocus.h"
#endif
#include "pub_whitelistapi.h"
#include "product_category_manage.h"
#include "sensormanage.h"
#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
#include "opteemanage.h"
#endif
#include "pub_customer.h"

#define SCREENWIDTH     (704.0)
#define SCREENHEIGHT    (576.0)

namespace user_auth
{
    int authentication(int index, string remoteip, const bool &authResult = RS_FALSE);
    bool pwd_need_suggested_modify(const std::string &user_name);
}

namespace mini_http
{
    std::string strToken, ComptDir, ComptRandKey;
    u32_t desTokenTid;
    std::string strRSP2PLogToken;
    u32_t desRSP2PLogTokenTid;
    bool bSendAINotification = false;

    void printJson(const hl::json::Value &in)
    {
        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        in.Accept(writer);
        std::cout << "\e[1;31m <printJson> " << buffer.GetString() << "\e[0m" << std::endl;
    }

    void reqDataParseFailed(const web::reply_handle_type &handle)
    {
        boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
        rep->set_code((hl::http::reply::status_code_enum)400);
        std::string strJson = "{\"result\":\"failed\",\"error_code\":\"param_error\"}";
        rep->set_content(strJson.data(), strJson.size());
        std::string str = "application/json";
        rep->set_header("Content-Type", str);
        handle(rep);
    }

    void initApiBindInfo(std::vector<ApiInfo> &vec)
    {
        //-----------------------------------Login------------------------------------------------------------------------------
        vec.push_back(ApiInfo("Login/DeviceInfo/Get", HL_STRAND_BIND(&action_getDeviceInfo, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Login/SubscribeApi/Set", HL_STRAND_BIND(&action_SubscribeApi, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Login/UnSubscribeApi/Set", HL_STRAND_BIND(&action_UnsubscribeApi, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Login/DevicePage/Get", HL_STRAND_BIND(&action_getDevicePage, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Login/ChannelInfo/Get", HL_STRAND_BIND(&action_getChannelInfo, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Login/Password/Set", HL_STRAND_BIND(&action_setPassword, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Login/AbilityControlByRemote/Set", HL_STRAND_BIND(&action_setControlByRemote, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Login/RemoteAbilityStatus/Set", HL_STRAND_BIND(&action_setRemoteAbilityStatus, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("PreviewChannel/PTZ/Range", HL_STRAND_BIND(&action_rangePtzControl, std::placeholders::_1, std::placeholders::_2), SPT_PTZConfig));
        vec.push_back(ApiInfo("PreviewChannel/PTZ/Get", HL_STRAND_BIND(&action_getPtzControl, std::placeholders::_1, std::placeholders::_2), SPT_PTZConfig));
        vec.push_back(ApiInfo("PreviewChannel/PTZ/Control", HL_STRAND_BIND(&action_setPtzControl, std::placeholders::_1, std::placeholders::_2), SPT_PTZConfig));

        //-----------------------------------System---------------------------------------------------------------------------
        vec.push_back(ApiInfo("SystemConfig/General/Range", HL_STRAND_BIND(&action_rangeSysGeneralConfig, std::placeholders::_1, std::placeholders::_2), SPT_SysGeneralConfig));
        vec.push_back(ApiInfo("SystemConfig/General/Get", HL_STRAND_BIND(&action_getSysGeneralConfig, std::placeholders::_1, std::placeholders::_2), SPT_SysGeneralConfig));
        vec.push_back(ApiInfo("SystemConfig/General/Set", HL_STRAND_BIND(&action_setSysGeneralConfig, std::placeholders::_1, std::placeholders::_2), SPT_SysGeneralConfig));

        vec.push_back(ApiInfo("SystemConfig/DateTime/Range", HL_STRAND_BIND(&action_rangeSysDateTimeConfig, std::placeholders::_1, std::placeholders::_2), SPT_DateAndTime));
        vec.push_back(ApiInfo("SystemConfig/DateTime/Get", HL_STRAND_BIND(&action_getSysDateTimeConfig, std::placeholders::_1, std::placeholders::_2), SPT_DateAndTime));
        vec.push_back(ApiInfo("SystemConfig/DateTime/Set", HL_STRAND_BIND(&action_setSysDateTimeConfig, std::placeholders::_1, std::placeholders::_2), SPT_DateAndTime));

        vec.push_back(ApiInfo("SystemConfig/NTP/Range", HL_STRAND_BIND(&action_rangeSysNtpConfig, std::placeholders::_1, std::placeholders::_2), SPT_DateAndTime));
        vec.push_back(ApiInfo("SystemConfig/NTP/Get", HL_STRAND_BIND(&action_getSysNtpConfig, std::placeholders::_1, std::placeholders::_2), SPT_DateAndTime));
        vec.push_back(ApiInfo("SystemConfig/NTP/Set", HL_STRAND_BIND(&action_setSysNtpConfig, std::placeholders::_1, std::placeholders::_2), SPT_DateAndTime));

        vec.push_back(ApiInfo("SystemConfig/DST/Range", HL_STRAND_BIND(&action_rangeSysDstConfig, std::placeholders::_1, std::placeholders::_2), SPT_DateAndTime));
        vec.push_back(ApiInfo("SystemConfig/DST/Get", HL_STRAND_BIND(&action_getSysDstConfig, std::placeholders::_1, std::placeholders::_2), SPT_DateAndTime));
        vec.push_back(ApiInfo("SystemConfig/DST/Set", HL_STRAND_BIND(&action_setSysDstConfig, std::placeholders::_1, std::placeholders::_2), SPT_DateAndTime));

        vec.push_back(ApiInfo("SystemConfig/User/Range", HL_STRAND_BIND(&action_rangeSysUserConfig, std::placeholders::_1, std::placeholders::_2), SPT_UserManagement));
        vec.push_back(ApiInfo("SystemConfig/User/Get", HL_STRAND_BIND(&action_getSysUserConfig, std::placeholders::_1, std::placeholders::_2), SPT_UserManagement));
        vec.push_back(ApiInfo("SystemConfig/User/Set", HL_STRAND_BIND(&action_setSysUserConfig, std::placeholders::_1, std::placeholders::_2), SPT_UserManagement));

        vec.push_back(ApiInfo("SystemConfig/Statement/Range", HL_STRAND_BIND(&action_rangeStatementConfig, std::placeholders::_1, std::placeholders::_2), SPT_Statement));
        vec.push_back(ApiInfo("SystemConfig/Statement/Get", HL_STRAND_BIND(&action_getStatementConfig, std::placeholders::_1, std::placeholders::_2), SPT_Statement));

        vec.push_back(ApiInfo("Maintenance/AutoReboot/Range", HL_STRAND_BIND(&action_rangeAutoReboot, std::placeholders::_1, std::placeholders::_2), SPT_AutoReboot));
        vec.push_back(ApiInfo("Maintenance/AutoReboot/Get", HL_STRAND_BIND(&action_getAutoReboot, std::placeholders::_1, std::placeholders::_2), SPT_AutoReboot));
        vec.push_back(ApiInfo("Maintenance/AutoReboot/Set", HL_STRAND_BIND(&action_setAutoReboot, std::placeholders::_1, std::placeholders::_2), SPT_AutoReboot));

        vec.push_back(ApiInfo("Maintenance/DeviceReboot/Set", HL_STRAND_BIND(&action_setDeviceReboot, std::placeholders::_1, std::placeholders::_2), SPT_DeviceReboot));

        //-----------------------------------Network---------------------------------------------------------------------------
        vec.push_back(ApiInfo("NetworkConfig/NetBase/Range", HL_STRAND_BIND(&action_rangeNetBaseConfig, std::placeholders::_1, std::placeholders::_2), SPT_NetGeneralConfig));
        vec.push_back(ApiInfo("NetworkConfig/NetBase/Get", HL_STRAND_BIND(&action_getNetBaseConfig, std::placeholders::_1, std::placeholders::_2), SPT_NetGeneralConfig));
        vec.push_back(ApiInfo("NetworkConfig/NetBase/Set", HL_STRAND_BIND(&action_setNetBaseConfig, std::placeholders::_1, std::placeholders::_2), SPT_NetGeneralConfig));
        vec.push_back(ApiInfo("NetworkConfig/NetBase/Test", HL_STRAND_BIND(&action_testNetBaseConfig, std::placeholders::_1, std::placeholders::_2), SPT_NetGeneralConfig));

#ifdef _SUPPORT_NETWORK_IPV6_
        vec.push_back(ApiInfo("NetworkConfig/Ipv6/Range", HL_STRAND_BIND(&action_rangeIpv6Config, std::placeholders::_1, std::placeholders::_2), SPT_IPV6));
        vec.push_back(ApiInfo("NetworkConfig/Ipv6/Get", HL_STRAND_BIND(&action_getIpv6Config, std::placeholders::_1, std::placeholders::_2), SPT_IPV6));
        vec.push_back(ApiInfo("NetworkConfig/Ipv6/Set", HL_STRAND_BIND(&action_setIpv6Config, std::placeholders::_1, std::placeholders::_2), SPT_IPV6));
#endif
#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
        vec.push_back(ApiInfo("NetworkConfig/ScanWlan/Range", HL_STRAND_BIND(&action_rangeWlan, std::placeholders::_1, std::placeholders::_2), SPT_Wifi));
        vec.push_back(ApiInfo("NetworkConfig/ScanWlan/Scan", HL_STRAND_BIND(&action_scanWlan, std::placeholders::_1, std::placeholders::_2), SPT_Wifi));
        vec.push_back(ApiInfo("NetworkConfig/ScanWlan/Join", HL_STRAND_BIND(&action_joinWlan, std::placeholders::_1, std::placeholders::_2), SPT_Wifi));
#endif
#ifdef _SUPPORT_NETWORK_GB28181_
        vec.push_back(ApiInfo("NetworkConfig/T28181/Range", HL_STRAND_BIND(&action_rangeGb28181Config, std::placeholders::_1, std::placeholders::_2), SPT_Gb28181));
        vec.push_back(ApiInfo("NetworkConfig/T28181/Get", HL_STRAND_BIND(&action_getGb28181Config, std::placeholders::_1, std::placeholders::_2), SPT_Gb28181));
        vec.push_back(ApiInfo("NetworkConfig/T28181/Set", HL_STRAND_BIND(&action_setGb28181Config, std::placeholders::_1, std::placeholders::_2), SPT_Gb28181));
#endif
#ifdef _SUPPORT_DDNS_
        vec.push_back(ApiInfo("NetworkConfig/DDNS/Range", HL_STRAND_BIND(&action_rangeDDNSConfig, std::placeholders::_1, std::placeholders::_2), SPT_DDNS));
        vec.push_back(ApiInfo("NetworkConfig/DDNS/Get", HL_STRAND_BIND(&action_getDDNSConfig, std::placeholders::_1, std::placeholders::_2), SPT_DDNS));
        vec.push_back(ApiInfo("NetworkConfig/DDNS/Set", HL_STRAND_BIND(&action_setDDNSConfig, std::placeholders::_1, std::placeholders::_2), SPT_DDNS));
        // vec.push_back(ApiInfo("NetworkConfig/DDNS/Test", HL_STRAND_BIND(&action_testDDNSConfig, std::placeholders::_1, std::placeholders::_2), SPT_DDNS));

#ifdef _SUPPORT_URMETHTTP_
        vec.push_back(ApiInfo("NetworkConfig/DDNS/GetId", HL_STRAND_BIND(&action_DDNSGetIdConfig, std::placeholders::_1, std::placeholders::_2), SPT_DDNS));
#endif
#endif

#ifdef _SUPPORT_EMAIL_
        vec.push_back(ApiInfo("NetworkConfig/Email/Range", HL_STRAND_BIND(&action_rangeEmailConfig, std::placeholders::_1, std::placeholders::_2), SPT_Email));
        vec.push_back(ApiInfo("NetworkConfig/Email/Get", HL_STRAND_BIND(&action_getEmailConfig, std::placeholders::_1, std::placeholders::_2), SPT_Email));
        vec.push_back(ApiInfo("NetworkConfig/Email/Set", HL_STRAND_BIND(&action_setEmailConfig, std::placeholders::_1, std::placeholders::_2), SPT_Email));
        vec.push_back(ApiInfo("NetworkConfig/Email/Test", HL_STRAND_BIND(&action_testEmailConfig, std::placeholders::_1, std::placeholders::_2), SPT_Email));
#ifdef _SUPPORT_OUTLOOK_EMAIL_
		vec.push_back(ApiInfo("NetworkConfig/Email/Control", HL_STRAND_BIND(&action_ControlEmailConfig, std::placeholders::_1, std::placeholders::_2), SPT_Email));
#endif
#endif

        vec.push_back(ApiInfo("NetworkConfig/Ftp/Range", HL_STRAND_BIND(&action_rangeFtpConfig, std::placeholders::_1, std::placeholders::_2), SPT_FTP));
        vec.push_back(ApiInfo("NetworkConfig/Ftp/Get", HL_STRAND_BIND(&action_getFtpConfig, std::placeholders::_1, std::placeholders::_2), SPT_FTP));
        vec.push_back(ApiInfo("NetworkConfig/Ftp/Set", HL_STRAND_BIND(&action_setFtpConfig, std::placeholders::_1, std::placeholders::_2), SPT_FTP));
        vec.push_back(ApiInfo("NetworkConfig/Ftp/Test", HL_STRAND_BIND(&action_testFtpConfig, std::placeholders::_1, std::placeholders::_2), SPT_FTP));

        vec.push_back(ApiInfo("NetworkConfig/https/Range", HL_STRAND_BIND(&action_rangeHttpsConfig, std::placeholders::_1, std::placeholders::_2), SPT_Https));
        vec.push_back(ApiInfo("NetworkConfig/https/Get", HL_STRAND_BIND(&action_getHttpsConfig, std::placeholders::_1, std::placeholders::_2), SPT_Https));
        vec.push_back(ApiInfo("NetworkConfig/https/Set", HL_STRAND_BIND(&action_setHttpsConfig, std::placeholders::_1, std::placeholders::_2), SPT_Https));

#ifdef _SUPPORT_SNMPD_
        vec.push_back(ApiInfo("NetworkConfig/Snmp/Range", HL_STRAND_BIND(&action_rangeSnmpConfig, std::placeholders::_1, std::placeholders::_2), SPT_Snmp));
        vec.push_back(ApiInfo("NetworkConfig/Snmp/Get", HL_STRAND_BIND(&action_getSnmpConfig, std::placeholders::_1, std::placeholders::_2), SPT_Snmp));
        vec.push_back(ApiInfo("NetworkConfig/Snmp/Set", HL_STRAND_BIND(&action_setSnmpConfig, std::placeholders::_1, std::placeholders::_2), SPT_Snmp));
#endif

#ifdef _SUPPORT_RTMP_
        vec.push_back(ApiInfo("NetworkConfig/Rtmp/Range", HL_STRAND_BIND(&action_rangeRtmpConfig, std::placeholders::_1, std::placeholders::_2), SPT_RTMP));
        vec.push_back(ApiInfo("NetworkConfig/Rtmp/Get", HL_STRAND_BIND(&action_getRtmpConfig, std::placeholders::_1, std::placeholders::_2), SPT_RTMP));
        vec.push_back(ApiInfo("NetworkConfig/Rtmp/Set", HL_STRAND_BIND(&action_setRtmpConfig, std::placeholders::_1, std::placeholders::_2), SPT_RTMP));
#endif

#ifndef __PLATFORM_MTK_SSC335X__
        vec.push_back(ApiInfo("NetworkConfig/IPFilter/Range", HL_STRAND_BIND(&action_rangeIPFilterConfig, std::placeholders::_1, std::placeholders::_2), SPT_IPFilter));
        vec.push_back(ApiInfo("NetworkConfig/IPFilter/Get", HL_STRAND_BIND(&action_getIPFilterConfig, std::placeholders::_1, std::placeholders::_2), SPT_IPFilter));
        vec.push_back(ApiInfo("NetworkConfig/IPFilter/Set", HL_STRAND_BIND(&action_setIPFilterConfig, std::placeholders::_1, std::placeholders::_2), SPT_IPFilter));
#endif
        vec.push_back(ApiInfo("NetworkConfig/Rtsp/Range", HL_STRAND_BIND(&action_rangeRtspConfig, std::placeholders::_1, std::placeholders::_2), SPT_Rtsp));
        vec.push_back(ApiInfo("NetworkConfig/Rtsp/Get", HL_STRAND_BIND(&action_getRtspConfig, std::placeholders::_1, std::placeholders::_2), SPT_Rtsp));
        vec.push_back(ApiInfo("NetworkConfig/Rtsp/Set", HL_STRAND_BIND(&action_setRtspConfig, std::placeholders::_1, std::placeholders::_2), SPT_Rtsp));

#ifdef _SUPPORT_NETWORK_IEEE8021X_
        vec.push_back(ApiInfo("NetworkConfig/IEEE8021x/Range", HL_STRAND_BIND(&action_rangeIEEE8021xConfig, std::placeholders::_1, std::placeholders::_2), SPT_IEEE8021x));
        vec.push_back(ApiInfo("NetworkConfig/IEEE8021x/Get", HL_STRAND_BIND(&action_getIEEE8021xConfig, std::placeholders::_1, std::placeholders::_2), SPT_IEEE8021x));
        vec.push_back(ApiInfo("NetworkConfig/IEEE8021x/Set", HL_STRAND_BIND(&action_setIEEE8021xConfig, std::placeholders::_1, std::placeholders::_2), SPT_IEEE8021x));
#endif

        //-----------------------------------Alarm------------------------------------------------------------------------------
        vec.push_back(ApiInfo("AlarmConfig/Motion/Range", HL_STRAND_BIND(&action_rangeMotionAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_MotionAlarm));
        vec.push_back(ApiInfo("AlarmConfig/Motion/Get", HL_STRAND_BIND(&action_getMotionAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_MotionAlarm));
        vec.push_back(ApiInfo("AlarmConfig/Motion/Set", HL_STRAND_BIND(&action_setMotionAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_MotionAlarm));

        vec.push_back(ApiInfo("AlarmConfig/PIR/Range", HL_STRAND_BIND(&action_rangePIRConfig, std::placeholders::_1, std::placeholders::_2), SPT_PIRAlarm));
        vec.push_back(ApiInfo("AlarmConfig/PIR/Get", HL_STRAND_BIND(&action_getPIRConfig, std::placeholders::_1, std::placeholders::_2), SPT_PIRAlarm));
        vec.push_back(ApiInfo("AlarmConfig/PIR/Set", HL_STRAND_BIND(&action_setPIRConfig, std::placeholders::_1, std::placeholders::_2), SPT_PIRAlarm));

        vec.push_back(ApiInfo("AlarmConfig/Deterrence/Range", HL_STRAND_BIND(&action_rangefloodLightConfig, std::placeholders::_1, std::placeholders::_2), SPT_FloodLightSchedule));
        vec.push_back(ApiInfo("AlarmConfig/Deterrence/Get", HL_STRAND_BIND(&action_getfloodLightConfig, std::placeholders::_1, std::placeholders::_2), SPT_FloodLightSchedule));
        vec.push_back(ApiInfo("AlarmConfig/Deterrence/Set", HL_STRAND_BIND(&action_setfloodLightConfig, std::placeholders::_1, std::placeholders::_2), SPT_FloodLightSchedule));
        vec.push_back(ApiInfo("AlarmConfig/Deterrence/Default", HL_STRAND_BIND(&action_defaulfloodLightConfig, std::placeholders::_1, std::placeholders::_2), SPT_FloodLightSchedule));

        if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
        {
            vec.push_back(ApiInfo("AlarmConfig/Siren/Range", HL_STRAND_BIND(&action_rangeVoiceAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_AlarmVoice));
            vec.push_back(ApiInfo("AlarmConfig/Siren/Get", HL_STRAND_BIND(&action_getVoiceAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_AlarmVoice));
            vec.push_back(ApiInfo("AlarmConfig/Siren/Set", HL_STRAND_BIND(&action_setVoiceAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_AlarmVoice));
            vec.push_back(ApiInfo("AlarmConfig/Siren/Import", HL_STRAND_BIND(&action_setVoiceAlarmFileConfig, std::placeholders::_1, std::placeholders::_2), SPT_AlarmVoiceFile));
            vec.push_back(ApiInfo("AlarmConfig/Siren/Delete", HL_STRAND_BIND(&action_DeleteVoiceAlarmFileConfig, std::placeholders::_1, std::placeholders::_2), SPT_DeleteVoiceFile));
        }

		vec.push_back(ApiInfo("AlarmConfig/IPCDisarming/Range", HL_STRAND_BIND(&action_rangeDisarmingAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_DisarmingAlarm));
        vec.push_back(ApiInfo("AlarmConfig/IPCDisarming/Get", HL_STRAND_BIND(&action_getDisarmingAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_DisarmingAlarm));
        vec.push_back(ApiInfo("AlarmConfig/IPCDisarming/Set", HL_STRAND_BIND(&action_setDisarmingAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_DisarmingAlarm));

        vec.push_back(ApiInfo("AlarmConfig/PTZLinkage/Range", HL_STRAND_BIND(&action_rangePTZLinkageConfig, std::placeholders::_1, std::placeholders::_2), SPT_AlarmLinkPtz));
        vec.push_back(ApiInfo("AlarmConfig/PTZLinkage/Get", HL_STRAND_BIND(&action_getPTZLinkageConfig, std::placeholders::_1, std::placeholders::_2), SPT_AlarmLinkPtz));
        vec.push_back(ApiInfo("AlarmConfig/PTZLinkage/Set", HL_STRAND_BIND(&action_setPTZLinkageConfig, std::placeholders::_1, std::placeholders::_2), SPT_AlarmLinkPtz));

        vec.push_back(ApiInfo("AlarmConfig/IO/Range", HL_STRAND_BIND(&action_rangeIOAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_IOAlarm));
        vec.push_back(ApiInfo("AlarmConfig/IO/Get", HL_STRAND_BIND(&action_getIOAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_IOAlarm));
        vec.push_back(ApiInfo("AlarmConfig/IO/Set", HL_STRAND_BIND(&action_setIOAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_IOAlarm));
        vec.push_back(ApiInfo("AlarmConfig/AlarmOutput/Range", HL_STRAND_BIND(&action_rangeAlarmOutputConfig, std::placeholders::_1, std::placeholders::_2), SPT_AlarmOutput));
        vec.push_back(ApiInfo("AlarmConfig/AlarmOutput/Get", HL_STRAND_BIND(&action_getAlarmOutputConfig, std::placeholders::_1, std::placeholders::_2), SPT_AlarmOutput));
        vec.push_back(ApiInfo("AlarmConfig/AlarmOutput/Set", HL_STRAND_BIND(&action_setAlarmOutputConfig, std::placeholders::_1, std::placeholders::_2), SPT_AlarmOutput));
#ifdef _SUPPORT_COMBINED_ALARM_
        vec.push_back(ApiInfo("AlarmConfig/Combination/Range", HL_STRAND_BIND(&action_rangeCombinationAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_CombinationAlarm));
        vec.push_back(ApiInfo("AlarmConfig/Combination/Get", HL_STRAND_BIND(&action_getCombinationAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_CombinationAlarm));
        vec.push_back(ApiInfo("AlarmConfig/Combination/Set", HL_STRAND_BIND(&action_setCombinationAlarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_CombinationAlarm));
#endif

#ifdef _SUPPORT_AUDIODETECTION_
        vec.push_back(ApiInfo("AlarmConfig/Intelligent/SoundDetection/Range", HL_STRAND_BIND(&action_rangeSoundDetectionConfig, std::placeholders::_1, std::placeholders::_2), SPT_AUDIOAlarm));
        vec.push_back(ApiInfo("AlarmConfig/Intelligent/SoundDetection/Get", HL_STRAND_BIND(&action_getSoundDetectionConfig, std::placeholders::_1, std::placeholders::_2), SPT_AUDIOAlarm));
        vec.push_back(ApiInfo("AlarmConfig/Intelligent/SoundDetection/Set", HL_STRAND_BIND(&action_setSoundDetectionConfig, std::placeholders::_1, std::placeholders::_2), SPT_AUDIOAlarm));
#endif

#if !defined(_SDK_SC335X_16M_) && !defined(_SDK_SC327DE_128M_)
        vec.push_back(ApiInfo("AlarmConfig/Intelligent/OcclusionDetection/Range", HL_STRAND_BIND(&action_rangeOcclusionDetectionConfig, std::placeholders::_1, std::placeholders::_2), SPT_ODALARM));
        vec.push_back(ApiInfo("AlarmConfig/Intelligent/OcclusionDetection/Get", HL_STRAND_BIND(&action_getOcclusionDetectionConfig, std::placeholders::_1, std::placeholders::_2), SPT_ODALARM));
        vec.push_back(ApiInfo("AlarmConfig/Intelligent/OcclusionDetection/Set", HL_STRAND_BIND(&action_setOcclusionDetectionConfig, std::placeholders::_1, std::placeholders::_2), SPT_ODALARM));
#endif

        vec.push_back(ApiInfo("AlarmConfig/Schedule/Range", HL_STRAND_BIND(&action_rangeAlarmLinkageSchedule, std::placeholders::_1, std::placeholders::_2), SPT_AlarmLinkageSchedule));
        vec.push_back(ApiInfo("AlarmConfig/Schedule/Get", HL_STRAND_BIND(&action_getAlarmLinkageSchedule, std::placeholders::_1, std::placeholders::_2), SPT_AlarmLinkageSchedule));
        vec.push_back(ApiInfo("AlarmConfig/Schedule/Set", HL_STRAND_BIND(&action_setAlarmLinkageSchedule, std::placeholders::_1, std::placeholders::_2), SPT_AlarmLinkageSchedule));

#ifdef _SUPPORT_EVENTPUSH_
        vec.push_back(ApiInfo("AlarmConfig/EventPush/Range", HL_STRAND_BIND(&action_rangeEventPushConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventMotion));
        vec.push_back(ApiInfo("AlarmConfig/EventPush/Get", HL_STRAND_BIND(&action_getEventPushConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventMotion));
        vec.push_back(ApiInfo("AlarmConfig/EventPush/Set", HL_STRAND_BIND(&action_setEventPushConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventMotion));
#endif
        vec.push_back(ApiInfo("AlarmConfig/Disarming/Set", HL_STRAND_BIND(&action_setDisarmConfig, std::placeholders::_1, std::placeholders::_2), SPT_Disarm));
        vec.push_back(ApiInfo("AlarmByRemote/Trigger", HL_STRAND_BIND(&action_triggerAlarmByRemote, std::placeholders::_1, std::placeholders::_2), SPT_None));

        vec.push_back(ApiInfo("LinkageConfig/LinkageManage/Set", HL_STRAND_BIND(&action_setLinkageConfig, std::placeholders::_1, std::placeholders::_2), SPT_LinkageSet));
        vec.push_back(ApiInfo("LinkageConfig/LinkageControl/Set", HL_STRAND_BIND(&action_triggerAlarmLinkage, std::placeholders::_1, std::placeholders::_2), SPT_None));

        //-----------------------------------Intelligent---------------------------------------------------------------------------
        // BEIJING SMART
        // opd
#if defined(_SUPPORT_BEIJING_SMART_)
        vec.push_back(ApiInfo("AI/Setup/OPD/Range", HL_STRAND_BIND(&action_rangeOPDConfig, std::placeholders::_1, std::placeholders::_2), SPT_OPDAlarm));
        vec.push_back(ApiInfo("AI/Setup/OPD/Get", HL_STRAND_BIND(&action_getOPDConfig, std::placeholders::_1, std::placeholders::_2), SPT_OPDAlarm));
        vec.push_back(ApiInfo("AI/Setup/OPD/Set", HL_STRAND_BIND(&action_setOPDConfig, std::placeholders::_1, std::placeholders::_2), SPT_OPDAlarm));

        vec.push_back(ApiInfo("AI/Setup/SVD/Range", HL_STRAND_BIND(&action_rangeSVDConfig, std::placeholders::_1, std::placeholders::_2), SPT_SVDAlarm));
        vec.push_back(ApiInfo("AI/Setup/SVD/Get", HL_STRAND_BIND(&action_getSVDConfig, std::placeholders::_1, std::placeholders::_2), SPT_SVDAlarm));
        vec.push_back(ApiInfo("AI/Setup/SVD/Set", HL_STRAND_BIND(&action_setSVDConfig, std::placeholders::_1, std::placeholders::_2), SPT_SVDAlarm));

        vec.push_back(ApiInfo("AI/Setup/FDD/Range", HL_STRAND_BIND(&action_rangeFDDConfig, std::placeholders::_1, std::placeholders::_2), SPT_FDDAlarm));
        vec.push_back(ApiInfo("AI/Setup/FDD/Get", HL_STRAND_BIND(&action_getFDDConfig, std::placeholders::_1, std::placeholders::_2), SPT_FDDAlarm));
        vec.push_back(ApiInfo("AI/Setup/FDD/Set", HL_STRAND_BIND(&action_setFDDConfig, std::placeholders::_1, std::placeholders::_2), SPT_FDDAlarm));

        vec.push_back(ApiInfo("AI/Setup/BBD/Range", HL_STRAND_BIND(&action_rangeBBDConfig, std::placeholders::_1, std::placeholders::_2), SPT_BBDAlarm));
        vec.push_back(ApiInfo("AI/Setup/BBD/Get", HL_STRAND_BIND(&action_getBBDConfig, std::placeholders::_1, std::placeholders::_2), SPT_BBDAlarm));
        vec.push_back(ApiInfo("AI/Setup/BBD/Set", HL_STRAND_BIND(&action_setBBDConfig, std::placeholders::_1, std::placeholders::_2), SPT_BBDAlarm));
#endif

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            vec.push_back(ApiInfo("AI/Setup/PID/Range", HL_STRAND_BIND(&action_rangePIDConfig, std::placeholders::_1, std::placeholders::_2), SPT_PIDAlarm));
            vec.push_back(ApiInfo("AI/Setup/PID/Get", HL_STRAND_BIND(&action_getPIDConfig, std::placeholders::_1, std::placeholders::_2), SPT_PIDAlarm));
            vec.push_back(ApiInfo("AI/Setup/PID/Set", HL_STRAND_BIND(&action_setPIDConfig, std::placeholders::_1, std::placeholders::_2), SPT_PIDAlarm));
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
        {
            vec.push_back(ApiInfo("AI/Setup/Intrusion/Range", HL_STRAND_BIND(&action_rangeIntrusionConfig, std::placeholders::_1, std::placeholders::_2), SPT_Intrusion));
            vec.push_back(ApiInfo("AI/Setup/Intrusion/Get", HL_STRAND_BIND(&action_getIntrusionConfig, std::placeholders::_1, std::placeholders::_2), SPT_Intrusion));
            vec.push_back(ApiInfo("AI/Setup/Intrusion/Set", HL_STRAND_BIND(&action_setIntrusionConfig, std::placeholders::_1, std::placeholders::_2), SPT_Intrusion));
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
        {
            vec.push_back(ApiInfo("AI/Setup/RegionEntrance/Range", HL_STRAND_BIND(&action_rangeRegionEntranceConfig, std::placeholders::_1, std::placeholders::_2), SPT_RegionEntrance));
            vec.push_back(ApiInfo("AI/Setup/RegionEntrance/Get", HL_STRAND_BIND(&action_getRegionEntranceConfig, std::placeholders::_1, std::placeholders::_2), SPT_RegionEntrance));
            vec.push_back(ApiInfo("AI/Setup/RegionEntrance/Set", HL_STRAND_BIND(&action_setRegionEntranceConfig, std::placeholders::_1, std::placeholders::_2), SPT_RegionEntrance));
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
        {
            vec.push_back(ApiInfo("AI/Setup/RegionExiting/Range", HL_STRAND_BIND(&action_rangeRegionExitingConfig, std::placeholders::_1, std::placeholders::_2), SPT_RegionExiting));
            vec.push_back(ApiInfo("AI/Setup/RegionExiting/Get", HL_STRAND_BIND(&action_getRegionExitingConfig, std::placeholders::_1, std::placeholders::_2), SPT_RegionExiting));
            vec.push_back(ApiInfo("AI/Setup/RegionExiting/Set", HL_STRAND_BIND(&action_setRegionExitingConfig, std::placeholders::_1, std::placeholders::_2), SPT_RegionExiting));
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            vec.push_back(ApiInfo("AI/Setup/LCD/Range", HL_STRAND_BIND(&action_rangeLCDConfig, std::placeholders::_1, std::placeholders::_2), SPT_LCDAlarm));
            vec.push_back(ApiInfo("AI/Setup/LCD/Get", HL_STRAND_BIND(&action_getLCDConfig, std::placeholders::_1, std::placeholders::_2), SPT_LCDAlarm));
            vec.push_back(ApiInfo("AI/Setup/LCD/Set", HL_STRAND_BIND(&action_setLCDConfig, std::placeholders::_1, std::placeholders::_2), SPT_LCDAlarm));
        }
        #if !defined(__PLATFORM_NT9856X__)
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            vec.push_back(ApiInfo("AI/Setup/SOD/Range", HL_STRAND_BIND(&action_rangeSODConfig, std::placeholders::_1, std::placeholders::_2), SPT_SODAlarm));
            vec.push_back(ApiInfo("AI/Setup/SOD/Get", HL_STRAND_BIND(&action_getSODConfig, std::placeholders::_1, std::placeholders::_2), SPT_SODAlarm));
            vec.push_back(ApiInfo("AI/Setup/SOD/Set", HL_STRAND_BIND(&action_setSODConfig, std::placeholders::_1, std::placeholders::_2), SPT_SODAlarm));
        }
        #endif
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            vec.push_back(ApiInfo("AI/Setup/PVD/Range", HL_STRAND_BIND(&action_rangePDConfig, std::placeholders::_1, std::placeholders::_2), SPT_PDAlarm));
            vec.push_back(ApiInfo("AI/Setup/PVD/Get", HL_STRAND_BIND(&action_getPDConfig, std::placeholders::_1, std::placeholders::_2), SPT_PDAlarm));
            vec.push_back(ApiInfo("AI/Setup/PVD/Set", HL_STRAND_BIND(&action_setPDConfig, std::placeholders::_1, std::placeholders::_2), SPT_PDAlarm));
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            vec.push_back(ApiInfo("AI/Setup/FD/Range", HL_STRAND_BIND(&action_rangeFDConfig, std::placeholders::_1, std::placeholders::_2), SPT_FDAlarm));
            vec.push_back(ApiInfo("AI/Setup/FD/Get", HL_STRAND_BIND(&action_getFDConfig, std::placeholders::_1, std::placeholders::_2), SPT_FDAlarm));
            vec.push_back(ApiInfo("AI/Setup/FD/Set", HL_STRAND_BIND(&action_setFDConfig, std::placeholders::_1, std::placeholders::_2), SPT_FDAlarm));
			#if !defined(__PLATFORM_NT9856X__)
            vec.push_back(ApiInfo("AI/Alarm/AttributeDetect/Range", HL_STRAND_BIND(&action_rangeAttributeDetectConfig, std::placeholders::_1, std::placeholders::_2), SPT_AttributeDetect));
            vec.push_back(ApiInfo("AI/Alarm/AttributeDetect/Get", HL_STRAND_BIND(&action_getAttributeDetectConfig, std::placeholders::_1, std::placeholders::_2), SPT_AttributeDetect));
            vec.push_back(ApiInfo("AI/Alarm/AttributeDetect/Set", HL_STRAND_BIND(&action_setAttributeDetectConfig, std::placeholders::_1, std::placeholders::_2), SPT_AttributeDetect));
            #endif
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            vec.push_back(ApiInfo("AI/Setup/CrossCount/Range", HL_STRAND_BIND(&action_rangeCCConfig, std::placeholders::_1, std::placeholders::_2), SPT_CCAlarm));
            vec.push_back(ApiInfo("AI/Setup/CrossCount/Get", HL_STRAND_BIND(&action_getCCConfig, std::placeholders::_1, std::placeholders::_2), SPT_CCAlarm));
            vec.push_back(ApiInfo("AI/Setup/CrossCount/Set", HL_STRAND_BIND(&action_setCCConfig, std::placeholders::_1, std::placeholders::_2), SPT_CCAlarm));
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_HEATMAP))
        {
            vec.push_back(ApiInfo("AI/Setup/HeatMap/Range", HL_STRAND_BIND(&action_rangeHMConfig, std::placeholders::_1, std::placeholders::_2), SPT_HMAlarm));
            vec.push_back(ApiInfo("AI/Setup/HeatMap/Get", HL_STRAND_BIND(&action_getHMConfig, std::placeholders::_1, std::placeholders::_2), SPT_HMAlarm));
            vec.push_back(ApiInfo("AI/Setup/HeatMap/Set", HL_STRAND_BIND(&action_setHMConfig, std::placeholders::_1, std::placeholders::_2), SPT_HMAlarm));
        }
        #if !defined(__PLATFORM_NT9856X__)
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            vec.push_back(ApiInfo("AI/Setup/CD/Range", HL_STRAND_BIND(&action_rangeCDConfig, std::placeholders::_1, std::placeholders::_2), SPT_CDAlarm));
            vec.push_back(ApiInfo("AI/Setup/CD/Get", HL_STRAND_BIND(&action_getCDConfig, std::placeholders::_1, std::placeholders::_2), SPT_CDAlarm));
            vec.push_back(ApiInfo("AI/Setup/CD/Set", HL_STRAND_BIND(&action_setCDConfig, std::placeholders::_1, std::placeholders::_2), SPT_CDAlarm));
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            vec.push_back(ApiInfo("AI/Setup/QD/Range", HL_STRAND_BIND(&action_rangeQDConfig, std::placeholders::_1, std::placeholders::_2), SPT_QDAlarm));
            vec.push_back(ApiInfo("AI/Setup/QD/Get", HL_STRAND_BIND(&action_getQDConfig, std::placeholders::_1, std::placeholders::_2), SPT_QDAlarm));
            vec.push_back(ApiInfo("AI/Setup/QD/Set", HL_STRAND_BIND(&action_setQDConfig, std::placeholders::_1, std::placeholders::_2), SPT_QDAlarm));
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            vec.push_back(ApiInfo("AI/Setup/LPD/Range", HL_STRAND_BIND(&action_rangeLPDConfig, std::placeholders::_1, std::placeholders::_2), SPT_LPDAlarm));
            vec.push_back(ApiInfo("AI/Setup/LPD/Get", HL_STRAND_BIND(&action_getLPDConfig, std::placeholders::_1, std::placeholders::_2), SPT_LPDAlarm));
            vec.push_back(ApiInfo("AI/Setup/LPD/Set", HL_STRAND_BIND(&action_setLPDConfig, std::placeholders::_1, std::placeholders::_2), SPT_LPDAlarm));
        }
        #endif
        if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
            vec.push_back(ApiInfo("AI/Setup/RSD/Range", HL_STRAND_BIND(&action_rangeRSDConfig, std::placeholders::_1, std::placeholders::_2), SPT_RSDAlarm));
            vec.push_back(ApiInfo("AI/Setup/RSD/Get", HL_STRAND_BIND(&action_getRSDConfig, std::placeholders::_1, std::placeholders::_2), SPT_RSDAlarm));
            vec.push_back(ApiInfo("AI/Setup/RSD/Set", HL_STRAND_BIND(&action_setRSDConfig, std::placeholders::_1, std::placeholders::_2), SPT_RSDAlarm));
        }
#ifndef __PLATFORM_NT9856X__        
        if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
        {
            vec.push_back(ApiInfo("AI/FDAttendance/Range", HL_STRAND_BIND(&action_rangeFDAttendanceConfig, std::placeholders::_1, std::placeholders::_2), SPT_AIFDAttendance));
            vec.push_back(ApiInfo("AI/FDAttendance/Get", HL_STRAND_BIND(&action_getFDAttendanceConfig, std::placeholders::_1, std::placeholders::_2), SPT_AIFDAttendance));
            vec.push_back(ApiInfo("AI/FDAttendance/Set", HL_STRAND_BIND(&action_setFDAttendanceConfig, std::placeholders::_1, std::placeholders::_2), SPT_AIFDAttendance));

            vec.push_back(ApiInfo("AI/CCStatistics/Range", HL_STRAND_BIND(&action_rangeCCStatisticsConfig, std::placeholders::_1, std::placeholders::_2), SPT_AICCStatistics));
            vec.push_back(ApiInfo("AI/CCStatistics/Get", HL_STRAND_BIND(&action_getCCStatisticsConfig, std::placeholders::_1, std::placeholders::_2), SPT_AICCStatistics));
            vec.push_back(ApiInfo("AI/CCStatistics/Set", HL_STRAND_BIND(&action_searchCCStatisticsConfig, std::placeholders::_1, std::placeholders::_2), SPT_AICCStatistics));

            vec.push_back(ApiInfo("AI/HeatMapStatistics/Range", HL_STRAND_BIND(&action_rangeHeatMapStatisticsConfig, std::placeholders::_1, std::placeholders::_2), SPT_HMStatistics));
            vec.push_back(ApiInfo("AI/HeatMapStatistics/Get", HL_STRAND_BIND(&action_getHeatMapStatisticsConfig, std::placeholders::_1, std::placeholders::_2), SPT_HMStatistics));
            vec.push_back(ApiInfo("AI/HeatMapStatistics/Set", HL_STRAND_BIND(&action_searchHeatMapStatisticsConfig, std::placeholders::_1, std::placeholders::_2), SPT_HMStatistics));
        }
        if (pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
        {
            vec.push_back(ApiInfo("AI/Setup/AISchedule/Range", HL_STRAND_BIND(&action_rangeAIFuncSchedules, std::placeholders::_1, std::placeholders::_2), SPT_AIFUNCSchedule));
            vec.push_back(ApiInfo("AI/Setup/AISchedule/Get", HL_STRAND_BIND(&action_getAIFuncSchedules, std::placeholders::_1, std::placeholders::_2), SPT_AIFUNCSchedule));
            vec.push_back(ApiInfo("AI/Setup/AISchedule/Set", HL_STRAND_BIND(&action_setAIFuncSchedules, std::placeholders::_1, std::placeholders::_2), SPT_AIFUNCSchedule));
        }
#ifdef __RS_DOME__
        vec.push_back(ApiInfo("AI/Setup/Tracking/Range", HL_STRAND_BIND(&action_rangeAutoTrack, std::placeholders::_1, std::placeholders::_2), SPT_Tracking));
        vec.push_back(ApiInfo("AI/Setup/Tracking/Get", HL_STRAND_BIND(&action_getAutoTrack, std::placeholders::_1, std::placeholders::_2), SPT_Tracking));
        vec.push_back(ApiInfo("AI/Setup/Tracking/Set", HL_STRAND_BIND(&action_setAutoTrack, std::placeholders::_1, std::placeholders::_2), SPT_Tracking));
#endif
        vec.push_back(ApiInfo("AI/Faces/GetImagesFeature/Get", HL_STRAND_BIND(&action_GetImagesFeature, std::placeholders::_1, std::placeholders::_2), SPT_None));
#endif
        vec.push_back(ApiInfo("AI/IntProcStatus/Get", HL_STRAND_BIND(&action_getIntProcStatus, std::placeholders::_1, std::placeholders::_2), SPT_IntProcStatus));
#endif
        vec.push_back(ApiInfo("Event/ChnSmart/Range", HL_STRAND_BIND(&action_RangChnSmartConfig, std::placeholders::_1, std::placeholders::_2), SPT_ChnSmart));
        vec.push_back(ApiInfo("Event/ChnSmart/Get", HL_STRAND_BIND(&action_GetChnSmartConfig, std::placeholders::_1, std::placeholders::_2), SPT_ChnSmart));
        vec.push_back(ApiInfo("Event/ChnSmart/Set", HL_STRAND_BIND(&action_SetChnSmartConfig, std::placeholders::_1, std::placeholders::_2), SPT_ChnSmart));

        vec.push_back(ApiInfo("Event/SettingConfig/Range", HL_STRAND_BIND(&action_RangEventSettingMenuConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventMenuSetting));
        vec.push_back(ApiInfo("Event/SettingConfig/Get", HL_STRAND_BIND(&action_GetEventSettingMenuConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventMenuSetting));
        vec.push_back(ApiInfo("Event/SettingConfig/Set", HL_STRAND_BIND(&action_SetEventSettingMenuConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventMenuSetting));

        vec.push_back(ApiInfo("Event/Plan/Range", HL_STRAND_BIND(&action_RangEventPlanMenuConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventPlan));
        vec.push_back(ApiInfo("Event/Plan/Get", HL_STRAND_BIND(&action_GetEventPlanMenuConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventPlan));
        vec.push_back(ApiInfo("Event/Plan/Set", HL_STRAND_BIND(&action_SetEventPlanMenuConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventPlan));

        vec.push_back(ApiInfo("Event/AlarmLinkage/Range", HL_STRAND_BIND(&action_RangEventLinkMenuConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventLink));
        vec.push_back(ApiInfo("Event/AlarmLinkage/Get", HL_STRAND_BIND(&action_GetEventLinkMenuConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventLink));
        vec.push_back(ApiInfo("Event/AlarmLinkage/Set", HL_STRAND_BIND(&action_SetEventLinkMenuConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventLink));

#ifdef _SUPPORT_THERMAL_
        vec.push_back(ApiInfo("Event/Area/Range", HL_STRAND_BIND(&action_RangEventAreaConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventArea));
        vec.push_back(ApiInfo("Event/Area/Get", HL_STRAND_BIND(&action_GetEventAreaConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventArea));
        vec.push_back(ApiInfo("Event/Area/Set", HL_STRAND_BIND(&action_SetEventAreaConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventArea));
        vec.push_back(ApiInfo("Event/Area/Add", HL_STRAND_BIND(&action_AddEventAreaConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventArea));
        vec.push_back(ApiInfo("Event/Area/Delete", HL_STRAND_BIND(&action_DeleteEventAreaConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventArea));

        vec.push_back(ApiInfo("Thermal/Setup/FireDetection/Range", HL_STRAND_BIND(&action_rangeFireDetectionConfig, std::placeholders::_1, std::placeholders::_2), SPT_FIREAlarm));
        vec.push_back(ApiInfo("Thermal/Setup/FireDetection/Get", HL_STRAND_BIND(&action_getFireDetectionConfig, std::placeholders::_1, std::placeholders::_2), SPT_FIREAlarm));
        vec.push_back(ApiInfo("Thermal/Setup/FireDetection/Set", HL_STRAND_BIND(&action_setFireDetectionConfig, std::placeholders::_1, std::placeholders::_2), SPT_FIREAlarm));

        vec.push_back(ApiInfo("Thermal/Setup/Measurement/Range", HL_STRAND_BIND(&action_rangeMeasurementConfig, std::placeholders::_1, std::placeholders::_2), SPT_MEASUREAlarm));
        vec.push_back(ApiInfo("Thermal/Setup/Measurement/Get", HL_STRAND_BIND(&action_getMeasurementConfig, std::placeholders::_1, std::placeholders::_2), SPT_MEASUREAlarm));
        vec.push_back(ApiInfo("Thermal/Setup/Measurement/Set", HL_STRAND_BIND(&action_setMeasurementConfig, std::placeholders::_1, std::placeholders::_2), SPT_MEASUREAlarm));

        vec.push_back(ApiInfo("Thermal/Setup/MeasurementRules/Range", HL_STRAND_BIND(&action_rangeMeasurementRulesConfig, std::placeholders::_1, std::placeholders::_2), SPT_RULESAlarm));
        vec.push_back(ApiInfo("Thermal/Setup/MeasurementRules/Get", HL_STRAND_BIND(&action_getMeasurementRulesConfig, std::placeholders::_1, std::placeholders::_2), SPT_RULESAlarm));
        vec.push_back(ApiInfo("Thermal/Setup/MeasurementRules/Set", HL_STRAND_BIND(&action_setMeasurementRulesConfig, std::placeholders::_1, std::placeholders::_2), SPT_RULESAlarm));
        vec.push_back(ApiInfo("Thermal/Setup/MeasurementRules/Add", HL_STRAND_BIND(&action_addMeasurementRulesConfig, std::placeholders::_1, std::placeholders::_2), SPT_RULESAlarm));
        vec.push_back(ApiInfo("Thermal/Setup/MeasurementRules/Delete", HL_STRAND_BIND(&action_deleteMeasurementRulesConfig, std::placeholders::_1, std::placeholders::_2), SPT_RULESAlarm));

        if (pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
        {
            vec.push_back(ApiInfo("Thermal/Setup/Schedule/Range", HL_STRAND_BIND(&action_rangeThermalFuncSchedules, std::placeholders::_1, std::placeholders::_2), SPT_TFUNCSchedule));
            vec.push_back(ApiInfo("Thermal/Setup/Schedule/Get", HL_STRAND_BIND(&action_getThermalFuncSchedules, std::placeholders::_1, std::placeholders::_2), SPT_TFUNCSchedule));
            vec.push_back(ApiInfo("Thermal/Setup/Schedule/Set", HL_STRAND_BIND(&action_setThermalFuncSchedules, std::placeholders::_1, std::placeholders::_2), SPT_TFUNCSchedule));
        }

        vec.push_back(ApiInfo("PreviewChannel/PreviewShowTempByPos/Get", HL_STRAND_BIND(&action_getPreviewMeasurementTempByPos, std::placeholders::_1, std::placeholders::_2), SPT_MESURETempByPos));
#endif

        //-----------------------------------Storage----------------------------------------------------------------------------
        if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
        {
            vec.push_back(ApiInfo("StorageConfig/Disk/Range", HL_STRAND_BIND(&action_rangeDiskConfig, std::placeholders::_1, std::placeholders::_2), SPT_DiskManage));
            vec.push_back(ApiInfo("StorageConfig/Disk/Get", HL_STRAND_BIND(&action_getDiskConfig, std::placeholders::_1, std::placeholders::_2), SPT_DiskManage));
            vec.push_back(ApiInfo("StorageConfig/Disk/Set", HL_STRAND_BIND(&action_setDiskConfig, std::placeholders::_1, std::placeholders::_2), SPT_DiskManage));
            vec.push_back(ApiInfo("StorageConfig/Disk/Format", HL_STRAND_BIND(&action_callDiskFormat, std::placeholders::_1, std::placeholders::_2), SPT_DiskManage));
            vec.push_back(ApiInfo("StorageConfig/Disk/Control", HL_STRAND_BIND(&action_controlDiskConfig, std::placeholders::_1, std::placeholders::_2), SPT_DiskManage));
            vec.push_back(ApiInfo("StorageConfig/Disk/Format/Progress", HL_STRAND_BIND(&action_getDiskFormatPercent, std::placeholders::_1, std::placeholders::_2), SPT_DiskManage));
        }
        
#ifdef _SUPPORT_CLOUDSTORAGE_
        vec.push_back(ApiInfo("StorageConfig/Cloud/Range", HL_STRAND_BIND(&action_rangeCloudConfig, std::placeholders::_1, std::placeholders::_2), SPT_CloudStorage));
        vec.push_back(ApiInfo("StorageConfig/Cloud/Get", HL_STRAND_BIND(&action_getCloudConfig, std::placeholders::_1, std::placeholders::_2), SPT_CloudStorage));
        vec.push_back(ApiInfo("StorageConfig/Cloud/Set", HL_STRAND_BIND(&action_setCloudConfig, std::placeholders::_1, std::placeholders::_2), SPT_CloudStorage));
        vec.push_back(ApiInfo("StorageConfig/Cloud/Control", HL_STRAND_BIND(&action_activateCloudConfig, std::placeholders::_1, std::placeholders::_2), SPT_CloudStorage));
#endif

        vec.push_back(ApiInfo("DeviceConfig/Audio/Range", HL_STRAND_BIND(&action_rangeAudioConfig, std::placeholders::_1, std::placeholders::_2), SPT_AudioManage));
        vec.push_back(ApiInfo("DeviceConfig/Audio/Get", HL_STRAND_BIND(&action_getAudioConfig, std::placeholders::_1, std::placeholders::_2), SPT_AudioManage));
        vec.push_back(ApiInfo("DeviceConfig/Audio/Set", HL_STRAND_BIND(&action_setAudioConfig, std::placeholders::_1, std::placeholders::_2), SPT_AudioManage));
		vec.push_back(ApiInfo("DeviceConfig/Audio/Default", HL_STRAND_BIND(&action_defaultAudioConfig, std::placeholders::_1, std::placeholders::_2), SPT_AudioManage));

        //-----------------------------------Schedules---------------------------------------------------------------------------
        vec.push_back(ApiInfo("Schedules/Template/Range", HL_STRAND_BIND(&action_rangeSchedulesTemplate, std::placeholders::_1, std::placeholders::_2), SPT_ScheduleTemplate));
        vec.push_back(ApiInfo("Schedules/Template/Get", HL_STRAND_BIND(&action_getSchedulesTemplate, std::placeholders::_1, std::placeholders::_2), SPT_ScheduleTemplate));
        vec.push_back(ApiInfo("Schedules/Template/Set", HL_STRAND_BIND(&action_setSchedulesTemplate, std::placeholders::_1, std::placeholders::_2), SPT_ScheduleTemplate));

        vec.push_back(ApiInfo("AlarmConfig/IOSchedule/Range", HL_STRAND_BIND(&action_rangeIOSchedules, std::placeholders::_1, std::placeholders::_2), SPT_IOSchedule));
        vec.push_back(ApiInfo("AlarmConfig/IOSchedule/Get", HL_STRAND_BIND(&action_getIOSchedules, std::placeholders::_1, std::placeholders::_2), SPT_IOSchedule));
        vec.push_back(ApiInfo("AlarmConfig/IOSchedule/Set", HL_STRAND_BIND(&action_setIOSchedules, std::placeholders::_1, std::placeholders::_2), SPT_IOSchedule));

        vec.push_back(ApiInfo("Schedules/Record/Range", HL_STRAND_BIND(&action_rangeRecordSchedules, std::placeholders::_1, std::placeholders::_2), SPT_RecordSchedule));
        vec.push_back(ApiInfo("Schedules/Record/Get", HL_STRAND_BIND(&action_getRecordSchedules, std::placeholders::_1, std::placeholders::_2), SPT_RecordSchedule));
        vec.push_back(ApiInfo("Schedules/Record/Set", HL_STRAND_BIND(&action_setRecordSchedules, std::placeholders::_1, std::placeholders::_2), SPT_RecordSchedule));

#ifdef _SUPPORT_SDCAPTURE_
        vec.push_back(ApiInfo("Schedules/Capture/Range", HL_STRAND_BIND(&action_rangeCaptureSchedules, std::placeholders::_1, std::placeholders::_2), SPT_CaptureSchedule));
        vec.push_back(ApiInfo("Schedules/Capture/Get", HL_STRAND_BIND(&action_getCaptureSchedules, std::placeholders::_1, std::placeholders::_2), SPT_CaptureSchedule));
        vec.push_back(ApiInfo("Schedules/Capture/Set", HL_STRAND_BIND(&action_setCaptureSchedules, std::placeholders::_1, std::placeholders::_2), SPT_CaptureSchedule));
#endif

#if !defined(_SDK_SC335X_16M_)
        vec.push_back(ApiInfo("Schedules/Email/Range", HL_STRAND_BIND(&action_rangeEmailSchedules, std::placeholders::_1, std::placeholders::_2), SPT_EmailSchedule));
        vec.push_back(ApiInfo("Schedules/Email/Get", HL_STRAND_BIND(&action_getEmailSchedules, std::placeholders::_1, std::placeholders::_2), SPT_EmailSchedule));
        vec.push_back(ApiInfo("Schedules/Email/Set", HL_STRAND_BIND(&action_setEmailSchedules, std::placeholders::_1, std::placeholders::_2), SPT_EmailSchedule));

        vec.push_back(ApiInfo("Schedules/Intelligent/Range", HL_STRAND_BIND(&action_rangeIntelligentSchedules, std::placeholders::_1, std::placeholders::_2), SPT_IntelligentSchedule));
        vec.push_back(ApiInfo("Schedules/Intelligent/Get", HL_STRAND_BIND(&action_getIntelligentSchedules, std::placeholders::_1, std::placeholders::_2), SPT_IntelligentSchedule));
        vec.push_back(ApiInfo("Schedules/Intelligent/Set", HL_STRAND_BIND(&action_setIntelligentSchedules, std::placeholders::_1, std::placeholders::_2), SPT_IntelligentSchedule));

        vec.push_back(ApiInfo("Schedules/AI/Range", HL_STRAND_BIND(&action_rangeAISchedules, std::placeholders::_1, std::placeholders::_2), SPT_AISchedule));
        vec.push_back(ApiInfo("Schedules/AI/Get", HL_STRAND_BIND(&action_getAISchedules, std::placeholders::_1, std::placeholders::_2), SPT_AISchedule));
        vec.push_back(ApiInfo("Schedules/AI/Set", HL_STRAND_BIND(&action_setAISchedules, std::placeholders::_1, std::placeholders::_2), SPT_AISchedule));

        vec.push_back(ApiInfo("Schedules/Alarm/Range", HL_STRAND_BIND(&action_rangeAlarmSchedules, std::placeholders::_1, std::placeholders::_2), SPT_AlarmSchedule));
        vec.push_back(ApiInfo("Schedules/Alarm/Get", HL_STRAND_BIND(&action_getAlarmSchedules, std::placeholders::_1, std::placeholders::_2), SPT_AlarmSchedule));
        vec.push_back(ApiInfo("Schedules/Alarm/Set", HL_STRAND_BIND(&action_setAlarmSchedules, std::placeholders::_1, std::placeholders::_2), SPT_AlarmSchedule));
#endif

#ifdef __RS_DOME__
        vec.push_back(ApiInfo("Schedules/PtzTasks/Range", HL_STRAND_BIND(&action_rangePtzFuncSchedule, std::placeholders::_1, std::placeholders::_2), SPT_PtzFuncSchedule));
        vec.push_back(ApiInfo("Schedules/PtzTasks/Get", HL_STRAND_BIND(&action_getPtzFuncSchedule, std::placeholders::_1, std::placeholders::_2), SPT_PtzFuncSchedule));
        vec.push_back(ApiInfo("Schedules/PtzTasks/Set", HL_STRAND_BIND(&action_setPtzFuncSchedule, std::placeholders::_1, std::placeholders::_2), SPT_PtzFuncSchedule));
#endif

        vec.push_back(ApiInfo("Schedules/Deterrence/Range", HL_STRAND_BIND(&action_rangeDeterrenceSchedules, std::placeholders::_1, std::placeholders::_2), SPT_FloodLightSchedule));
        vec.push_back(ApiInfo("Schedules/Deterrence/Get", HL_STRAND_BIND(&action_getDeterrenceSchedules, std::placeholders::_1, std::placeholders::_2), SPT_FloodLightSchedule));
        vec.push_back(ApiInfo("Schedules/Deterrence/Set", HL_STRAND_BIND(&action_setDeterrenceSchedules, std::placeholders::_1, std::placeholders::_2), SPT_FloodLightSchedule));
#if !defined(_SDK_SC335X_16M_)
        vec.push_back(ApiInfo("Schedules/PTZ/Range", HL_STRAND_BIND(&action_rangePTZSchedules, std::placeholders::_1, std::placeholders::_2), SPT_FloodLightSchedule));
        vec.push_back(ApiInfo("Schedules/PTZ/Get", HL_STRAND_BIND(&action_rangePTZSchedules, std::placeholders::_1, std::placeholders::_2), SPT_FloodLightSchedule));
        vec.push_back(ApiInfo("Schedules/PTZ/Set", HL_STRAND_BIND(&action_rangePTZSchedules, std::placeholders::_1, std::placeholders::_2), SPT_FloodLightSchedule));
#endif

		vec.push_back(ApiInfo("Schedules/Disarming/Range", HL_STRAND_BIND(&action_rangeDisarmingSchedules, std::placeholders::_1, std::placeholders::_2), SPT_DisarmingSchedule));
        vec.push_back(ApiInfo("Schedules/Disarming/Get", HL_STRAND_BIND(&action_getDisarmingSchedules, std::placeholders::_1, std::placeholders::_2), SPT_DisarmingSchedule));
        vec.push_back(ApiInfo("Schedules/Disarming/Set", HL_STRAND_BIND(&action_setDisarmingSchedules, std::placeholders::_1, std::placeholders::_2), SPT_DisarmingSchedule));

        //-----------------------------------Channel----------------------------------------------------------------------------
        vec.push_back(ApiInfo("ChannelConfig/IPChannel/Range", HL_STRAND_BIND(&action_rangeIPChannelConfig, std::placeholders::_1, std::placeholders::_2), SPT_DigitalChnConfig));
        vec.push_back(ApiInfo("ChannelConfig/IPChannel/Get", HL_STRAND_BIND(&action_getIPChannelConfig, std::placeholders::_1, std::placeholders::_2), SPT_DigitalChnConfig));
        vec.push_back(ApiInfo("ChannelConfig/IPChannel/Set", HL_STRAND_BIND(&action_setIPChannelConfig, std::placeholders::_1, std::placeholders::_2), SPT_DigitalChnConfig));

        vec.push_back(ApiInfo("ChannelConfig/OSD/Range", HL_STRAND_BIND(&action_rangeOSDConfig, std::placeholders::_1, std::placeholders::_2), SPT_LiveConfig));
        vec.push_back(ApiInfo("ChannelConfig/OSD/Get", HL_STRAND_BIND(&action_getOSDConfig, std::placeholders::_1, std::placeholders::_2), SPT_LiveConfig));
        vec.push_back(ApiInfo("ChannelConfig/OSD/Set", HL_STRAND_BIND(&action_setOSDConfig, std::placeholders::_1, std::placeholders::_2), SPT_LiveConfig));

        vec.push_back(ApiInfo("ChannelConfig/Color/Range", HL_STRAND_BIND(&action_rangeColorConfig, std::placeholders::_1, std::placeholders::_2), SPT_ImageCtrl));
        vec.push_back(ApiInfo("ChannelConfig/Color/Get", HL_STRAND_BIND(&action_getColorConfig, std::placeholders::_1, std::placeholders::_2), SPT_ImageCtrl));
        vec.push_back(ApiInfo("ChannelConfig/Color/Set", HL_STRAND_BIND(&action_setColorConfig, std::placeholders::_1, std::placeholders::_2), SPT_ImageCtrl));
        vec.push_back(ApiInfo("ChannelConfig/Color/Default", HL_STRAND_BIND(&action_defaultColorConfig, std::placeholders::_1, std::placeholders::_2), SPT_ImageCtrl));

        vec.push_back(ApiInfo("ChannelConfig/ImageControl/Range", HL_STRAND_BIND(&action_rangeImageControlConfig, std::placeholders::_1, std::placeholders::_2), SPT_ImageCtrl));
        vec.push_back(ApiInfo("ChannelConfig/ImageControl/Get", HL_STRAND_BIND(&action_getImageControlConfig, std::placeholders::_1, std::placeholders::_2), SPT_ImageCtrl));
        vec.push_back(ApiInfo("ChannelConfig/ImageControl/Set", HL_STRAND_BIND(&action_setImageControlConfig, std::placeholders::_1, std::placeholders::_2), SPT_ImageCtrl));
        vec.push_back(ApiInfo("ChannelConfig/ImageControl/Default", HL_STRAND_BIND(&action_defaulImageControlConfig, std::placeholders::_1, std::placeholders::_2), SPT_ImageCtrl));
#ifdef _SUPPORT_THERMAL_
        vec.push_back(ApiInfo("ChannelConfig/ImageControl/InfraredCorr", HL_STRAND_BIND(&action_callInfraredCorrControlConfig, std::placeholders::_1, std::placeholders::_2), SPT_ImageCtrl));
#endif

#if !defined(_SDK_SC335X_16M_) && !defined(__PLATFORM_NT9856X__)
        vec.push_back(ApiInfo("ChannelConfig/ROI/Range", HL_STRAND_BIND(&action_rangeRoiConfig, std::placeholders::_1, std::placeholders::_2), SPT_Roi));
        vec.push_back(ApiInfo("ChannelConfig/ROI/Get", HL_STRAND_BIND(&action_getRoiConfig, std::placeholders::_1, std::placeholders::_2), SPT_Roi));
        vec.push_back(ApiInfo("ChannelConfig/ROI/Set", HL_STRAND_BIND(&action_setRoiConfig, std::placeholders::_1, std::placeholders::_2), SPT_Roi));
#endif

#ifdef __RS_DOME__
        vec.push_back(ApiInfo("ChannelConfig/PTZ/Range", HL_STRAND_BIND(&action_rangePTZConfig, std::placeholders::_1, std::placeholders::_2), SPT_PTZConfig));
        vec.push_back(ApiInfo("ChannelConfig/PTZ/Get", HL_STRAND_BIND(&action_getPTZConfig, std::placeholders::_1, std::placeholders::_2), SPT_PTZConfig));
        vec.push_back(ApiInfo("ChannelConfig/PTZ/Set", HL_STRAND_BIND(&action_setPTZConfig, std::placeholders::_1, std::placeholders::_2), SPT_PTZConfig));
        
        vec.push_back(ApiInfo("LinkageConfig/PTZLinkageControl/Set", HL_STRAND_BIND(&action_setPTZLinkageNVRConfig, std::placeholders::_1, std::placeholders::_2), SPT_PTZLinkageNVRConfig));
#endif
        vec.push_back(ApiInfo("ChannelConfig/VideoCover/Range", HL_STRAND_BIND(&action_rangeVideoCoverConfig, std::placeholders::_1, std::placeholders::_2), SPT_VideoCover));
        vec.push_back(ApiInfo("ChannelConfig/VideoCover/Get", HL_STRAND_BIND(&action_getVideoCoverConfig, std::placeholders::_1, std::placeholders::_2), SPT_VideoCover));
        vec.push_back(ApiInfo("ChannelConfig/VideoCover/Set", HL_STRAND_BIND(&action_setVideoCoverConfig, std::placeholders::_1, std::placeholders::_2), SPT_VideoCover));
        vec.push_back(ApiInfo("ChannelConfig/VideoCover/Control", HL_STRAND_BIND(&action_setVideoCoverConfig, std::placeholders::_1, std::placeholders::_2), SPT_VideoCover));

        //-----------------------------------Stream-----------------------------------------------------------------------------
        vec.push_back(ApiInfo("StreamConfig/MainStream/Range", HL_STRAND_BIND(&action_rangeMainStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_MainStreamConfig));
        vec.push_back(ApiInfo("StreamConfig/MainStream/Get", HL_STRAND_BIND(&action_getMainStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_MainStreamConfig));
        vec.push_back(ApiInfo("StreamConfig/MainStream/Set", HL_STRAND_BIND(&action_setMainStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_MainStreamConfig));

        vec.push_back(ApiInfo("StreamConfig/SubStream/Range", HL_STRAND_BIND(&action_rangeSubStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_SubStreamConfig));
        vec.push_back(ApiInfo("StreamConfig/SubStream/Get", HL_STRAND_BIND(&action_getSubStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_SubStreamConfig));
        vec.push_back(ApiInfo("StreamConfig/SubStream/Set", HL_STRAND_BIND(&action_setSubStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_SubStreamConfig));

#if !defined(_SDK_SC335X_16M_)
        vec.push_back(ApiInfo("StreamConfig/MobileStream/Range", HL_STRAND_BIND(&action_rangeMobileStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_MobileStreamConfig));
        vec.push_back(ApiInfo("StreamConfig/MobileStream/Get", HL_STRAND_BIND(&action_getMobileStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_MobileStreamConfig));
        vec.push_back(ApiInfo("StreamConfig/MobileStream/Set", HL_STRAND_BIND(&action_setMobileStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_MobileStreamConfig));
#endif

#ifdef _SUPPORT_STREAM_FOURTH_
        vec.push_back(ApiInfo("StreamConfig/FourthStream/Range", HL_STRAND_BIND(&action_rangeFourthStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_FourthStreamConfig));
        vec.push_back(ApiInfo("StreamConfig/FourthStream/Get", HL_STRAND_BIND(&action_getFourthStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_FourthStreamConfig));
        vec.push_back(ApiInfo("StreamConfig/FourthStream/Set", HL_STRAND_BIND(&action_setFourthStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_FourthStreamConfig));
#endif

        vec.push_back(ApiInfo("StreamConfig/EventStream/Range", HL_STRAND_BIND(&action_rangeEventStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventStreamConfig));
        vec.push_back(ApiInfo("StreamConfig/EventStream/Get", HL_STRAND_BIND(&action_getEventStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventStreamConfig));
        vec.push_back(ApiInfo("StreamConfig/EventStream/Set", HL_STRAND_BIND(&action_setEventStreamConfig, std::placeholders::_1, std::placeholders::_2), SPT_EventStreamConfig));

#ifdef _SUPPORT_SDCAPTURE_
        vec.push_back(ApiInfo("StreamConfig/Capture/Range", HL_STRAND_BIND(&action_rangeCaptureConfig, std::placeholders::_1, std::placeholders::_2), SPT_Capture));
        vec.push_back(ApiInfo("StreamConfig/Capture/Get", HL_STRAND_BIND(&action_getCaptureConfig, std::placeholders::_1, std::placeholders::_2), SPT_Capture));
        vec.push_back(ApiInfo("StreamConfig/Capture/Set", HL_STRAND_BIND(&action_setCaptureConfig, std::placeholders::_1, std::placeholders::_2), SPT_Capture));
#endif
        vec.push_back(ApiInfo("Preview/StreamUrl/Get", HL_STRAND_BIND(&action_getStreamUrlConfig, std::placeholders::_1, std::placeholders::_2), SPT_StreamUrl));

        //-----------------------------------Record------------------------------------------------------------------------------
        vec.push_back(ApiInfo("Playback/PlaybackPage/Range", HL_STRAND_BIND(&action_rangePlaybackPage, std::placeholders::_1, std::placeholders::_2)));
        vec.push_back(ApiInfo("Playback/Picture/Get", HL_STRAND_BIND(&action_getSearchPicture, std::placeholders::_1, std::placeholders::_2), SPT_PICSEARCH));

        vec.push_back(ApiInfo("RecordConfig/Range", HL_STRAND_BIND(&action_rangeRecordConfig, std::placeholders::_1, std::placeholders::_2), SPT_RecordConfig));
        vec.push_back(ApiInfo("RecordConfig/Get", HL_STRAND_BIND(&action_getRecordConfig, std::placeholders::_1, std::placeholders::_2), SPT_RecordConfig));
        vec.push_back(ApiInfo("RecordConfig/Set", HL_STRAND_BIND(&action_setRecordConfig, std::placeholders::_1, std::placeholders::_2), SPT_RecordConfig));
		vec.push_back(ApiInfo("RecordConfig/Default", HL_STRAND_BIND(&action_defaultRecordConfig, std::placeholders::_1, std::placeholders::_2), SPT_RecordConfig));
		
        vec.push_back(ApiInfo("Playback/SearchRecord/Range", HL_STRAND_BIND(&action_rangeSearchRecord, std::placeholders::_1, std::placeholders::_2)));
        vec.push_back(ApiInfo("Playback/SearchRecord/Search", HL_STRAND_BIND(&action_getSearchRecord, std::placeholders::_1, std::placeholders::_2)));
        vec.push_back(ApiInfo("Playback/SearchMonth/Range", HL_STRAND_BIND(&action_rangeSearchMonth, std::placeholders::_1, std::placeholders::_2), SPT_MONTHSEARCH));
        vec.push_back(ApiInfo("Playback/SearchMonth/Get", HL_STRAND_BIND(&action_getSearchMonth, std::placeholders::_1, std::placeholders::_2), SPT_MONTHSEARCH));
        vec.push_back(ApiInfo("Playback/Picture/Range", HL_STRAND_BIND(&action_rangeSearchPicture, std::placeholders::_1, std::placeholders::_2), SPT_PICSEARCH));
        vec.push_back(ApiInfo("Playback/Picture/Get", HL_STRAND_BIND(&action_getSearchPicture, std::placeholders::_1, std::placeholders::_2), SPT_PICSEARCH));

        vec.push_back(ApiInfo("Playback/Tag/Range", HL_STRAND_BIND(&action_rangeSearchTag, std::placeholders::_1, std::placeholders::_2), SPT_TAGSEARCH)); //---gwq
        vec.push_back(ApiInfo("Playback/Tag/Get", HL_STRAND_BIND(&action_getSearchTag, std::placeholders::_1, std::placeholders::_2), SPT_TAGSEARCH));
        vec.push_back(ApiInfo("Playback/Tag/Set", HL_STRAND_BIND(&action_setSearchTag, std::placeholders::_1, std::placeholders::_2), SPT_TAGSEARCH));
        //-----------------------------------Maintenance---------------------------------------------------------------------------
        vec.push_back(ApiInfo("Maintenance/Log/Range", HL_STRAND_BIND(&action_rangeLog, std::placeholders::_1, std::placeholders::_2), SPT_Log));
        vec.push_back(ApiInfo("Maintenance/Log/Set", HL_STRAND_BIND(&action_writeLog, std::placeholders::_1, std::placeholders::_2), SPT_None));

        vec.push_back(ApiInfo("Maintenance/Reset/Range", HL_STRAND_BIND(&action_rangeFactoryReset, std::placeholders::_1, std::placeholders::_2), SPT_SysFactoryReset));
        vec.push_back(ApiInfo("Maintenance/Reset/Get", HL_STRAND_BIND(&action_getFactoryReset, std::placeholders::_1, std::placeholders::_2), SPT_SysFactoryReset));
        vec.push_back(ApiInfo("Maintenance/Reset/Set", HL_STRAND_BIND(&action_setFactoryReset, std::placeholders::_1, std::placeholders::_2), SPT_SysFactoryReset));

        vec.push_back(ApiInfo("Maintenance/AutoReboot/Range", HL_STRAND_BIND(&action_rangeAutoReboot, std::placeholders::_1, std::placeholders::_2), SPT_AutoReboot));
        vec.push_back(ApiInfo("Maintenance/AutoReboot/Get", HL_STRAND_BIND(&action_getAutoReboot, std::placeholders::_1, std::placeholders::_2), SPT_AutoReboot));
        vec.push_back(ApiInfo("Maintenance/AutoReboot/Set", HL_STRAND_BIND(&action_setAutoReboot, std::placeholders::_1, std::placeholders::_2), SPT_AutoReboot));
        vec.push_back(ApiInfo("Maintenance/ParamManagement/Get", HL_STRAND_BIND(&action_getParamManagement, std::placeholders::_1, std::placeholders::_2), SPT_ParaManage));
        vec.push_back(ApiInfo("Maintenance/ParamManagement/Set", HL_STRAND_BIND(&action_setParamManagement, std::placeholders::_1, std::placeholders::_2), SPT_ParaManage));

        vec.push_back(ApiInfo("Snapshot/Range", HL_STRAND_BIND(&action_rangeSnapshot, std::placeholders::_1, std::placeholders::_2), SPT_Snapshot));
        vec.push_back(ApiInfo("Snapshot/Get", HL_STRAND_BIND(&action_getSnapshot, std::placeholders::_1, std::placeholders::_2), SPT_Snapshot));

        vec.push_back(ApiInfo("MutexParam/Get", HL_STRAND_BIND(&action_getMutexParam, std::placeholders::_1, std::placeholders::_2), SPT_None));

        vec.push_back(ApiInfo("PreviewChannel/Floodlight2AudioAlarm/Get", HL_STRAND_BIND(&action_getLightSirenInfo, std::placeholders::_1, std::placeholders::_2), SPT_LightSiren));
        vec.push_back(ApiInfo("PreviewChannel/Floodlight2AudioAlarm/Set", HL_STRAND_BIND(&action_ControlLightSiren, std::placeholders::_1, std::placeholders::_2), SPT_LightSiren));

        vec.push_back(ApiInfo("PreviewChannel/Dualtalk/Get", HL_STRAND_BIND(&action_getDualtalkInfo, std::placeholders::_1, std::placeholders::_2), SPT_Dualtalk));
        vec.push_back(ApiInfo("PreviewChannel/Dualtalk/Control", HL_STRAND_BIND(&action_ControlDualtalk, std::placeholders::_1, std::placeholders::_2), SPT_Dualtalk));

        vec.push_back(ApiInfo("PreviewChannel/ManualAlarm/Get", HL_STRAND_BIND(&action_getManulAlarmControl, std::placeholders::_1, std::placeholders::_2), SPT_ManualAlarm));
        vec.push_back(ApiInfo("PreviewChannel/ManualAlarm/Set", HL_STRAND_BIND(&action_setManulAlarmControl, std::placeholders::_1, std::placeholders::_2), SPT_ManualAlarm));
		
		vec.push_back(ApiInfo("PreviewChannel/ControlBtn/Get", HL_STRAND_BIND(&action_getPreviewChannelControl, std::placeholders::_1, std::placeholders::_2), SPT_PreviewChannelControl));
        vec.push_back(ApiInfo("PreviewChannel/ControlBtn/Set", HL_STRAND_BIND(&action_setPreviewChannelControl, std::placeholders::_1, std::placeholders::_2), SPT_PreviewChannelControl));

        vec.push_back(ApiInfo("PreviewChannel/RegionFocus/Get", HL_STRAND_BIND(&action_getRegionFocus, std::placeholders::_1, std::placeholders::_2), SPT_PreviewChannelControl));
        vec.push_back(ApiInfo("PreviewChannel/RegionFocus/Set", HL_STRAND_BIND(&action_setRegionFocus, std::placeholders::_1, std::placeholders::_2), SPT_PreviewChannelControl));

        vec.push_back(ApiInfo("Maintenance/CloudUpgrade/Check", HL_STRAND_BIND(&action_CloudUpgrade_Upgrade, std::placeholders::_1, std::placeholders::_2), SPT_None));

        vec.push_back(ApiInfo("Maintenance/FtpUpgrade/Range", HL_STRAND_BIND(&action_ftpUpgradeRange, std::placeholders::_1, std::placeholders::_2), SPT_FtpUpgrade));
        vec.push_back(ApiInfo("Maintenance/FtpUpgrade/Get", HL_STRAND_BIND(&action_ftpUpgradeGet, std::placeholders::_1, std::placeholders::_2), SPT_FtpUpgrade));
        vec.push_back(ApiInfo("Maintenance/FtpUpgrade/Set", HL_STRAND_BIND(&action_ftpUpgradeSet, std::placeholders::_1, std::placeholders::_2), SPT_FtpUpgrade));
    #ifndef _SUPPOR_CERTIFICATIONS_
        vec.push_back(ApiInfo("Maintenance/FtpUpgrade/Check", HL_STRAND_BIND(&action_ftpUpgradeCheck, std::placeholders::_1, std::placeholders::_2), SPT_FtpUpgrade));
    #endif
        vec.push_back(ApiInfo("Maintenance/FtpUpgrade/Upgrade", HL_STRAND_BIND(&action_ftpUpgradeUpgrade, std::placeholders::_1, std::placeholders::_2), SPT_FtpUpgrade));
        vec.push_back(ApiInfo("Maintenance/FtpUpgrade/Progress", HL_STRAND_BIND(&action_ftpUpgradeProgress, std::placeholders::_1, std::placeholders::_2), SPT_FtpUpgrade));

        vec.push_back(ApiInfo("Maintenance/HttpUpgrade/Range", HL_STRAND_BIND(&action_httpUpgradeRange, std::placeholders::_1, std::placeholders::_2), SPT_HttpUpgrade));
        vec.push_back(ApiInfo("Maintenance/HttpUpgrade/Get", HL_STRAND_BIND(&action_httpUpgradeGet, std::placeholders::_1, std::placeholders::_2), SPT_HttpUpgrade));
        vec.push_back(ApiInfo("Maintenance/HttpUpgrade/Set", HL_STRAND_BIND(&action_httpUpgradeSet, std::placeholders::_1, std::placeholders::_2), SPT_HttpUpgrade));
    #ifndef _SUPPOR_CERTIFICATIONS_
        vec.push_back(ApiInfo("Maintenance/HttpUpgrade/Check", HL_STRAND_BIND(&action_httpUpgradeCheck, std::placeholders::_1, std::placeholders::_2), SPT_HttpUpgrade));
    #endif
        vec.push_back(ApiInfo("Maintenance/HttpUpgrade/Upgrade", HL_STRAND_BIND(&action_httpUpgradeUpgrade, std::placeholders::_1, std::placeholders::_2), SPT_HttpUpgrade));
        vec.push_back(ApiInfo("Maintenance/HttpUpgrade/Progress", HL_STRAND_BIND(&action_httpUpgradeProgress, std::placeholders::_1, std::placeholders::_2), SPT_HttpUpgrade));

        vec.push_back(ApiInfo("Maintenance/SystemUpgrade/VersionCheck", HL_STRAND_BIND(&action_VersionCheck, std::placeholders::_1, std::placeholders::_2), SPT_None));
#ifdef _SUPPORT_COMPONENT_UPGRADE_
        vec.push_back(ApiInfo("Maintenance/SystemUpgrade/ComponentVersionCheck", HL_STRAND_BIND(&action_ComponentVersionCheck, std::placeholders::_1, std::placeholders::_2), SPT_None));
#endif
        vec.push_back(ApiInfo("Maintenance/DeveloperMode/Range", HL_STRAND_BIND(&action_rangeDevelopMode, std::placeholders::_1, std::placeholders::_2), SPT_DeveloperMode));
        vec.push_back(ApiInfo("Maintenance/DeveloperMode/Get", HL_STRAND_BIND(&action_getDevelopMode, std::placeholders::_1, std::placeholders::_2), SPT_DeveloperMode));
        vec.push_back(ApiInfo("Maintenance/DeveloperMode/Set", HL_STRAND_BIND(&action_setDevelopMode, std::placeholders::_1, std::placeholders::_2), SPT_DeveloperMode));

#ifdef __RS_DOME__
        vec.push_back(ApiInfo("Maintenance/DefoggingFan/Range", HL_STRAND_BIND(&action_rangeDefoggingFan, std::placeholders::_1, std::placeholders::_2), SPT_DefoggingFan));
        vec.push_back(ApiInfo("Maintenance/DefoggingFan/Get", HL_STRAND_BIND(&action_getDefoggingFan, std::placeholders::_1, std::placeholders::_2), SPT_DefoggingFan));
        vec.push_back(ApiInfo("Maintenance/DefoggingFan/Set", HL_STRAND_BIND(&action_setDefoggingFan, std::placeholders::_1, std::placeholders::_2), SPT_DefoggingFan));
#endif

        vec.push_back(ApiInfo("Maintenance/SensorDebug/Range", HL_STRAND_BIND(&action_rangeSensorDebug, std::placeholders::_1, std::placeholders::_2), SPT_SensorDebug));
        vec.push_back(ApiInfo("Maintenance/SensorDebug/Get", HL_STRAND_BIND(&action_getSensorDebug, std::placeholders::_1, std::placeholders::_2), SPT_SensorDebug));
        vec.push_back(ApiInfo("Maintenance/SensorDebug/Set", HL_STRAND_BIND(&action_setSensorDebug, std::placeholders::_1, std::placeholders::_2), SPT_SensorDebug));
        /*-----------------PUSH----------------------*/
#if defined(_SUPPORT_RSPUSH_)
        vec.push_back(ApiInfo("Push/GetToken", HL_STRAND_BIND(&action_GetToken, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Push/Query", HL_STRAND_BIND(&action_Query, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Push/Subscribe", HL_STRAND_BIND(&action_Subscribe, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Push/UnSubscribe", HL_STRAND_BIND(&action_Unsubscribe, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Push/QueryDefault", HL_STRAND_BIND(&action_QueryDefault, std::placeholders::_1, std::placeholders::_2), SPT_None));
#endif
        vec.push_back(ApiInfo("PushSubscribe/Get", HL_STRAND_BIND(&action_getPushSubscribe, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("PushSubscribe/Set", HL_STRAND_BIND(&action_setPushSubscribe, std::placeholders::_1, std::placeholders::_2), SPT_None));

        /*----------------ANR----------------------*/
        vec.push_back(ApiInfo("ANRConfig/GetClientMac", HL_STRAND_BIND(&action_GetClientMac, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("ANRConfig/SetANRInfo", HL_STRAND_BIND(&action_SetANRInfo, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("ANRConfig/GetANRTimeInfo", HL_STRAND_BIND(&action_GetANRTimeInfo, std::placeholders::_1, std::placeholders::_2), SPT_None));

        vec.push_back(ApiInfo("AlarmConfig/VoicePrompts/SendData", HL_STRAND_BIND(&action_VoicePromptsSendData, std::placeholders::_1, std::placeholders::_2), SPT_None));

        vec.push_back(ApiInfo("RequestIDR", HL_STRAND_BIND(&action_RequestIDR, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("Maintenance/TransKey/Get", HL_STRAND_BIND(&action_getTransmissionKey, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("StreamConfig/EventStreamState/Set", HL_STRAND_BIND(&action_EventStreamStateSet, std::placeholders::_1, std::placeholders::_2), SPT_None));
        vec.push_back(ApiInfo("DeveloperMode/LogCollection/NowPackUpload", HL_STRAND_BIND(&action_getNowPackUpload, std::placeholders::_1, std::placeholders::_2), SPT_LogCollection));
        vec.push_back(ApiInfo("DeveloperMode/LogCollection/File/Get", HL_STRAND_BIND(&action_getLoguploadfile, std::placeholders::_1, std::placeholders::_2), SPT_LogCollectionfile));

#ifdef _SUPPORT_RS_CLOUD_
        if(ProductCategoryManage::Instance()->IsSupportCloud())
        {
        vec.push_back(ApiInfo("NetworkConfig/CloudService/Range", HL_STRAND_BIND(&action_rangeCloudService, std::placeholders::_1, std::placeholders::_2), SPT_CloudService));
        vec.push_back(ApiInfo("NetworkConfig/CloudService/Get", HL_STRAND_BIND(&action_getCloudService, std::placeholders::_1, std::placeholders::_2), SPT_CloudService));
        vec.push_back(ApiInfo("NetworkConfig/CloudService/Set", HL_STRAND_BIND(&action_setCloudService, std::placeholders::_1, std::placeholders::_2), SPT_CloudService));
        //vec.push_back(ApiInfo("NetworkConfig/CloudService/Check", HL_STRAND_BIND(&action_checkCloudService, std::placeholders::_1, std::placeholders::_2), SPT_CloudService));
        vec.push_back(ApiInfo("NetworkConfig/CloudService/Delete", HL_STRAND_BIND(&action_deleteCloudService, std::placeholders::_1, std::placeholders::_2), SPT_CloudService));
        }
#endif

#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
    	vec.push_back(ApiInfo("ChannelConfig/Panorama/Range", HL_STRAND_BIND(&action_rangePanorama, std::placeholders::_1, std::placeholders::_2), SPT_Panorama));
    	vec.push_back(ApiInfo("ChannelConfig/Panorama/Get", HL_STRAND_BIND(&action_getPanorama, std::placeholders::_1, std::placeholders::_2), SPT_Panorama));
    	vec.push_back(ApiInfo("ChannelConfig/Panorama/Set", HL_STRAND_BIND(&action_setPanorama, std::placeholders::_1, std::placeholders::_2), SPT_Panorama));
#endif

		
#ifdef __PLATFORM_NT9853X__
		if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
		{
			vec.push_back(ApiInfo("Fisheye/HwDecode/Range", HL_STRAND_BIND(&action_rangeFisheyeHwDecode, std::placeholders::_1, std::placeholders::_2), SPT_FisheyeHwDecode));
			vec.push_back(ApiInfo("Fisheye/HwDecode/Get", HL_STRAND_BIND(&action_getFisheyeHwDecode, std::placeholders::_1, std::placeholders::_2), SPT_FisheyeHwDecode));
			vec.push_back(ApiInfo("Fisheye/HwDecode/Set", HL_STRAND_BIND(&action_setFisheyeHwDecode, std::placeholders::_1, std::placeholders::_2), SPT_FisheyeHwDecode));
	
			vec.push_back(ApiInfo("Fisheye/Ptz/Range", HL_STRAND_BIND(&action_rangeFisheyePtz, std::placeholders::_1, std::placeholders::_2), SPT_FisheyePtz));
			vec.push_back(ApiInfo("Fisheye/Ptz/Get", HL_STRAND_BIND(&action_getFisheyePtz, std::placeholders::_1, std::placeholders::_2), SPT_FisheyePtz));
			vec.push_back(ApiInfo("Fisheye/Ptz/Set", HL_STRAND_BIND(&action_setFisheyePtz, std::placeholders::_1, std::placeholders::_2), SPT_FisheyePtz));
		}
#endif
	
#ifdef __PLATFORM_NT9853X__
		if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
		{
			vec.push_back(ApiInfo("PreviewChannel/PreviewCalibration/Range", HL_STRAND_BIND(&action_rangePreviewCalibration, std::placeholders::_1, std::placeholders::_2), SPT_PreviewCalibration));
			vec.push_back(ApiInfo("PreviewChannel/PreviewCalibration/Get", HL_STRAND_BIND(&action_getPreviewCalibration, std::placeholders::_1, std::placeholders::_2), SPT_PreviewCalibration));
			vec.push_back(ApiInfo("PreviewChannel/PreviewCalibration/Set", HL_STRAND_BIND(&action_setPreviewCalibration, std::placeholders::_1, std::placeholders::_2), SPT_PreviewCalibration));
	
			vec.push_back(ApiInfo("PreviewChannel/DoorControlStatus/Range", HL_STRAND_BIND(&action_rangeDoorControlStatus, std::placeholders::_1, std::placeholders::_2), SPT_DoorControlStatus));
			vec.push_back(ApiInfo("PreviewChannel/DoorControlStatus/Set", HL_STRAND_BIND(&action_setDoorControlStatus, std::placeholders::_1, std::placeholders::_2), SPT_DoorControlStatus));
	
			vec.push_back(ApiInfo("AccessControl/AuthenticationSettings/Range", HL_STRAND_BIND(&action_rangeAuthenticationSettings, std::placeholders::_1, std::placeholders::_2), SPT_AuthenticationSettings));
			vec.push_back(ApiInfo("AccessControl/AuthenticationSettings/Get", HL_STRAND_BIND(&action_getAuthenticationSettings, std::placeholders::_1, std::placeholders::_2), SPT_AuthenticationSettings));
			vec.push_back(ApiInfo("AccessControl/AuthenticationSettings/Set", HL_STRAND_BIND(&action_setAuthenticationSettings, std::placeholders::_1, std::placeholders::_2), SPT_AuthenticationSettings));
	
			vec.push_back(ApiInfo("AccessControl/DoorParameters/Range", HL_STRAND_BIND(&action_rangeDoorParameters, std::placeholders::_1, std::placeholders::_2), SPT_DoorParameters));
			vec.push_back(ApiInfo("AccessControl/DoorParameters/Get", HL_STRAND_BIND(&action_getDoorParameters, std::placeholders::_1, std::placeholders::_2), SPT_DoorParameters));
			vec.push_back(ApiInfo("AccessControl/DoorParameters/Set", HL_STRAND_BIND(&action_setDoorParameters, std::placeholders::_1, std::placeholders::_2), SPT_DoorParameters));
	
			vec.push_back(ApiInfo("AccessControl/RS485/Range", HL_STRAND_BIND(&action_rangeRS485, std::placeholders::_1, std::placeholders::_2), SPT_RS485));
			vec.push_back(ApiInfo("AccessControl/RS485/Get", HL_STRAND_BIND(&action_getRS485, std::placeholders::_1, std::placeholders::_2), SPT_RS485));
			vec.push_back(ApiInfo("AccessControl/RS485/Set", HL_STRAND_BIND(&action_setRS485, std::placeholders::_1, std::placeholders::_2), SPT_RS485));
	
			vec.push_back(ApiInfo("AccessControl/WiegandSettings/Range", HL_STRAND_BIND(&action_rangeWiegandSettings, std::placeholders::_1, std::placeholders::_2), SPT_WiegandSettings));
			vec.push_back(ApiInfo("AccessControl/WiegandSettings/Get", HL_STRAND_BIND(&action_getWiegandSettings, std::placeholders::_1, std::placeholders::_2), SPT_WiegandSettings));
			vec.push_back(ApiInfo("AccessControl/WiegandSettings/Set", HL_STRAND_BIND(&action_setWiegandSettings, std::placeholders::_1, std::placeholders::_2), SPT_WiegandSettings));
	
			vec.push_back(ApiInfo("AccessConfig/UserInformation/Range", HL_STRAND_BIND(&action_rangeUserInformation, std::placeholders::_1, std::placeholders::_2), SPT_AccessUserInfo));
			vec.push_back(ApiInfo("AccessConfig/UserInformation/Get", HL_STRAND_BIND(&action_getUserInformation, std::placeholders::_1, std::placeholders::_2), SPT_AccessUserInfo));
			vec.push_back(ApiInfo("AccessConfig/UserInformation/Set", HL_STRAND_BIND(&action_setUserInformation, std::placeholders::_1, std::placeholders::_2), SPT_AccessUserInfo));
	
			/*-----------------------Card-----------------------------------*/
			vec.push_back(ApiInfo("AccessConfig/CardType/Range", HL_STRAND_BIND(&action_RangeCardType, std::placeholders::_1, std::placeholders::_2), SPT_CartType));
			vec.push_back(ApiInfo("AccessConfig/CardType/Get", HL_STRAND_BIND(&action_GetCardType, std::placeholders::_1, std::placeholders::_2), SPT_CartType));
			vec.push_back(ApiInfo("AccessConfig/CardType/Set", HL_STRAND_BIND(&action_SetCardType, std::placeholders::_1, std::placeholders::_2), SPT_CartType));
	
			vec.push_back(ApiInfo("AccessConfig/CardSetting/Range", HL_STRAND_BIND(&action_RangeCardSetting, std::placeholders::_1, std::placeholders::_2), SPT_CartSetting));
			vec.push_back(ApiInfo("AccessConfig/CardSetting/Get", HL_STRAND_BIND(&action_GetCardSetting, std::placeholders::_1, std::placeholders::_2), SPT_CartSetting));
			vec.push_back(ApiInfo("AccessConfig/CardSetting/Set", HL_STRAND_BIND(&action_SetCardSetting, std::placeholders::_1, std::placeholders::_2), SPT_CartSetting));
		}
#endif	     
	}


    static std::map<std::string, action_ptr> gActionsList;
    static std::map<std::string, web::register_api_handle_type> gSActionsList;
    action_ptr cloudFindUrlPtr(const std::string& url, bool &bFind)
    {
        std::map<std::string, action_ptr>::iterator iter = gActionsList.find(url);
        if (iter != gActionsList.end() && iter->second)
        {
            bFind = true;
            return iter->second;
        }

        bFind = false;
        return NULL;
	}

    web::register_api_handle_type cloudFindUrlHandle(const std::string& url, bool &bFind)
    {
        std::map<std::string, web::register_api_handle_type>::iterator iter = gSActionsList.find(url);
        if (iter != gSActionsList.end())
        {
            bFind = true;
            return iter->second;
        }

        bFind = false;
        return web::register_api_handle_type();
    }
    void registerApiAction(const std::string& strUrl, action_ptr act)
    {
        gActionsList.insert(std::map<std::string, action_ptr>::value_type(strUrl, act));
    }

    void registerApiAction(const std::string& strUrl, web::register_api_handle_type handle)
    {
        gSActionsList.insert(std::map<std::string, web::register_api_handle_type>::value_type(strUrl, handle));
    }
 
    void action_EventStreamStateSet(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
        ApiNode<bool> ndEventStreamState("EventStreamState");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        
        int s32Chn = 0, nValue = 0;
        bool hasChn = false;
        if (rep.FindMember(ndChannel, s32Chn))
        {
            hasChn = true;
        }
        
        if (rep.FindMember(ndEventStreamState, nValue) && pIpcJParmManage().getFuncSwitch()->AlarmStreamEnable == RS_TRUE)
        {
            unsigned int u32ChnParamBit = 0;
            IpcSysJsonPara::MainStreamParam_t stAlarmStream[MAX_CHN_NUM];
            IpcSysJsonPara::MainStreamParam_t stMainStreamParam[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream);
            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                if(hasChn)
                {
					if(ch == s32Chn)
                    	SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }
                else
                    SET_BIT_UNINT(&u32ChnParamBit, ch);
            }

            bool is_needHandle = false;
			if(	stMainStreamParam[s32Chn].VideoType != stAlarmStream[s32Chn].VideoType || stMainStreamParam[s32Chn].BitrateType != stAlarmStream[s32Chn].BitrateType ||\
				stMainStreamParam[s32Chn].BitrateMode != stAlarmStream[s32Chn].BitrateMode || stMainStreamParam[s32Chn].Fps != stAlarmStream[s32Chn].Fps ||\
				stMainStreamParam[s32Chn].CustomBitrate != stAlarmStream[s32Chn].CustomBitrate || stMainStreamParam[s32Chn].Bitrate != stAlarmStream[s32Chn].Bitrate ||\
				stMainStreamParam[s32Chn].Resolution != stAlarmStream[s32Chn].Resolution || stMainStreamParam[s32Chn].VideoQuality != stAlarmStream[s32Chn].VideoQuality ||\
				stMainStreamParam[s32Chn].IFrameInterval != stAlarmStream[s32Chn].IFrameInterval || stMainStreamParam[s32Chn].AudioSwitch != stAlarmStream[s32Chn].AudioSwitch ||\
				stMainStreamParam[s32Chn].Audiotype != stAlarmStream[s32Chn].Audiotype || stMainStreamParam[s32Chn].ProfileLevel != stAlarmStream[s32Chn].ProfileLevel ||\
				stMainStreamParam[s32Chn].UseVideoTypePlus != stAlarmStream[s32Chn].UseVideoTypePlus)
			{
				is_needHandle = true;
			}
			
            if (nValue == 1 && is_needHandle)
            {
                MediaManage::Instance()->SetAlarmStreamState(true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam, stAlarmStream, u32ChnParamBit);
            }
            else if(nValue == 0 && is_needHandle)
            {
                MediaManage::Instance()->SetAlarmStreamState(false);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stAlarmStream, stMainStreamParam, u32ChnParamBit);
            }
        }
        else
        {
            rep.SetRespond(0);
        }
    }

    void apiVoicePromptsSendData(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        hl::json::document in;
        in.CopyFrom(v, in.GetAllocator());
        if (!in.IsObject() || !in.HasMember("data"))
        {
            CDEBUG(DBG_COLOR_RED, "Invaild data");
            return rep.SetRespond(0, "The request data error!", "param_error", 400);
        }

        if (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser())
        {
            CDEBUG(DBG_COLOR_RED, "Dual talk working");
            return rep.SetRespond(1);
        }

        if (Upgrade::Instance()->IsUpgrading())
        {
            CDEBUG(DBG_COLOR_RED, "Device is upgrading");
            sleep(1);
            return rep.SetRespond(1);
        }

        
        if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag &&
            !CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, LightSiren_Manager::LSM_MAX))
        {
            CDEBUG(DBG_COLOR_RED, "Siren is working");
            return rep.SetRespond(1);
        }

        hl::json::Value &datavl = in["data"];

        unsigned char u8Volume = 10; 
        if (datavl.HasMember("ipc_volume") && datavl["ipc_volume"].IsInt())
        {
            u8Volume = datavl["ipc_volume"].GetInt();
        }

        SharedCArray VoiceData;
        if (datavl.HasMember("voice"))
        {
            if (datavl["voice"].IsArray())
            {
                VoiceData.resize(datavl["voice"].Size());

                for (int i = 0; i < datavl["voice"].Size(); i++)
                {
                    VoiceData[i] = datavl["voice"][i].GetInt();
                }
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "voice is not array");
                return rep.SetRespond(0, "The request data error!", "param_error", 400);
            }
        }
        else if (datavl.HasMember("base64_voice") && datavl["base64_voice"].IsString())
        {
            AiTools::base64Decode(VoiceData, datavl["base64_voice"].GetString(), datavl["base64_voice"].GetStringLength());
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Not found voice data");
            return rep.SetRespond(0, "The request data error!", "param_error", 400);
        }

        MediaManage::Instance()->PlayVoicePrompts(VoiceData.data(), VoiceData.size(), u8Volume * 10);

        ApiRangeNode<int> ndNeedDelayTime("need_delay_time", 0, 100*1000);
        unsigned long long u64PacketMsec = 0;
        SdkCp::GetAudioPlayPacketNumAndTime(NULL, &u64PacketMsec);
        rep.AddMember(ndNeedDelayTime, u64PacketMsec);

        ApiRangeNode<int> ndDecRet("decode_result", 0, 5);
        rep.AddMember(ndDecRet, 0);

        rep.SetRespond(1);
    }

    void action_VoicePromptsSendData(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        HTTP_API_CALL_DBG
        postWebEvent(info, handle, ACTION_SET, AST_VoicePrompts);
    }

    void initApi()
    {
        MainThread::Instance();
        ApiSessionManage::instanc();
        std::set<std::string>& WLapiSet = hl::http::server::__detail::whitelist();
        for(int e = white_list::WL_LOGIN_RANGE_E; e <= white_list::WL_ACCOUNTRULE_GET_E;e ++)
        { 	
			WLapiSet.insert(getNormalWhitelistApi((white_list::WLapi_Normal_E)e));	
        } 
    #ifdef _SUPPORT_NETWORK_WIFI_56X_
        for(int a = white_list::WL_APNETWORK_TRANSKEY_GET_E; a < white_list::WL_MAX_MARKET_E; a++)
        {
			WLapiSet.insert(getMarketWhitelistApi((white_list::WLapi_Market_E)a));
        }
    #endif

        web::register_api_param param00("/action/accesstoken", false, 10 * 1024, true /*false*/, true);
        param00.auth_type = param00.e_all;
        web::register_api(param00, HL_STRAND_BIND(&action_setCloudAccesstoken, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param param1("/API/Login/Range", false, 100 * 1024, false, true);
        web::register_api(param1, HL_STRAND_BIND(&action_rangeLogin, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/Login/Range", HL_STRAND_BIND(&action_rangeLogin,std::placeholders::_1, std::placeholders::_2));

        web::register_api_param param2("/API/FirstLogin/Password/Set", false, 1024, false, true);
        web::register_api(param2, HL_STRAND_BIND(&action_setPassword, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param param3("/API/Login/CertFile/Token", false, 1024, true, true);
        web::register_api(param3, HL_STRAND_BIND(&action_getCertFileToken, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param param4("/API/Login/CertFile/Get", false, 10 * 1024, true, true);
        web::register_api(param4, HL_STRAND_BIND(&action_getCertFile, std::placeholders::_1, std::placeholders::_2));

        web::register_api_param para_key("/API/Login/TransKey/Get", false, 1000 * 1024, false, true);
        web::register_api(para_key, HL_STRAND_BIND(&action_getLoginTransKey, std::placeholders::_1, std::placeholders::_2));
        registerApiAction("/API/Login/TransKey/Get", HL_STRAND_BIND(&action_getLoginTransKey, std::placeholders::_1, std::placeholders::_2));

		web::register_api_param blockDetect("/API/BlockDetect", false, 100 * 1024, false, true);
        web::register_api(blockDetect, HL_STRAND_BIND(&action_blockDetect, std::placeholders::_1, std::placeholders::_2));

		#if 0 
		web::register_api_param blockDetectTest("/API/BlockDetect/test", false, 100 * 1024, true, true);
		blockDetectTest.auth_type = blockDetectTest.e_all;
        web::register_api(blockDetectTest, HL_STRAND_BIND(&action_blockDetectTest, std::placeholders::_1, std::placeholders::_2));
		#endif

#ifdef _SUPPORT_RS_CLOUD_
        if(ProductCategoryManage::Instance()->IsSupportCloud())
        {
        web::register_api_param para_NetworkCfgGet("/API/Cloud/NetworkCfg/TransKey/Get", false, 1000 * 1024, false, true);
        web::register_api(para_NetworkCfgGet, HL_STRAND_BIND(&action_getCloudTransKey, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param para_NetworkCfgSet("/API/Cloud/NetworkCfg/NetParam/Set", false, 1024, false, true);
        web::register_api(para_NetworkCfgSet, HL_STRAND_BIND(&action_setCloudNetworkparam, std::placeholders::_1, std::placeholders::_2));
        }
#endif

        api_heartbeat::instance().register_();
        // web::register_api(param5, HL_STRAND_BIND(&action_setLogin, std::placeholders::_1, std::placeholders::_2));
        web::http_download &phttpdownload = web::http_download::instance();
        web::register_api_param paramDownloadToken(DEVELOP_DOWNLOAD_TOKEN, false, 10 * 1024, true, true);
        phttpdownload.register_api(paramDownloadToken, HL_STRAND_BIND(&action_FullLog_Download_Token, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param paramDownload(DEVELOP_DOWNLOAD, false, 10 * 1024, true, true);
        phttpdownload.register_api(paramDownload, HL_STRAND_BIND(&action_FullLog_Download, std::placeholders::_1, std::placeholders::_2));


        std::vector<ApiInfo> vec;
        initApiBindInfo(vec);
        for (RS_U32 i = 0; i != vec.size(); ++i)
        {
            const char *ptr = vec[i].url.c_str();
            web::register_api_param param5(ptr, false, 1000 * 1024, true, true);
            web::register_api(param5, vec[i].handle);

            registerApiAction(vec[i].url, vec[i].handle);   
        }
		
#ifdef _SUPPORT_RS_CLOUD_
		web::register_api_param paramCloudService_check("/API/NetworkConfig/CloudService/Check", false, 1000 * 1024, true, true, false);
		//paramCloudService_check.auth_type = paramCloudService_check.e_all;
		web::register_api(paramCloudService_check, HL_STRAND_BIND(&action_checkCloudService, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/NetworkConfig/CloudService/Check", HL_STRAND_BIND(&action_checkCloudService, std::placeholders::_1, std::placeholders::_2));
#endif

        web::register_api_param paramSystemInfo("/API/SystemInfo/Base/Get", false, 1000 * 1024, true, true);
        paramSystemInfo.auth_type = paramSystemInfo.e_all;
        web::register_api(paramSystemInfo, HL_STRAND_BIND(&action_getSysBaseInfo, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/SystemInfo/Base/Get", HL_STRAND_BIND(&action_getSysBaseInfo, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param paramLog("/API/Maintenance/Log/Search", false, 1000 * 1024, true, true);
        paramLog.auth_type = paramLog.e_all;
        web::register_api(paramLog, HL_STRAND_BIND(&action_getLog, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/Maintenance/Log/Search", HL_STRAND_BIND(&action_getLog, std::placeholders::_1, std::placeholders::_2));

#if defined(_SUPPORT_COLLECTVOICE_)
        {
            web::register_api_param paramVoiceTest_range("/API/AlarmConfig/VoiceTest/Range", false, 100 * 1024, true, true);
            paramVoiceTest_range.auth_type = paramVoiceTest_range.e_all;
            web::register_api(paramVoiceTest_range, HL_STRAND_BIND(&action_rangeVoiceTestConfig, std::placeholders::_1, std::placeholders::_2));

            web::register_api_param paramVoiceTest_get("/API/AlarmConfig/VoiceTest/Get", false, 100 * 1024, true, true);
            paramVoiceTest_get.auth_type = paramVoiceTest_get.e_all;
            web::register_api(paramVoiceTest_get, HL_STRAND_BIND(&action_getVoiceTestConfig, std::placeholders::_1, std::placeholders::_2));

            web::register_api_param paramVoiceTest_set("/API/AlarmConfig/VoiceTest/Set", false, 100 * 1024, true, true);
            paramVoiceTest_set.auth_type = paramVoiceTest_set.e_all;
            web::register_api(paramVoiceTest_set, HL_STRAND_BIND(&action_setVoiceTestConfig, std::placeholders::_1, std::placeholders::_2));

            web::register_api_param paramVoiceTest_Import("/API/AlarmConfig/VoiceTest/Import", false, 10 * 1024 * 1024, true, true);
            paramVoiceTest_Import.auth_type = paramVoiceTest_Import.e_all;
            web::register_api(paramVoiceTest_Import, HL_STRAND_BIND(&action_importVoiceTestFileConfig, std::placeholders::_1, std::placeholders::_2));

            web::register_api_param paramVoiceTest_Export("/API/AlarmConfig/VoiceTest/Export", false, 1024 * 1024, true, true);
            paramVoiceTest_Export.auth_type = paramVoiceTest_Export.e_all;
            web::register_api(paramVoiceTest_Export, HL_STRAND_BIND(&action_exportVoiceTestFileConfig, std::placeholders::_1, std::placeholders::_2));

            web::register_api_param paramVoiceTest_Play("/API/AlarmConfig/VoiceTest/Play", false, 100 * 1024, true, true);
            paramVoiceTest_Play.auth_type = paramVoiceTest_Play.e_all;
            web::register_api(paramVoiceTest_Play, HL_STRAND_BIND(&action_playVoiceTestFileConfig, std::placeholders::_1, std::placeholders::_2));

            web::register_api_param paramVoiceTest_Delete("/API/AlarmConfig/VoiceTest/Delete", false, 100 * 1024, true, true);
            paramVoiceTest_Delete.auth_type = paramVoiceTest_Delete.e_all;
            web::register_api(paramVoiceTest_Delete, HL_STRAND_BIND(&action_deleteVoiceTestFileConfig, std::placeholders::_1, std::placeholders::_2));

            web::register_api_param paramVoiceTest_check("/API/AlarmConfig/VoiceTest/Check", false, 100 * 1024, true, true);
            paramVoiceTest_check.auth_type = paramVoiceTest_check.e_all;
            web::register_api(paramVoiceTest_check, HL_STRAND_BIND(&action_checkVoiceTestFileConfig, std::placeholders::_1, std::placeholders::_2));

            web::register_api_param paramVoiceTest_Collect("/API/AlarmConfig/VoiceTest/Collect", false, 100 * 1024, true, true);
            paramVoiceTest_Collect.auth_type = paramVoiceTest_Collect.e_all;
            web::register_api(paramVoiceTest_Collect, HL_STRAND_BIND(&action_collectVoiceTestFileConfig, std::placeholders::_1, std::placeholders::_2));
        }
#endif

#ifdef _SUPPORT_DDNS_
        vec.push_back(ApiInfo("NetworkConfig/DDNS/Test", HL_STRAND_BIND(&action_testDDNSConfig, std::placeholders::_1, std::placeholders::_2), SPT_DDNS));
        web::register_api_param paramDdns(vec.rbegin()->url.c_str(), false, 100 * 1024, true, true);
        paramDdns.timeout = 60 * 3;
        web::register_api(paramDdns, vec.rbegin()->handle);
		registerApiAction("NetworkConfig/DDNS/Test", HL_STRAND_BIND(&action_testDDNSConfig, std::placeholders::_1, std::placeholders::_2));
#endif
        web::register_api_param param6("/API/Maintenance/SystemUpgrade/Token", false, UPGRADE_HEAD_SIZE * 4 + 1024, true, true);
        web::register_api(param6, HL_STRAND_BIND(&action_SystemUpgradeToken, std::placeholders::_1, std::placeholders::_2));
#ifdef _SUPPORT_COMPONENT_UPGRADE_
        web::register_api_param param7("/API/Maintenance/SystemUpgrade/ComponentToken", false, 10 * 1024, true, true);
        web::register_api(param7, HL_STRAND_BIND(&action_SystemUpgradeComponentToken, std::placeholders::_1, std::placeholders::_2));
#endif
		web::register_api_param param_breakPoint("/API/Maintenance/SystemUpgrade/GetBreakpoint", false, UPGRADE_HEAD_SIZE * 4 + 1024, true, true);
		web::register_api(param_breakPoint, HL_STRAND_BIND(&action_getSystemUpgradeBreakpoint,std::placeholders::_1, std::placeholders::_2));
        web::http_upgrade::instance().register_api();

        web::register_api_param param8("/API/Event/Check", false, 10 * 1024, true, true, false);
        web::register_api(param8, HL_STRAND_BIND(&action_alarmReport, std::placeholders::_1, std::placeholders::_2));

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportAiInt())
        {
            web::register_api_param param9("/API/AI/processAlarm/Get", false, 1000 * 1024, true, true, false);
            web::register_api(param9, HL_STRAND_BIND(&action_AI_processAlarm, std::placeholders::_1, std::placeholders::_2));

#if defined(_SUPPORT_BEIJING_SMART_)
            web::register_api_param param_bjjy("/API/AI/Alarm/Get", false, 1000 * 1024, true, true);
            param_bjjy.auth_type = param_bjjy.e_all;
            web::register_api(param_bjjy, HL_STRAND_BIND(&action_AI_Bjjy_processAlarm, std::placeholders::_1, std::placeholders::_2));
#endif
        }
#endif

        /**************************For factory settings************************/
        web::register_api_param param10("/API/Maintenance/Factory/Get", false, 20 * 1024, true, true);
        param10.auth_type = param10.e_all;
        web::register_api(param10, HL_STRAND_BIND(&action_getFactoryConfig, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param param11("/API/Maintenance/Factory/Set", false, 30 * 1024, true, true);
        param11.auth_type = param11.e_all;
        web::register_api(param11, HL_STRAND_BIND(&action_setFactoryConfig, std::placeholders::_1, std::placeholders::_2));
        /**********************************************************************/

#ifdef _SUPPORT_THERMAL_
         
        web::register_api_param paramCalGet("/API/ThermalCalibration/Get", false, 10 * 1024, true, true);
        paramCalGet.auth_type = paramCalGet.e_all;
        web::register_api(paramCalGet, HL_STRAND_BIND(&action_ThermalCalibration, std::placeholders::_1, std::placeholders::_2, ACTION_GET));
        web::register_api_param paramCalSet("/API/ThermalCalibration/Set", false, 10 * 1024, true, true);
        paramCalSet.auth_type = paramCalSet.e_all;
        web::register_api(paramCalSet, HL_STRAND_BIND(&action_ThermalCalibration, std::placeholders::_1, std::placeholders::_2, ACTION_SET));

         
#ifdef __PLATFORM_MTK_SSC379G__
        web::register_api_param paramCfgFileGet("/API/ThermalCfgFile/Get", false, 10 * 1024, true, true);
        paramCfgFileGet.auth_type = paramCfgFileGet.e_all;
        web::register_api(paramCfgFileGet, HL_STRAND_BIND(&action_getThermalCfgFile, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param paramCfgFileSet("/API/ThermalCfgFile/Set", false, 1024 * 1024, true, true);
        paramCfgFileSet.auth_type = paramCfgFileSet.e_all;
        web::register_api(paramCfgFileSet, HL_STRAND_BIND(&action_setThermalCfgFile, std::placeholders::_1, std::placeholders::_2));
#endif
#endif

        web::register_api_param param12("/API/OnvifSnapshot/Get", false, 10 * 1024, true, true);
        param12.is_post = false;
        param12.auth_type = param12.e_all;
        web::register_api(param12, HL_STRAND_BIND(&action_getOnvifSnapshot, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/OnvifSnapshot/Get", HL_STRAND_BIND(&action_getOnvifSnapshot, std::placeholders::_1, std::placeholders::_2));

        web::register_api_param param_screenshots("/API/screenshots/Get", false, 10 * 1024, true, true);
        param_screenshots.auth_type = param_screenshots.e_all;
        web::register_api(param_screenshots, HL_STRAND_BIND(&action_getScreenSnapshot, std::placeholders::_1, std::placeholders::_2));

        web::register_api_param param_ptz("/API/PreviewChannel/PTZ/Control/Progress", false, 10 * 1024, true, true, false);
        web::register_api(param_ptz, HL_STRAND_BIND(&action_getPtzControlProgress, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/PreviewChannel/PTZ/Control/Progress", HL_STRAND_BIND(&action_getPtzControlProgress, std::placeholders::_1, std::placeholders::_2));

        web::register_api_param param13("/API/RecoverPassword/Range", false, 1024, true, true);
        web::register_api(param13, HL_STRAND_BIND(&action_rangeRecoverPasswordConfig, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/RecoverPassword/Range", HL_STRAND_BIND(&action_rangeRecoverPasswordConfig, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param param14("/API/RecoverPassword/Get", false, 1024, true, true);
        web::register_api(param14, HL_STRAND_BIND(&action_getRecoverPasswordConfig, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/RecoverPassword/Get", HL_STRAND_BIND(&action_getRecoverPasswordConfig, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param param15("/API/RecoverPassword/Set", false, 1024, true, true);
        web::register_api(param15, HL_STRAND_BIND(&action_setRecoverPasswordConfig, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/RecoverPassword/Set", HL_STRAND_BIND(&action_setRecoverPasswordConfig, std::placeholders::_1, std::placeholders::_2));

        web::register_api_param param16("/API/RecoverPassword/Authorization/Range", false, 1024, false, true);
        web::register_api(param16, HL_STRAND_BIND(&action_rangeAuthorization, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/RecoverPassword/Authorization/Range", HL_STRAND_BIND(&action_rangeAuthorization, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param param17("/API/RecoverPassword/Authorization/Get", false, 1024, false, true);
        web::register_api(param17, HL_STRAND_BIND(&action_getAuthorization, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/RecoverPassword/Authorization/Get", HL_STRAND_BIND(&action_getAuthorization, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param param18("/API/RecoverPassword/Authorization/Set", false, 1024, false, true);
        web::register_api(param18, HL_STRAND_BIND(&action_verifyAuthorization, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/RecoverPassword/Authorization/Set", HL_STRAND_BIND(&action_verifyAuthorization, std::placeholders::_1, std::placeholders::_2));

        web::register_api_param param19("/API/RecoverPassword/Certificate/Export", false, 1024, true, true);
        web::register_api(param19, HL_STRAND_BIND(&action_exportCertificate, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/RecoverPassword/Certificate/Export", HL_STRAND_BIND(&action_exportCertificate, std::placeholders::_1, std::placeholders::_2));

		if(pIpcJParmManage().getFuncSwitch()->SupportEmail)
		{
	        web::register_api_param param20("/API/RecoverPassword/Email/Send", false, 1024, false, true);
	        web::register_api(param20, HL_STRAND_BIND(&action_sendRecoverPasswordEmail, std::placeholders::_1, std::placeholders::_2));
			registerApiAction("/API/RecoverPassword/Email/Send", HL_STRAND_BIND(&action_sendRecoverPasswordEmail, std::placeholders::_1, std::placeholders::_2));
		}

        web::register_api_param param_rsp2p_log_token("/API/RSP2PLog/Token", false, 1024, true, true);
        web::register_api(param_rsp2p_log_token, HL_STRAND_BIND(&action_getRSP2PLogToken, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param param_rsp2p_log_get("/API/RSP2PLog/Get", false, 10 * 1024, true, true);
        web::register_api(param_rsp2p_log_get, HL_STRAND_BIND(&action_getRSP2PLog, std::placeholders::_1, std::placeholders::_2));
        web::register_api_param param_accout_rule("/API/AccountRules/Get", false, 10 * 1024, false, false);
        web::register_api(param_accout_rule, HL_STRAND_BIND(&action_AccountRules, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/AccountRules/Get", HL_STRAND_BIND(&action_AccountRules, std::placeholders::_1, std::placeholders::_2));

#ifdef _SUPPORT_NETWORK_WIFI_
        web::register_api_param param_setwifi2sta("/API/APNetworkCfg/WifiStaParam/Set", false, 10 * 1024, false, false);
        web::register_api(param_setwifi2sta, HL_STRAND_BIND(&action_setWifiStaparam, std::placeholders::_1, std::placeholders::_2));
		registerApiAction("/API/APNetworkCfg/WifiStaParam/Set", HL_STRAND_BIND(&action_setWifiStaparam, std::placeholders::_1, std::placeholders::_2));
#endif

#ifdef _SUPPORT_NETWORK_WIFI_56X_        
        /* Url:/API/TransKey/Get */
        {
            web::register_api_param ParamGet("/API/APNetworkCfg/TransKey/Get", false, 20*1024, false, true);
            ParamGet.auth_type = ParamGet.e_all;
		    web::register_api(ParamGet, HL_STRAND_BIND(&AppApi_TransKey, std::placeholders::_1, std::placeholders::_2, ACTION_GET));
        }
        /* Url:/API/APNetworkCfg/WifiStaParam */
        {
            web::register_api_param ParamSet("/API/APNetworkCfg/WifiStaParam/Set", false, 20*1024, false, true);
            ParamSet.auth_type = ParamSet.e_all;
            web::register_api(ParamSet, HL_STRAND_BIND(&AppApi_WifiStaParam, std::placeholders::_1, std::placeholders::_2, ACTION_SET));
        }
        /* Url:/API/APNetworkCfg/DateTime */
        {
            web::register_api_param ParamSet("/API/APNetworkCfg/DateTime/Set", false, 20*1024, false, true);
            ParamSet.auth_type = ParamSet.e_all;
            web::register_api(ParamSet, HL_STRAND_BIND(&AppApi_DateTime, std::placeholders::_1, std::placeholders::_2, ACTION_SET));
        }
        /* Url:/API/APNetworkCfg/DeviceInfo */
        {
            web::register_api_param ParamSet("/API/APNetworkCfg/DeviceInfo/Get", false, 20*1024, false, true);
            ParamSet.auth_type = ParamSet.e_all;
            web::register_api(ParamSet, HL_STRAND_BIND(&AppApi_DeviceInfo, std::placeholders::_1, std::placeholders::_2, ACTION_GET));
        }

		 /* Url:/API/APNetworkCfg/rxcamviewWifi/Set */
        {
            web::register_api_param ParamSet("/API/APNetworkCfg/rxcamviewWifi/Set", false, 20*1024, false, true);
            ParamSet.auth_type = ParamSet.e_all;
            web::register_api(ParamSet, HL_STRAND_BIND(&AppApi_rxcamviewWifi, std::placeholders::_1, std::placeholders::_2, ACTION_SET));
        }
#endif

#ifdef _SUPPORT_INT_V3_
        web::register_api_param param_ai_mutex("/API/AIMutexRelation/Get", false, 10 * 1024, true, true);
        param_ai_mutex.auth_type = param_ai_mutex.e_all;
        web::register_api(param_ai_mutex, HL_STRAND_BIND(&action_getAIMutexRelation, std::placeholders::_1, std::placeholders::_2));
#endif

        web::register_api_param param_mutex_relation("/API/MutexRelation/Get", false, 10 * 1024, true, true);
        param_mutex_relation.auth_type = param_mutex_relation.e_all;
        web::register_api(param_mutex_relation, HL_STRAND_BIND(&action_getMutexRelation, std::placeholders::_1, std::placeholders::_2));
#ifndef _SUPPOR_CERTIFICATIONS_
        web::register_api_param param_authorization_set("/API/Authorization/Set", false, 1024, true, true); // telnet
        param_authorization_set.auth_type = param_authorization_set.e_all;
        web::register_api(param_authorization_set, HL_STRAND_BIND(&action_AuthorizationConfig, std::placeholders::_1, std::placeholders::_2));
#endif
#ifdef __RS_DOME__
        web::register_api_param param_ptzlockfocus_set("/API/PTZLockFocus/Set", false, 1024, true, true); // PTZLockFocus
        param_ptzlockfocus_set.auth_type = param_ptzlockfocus_set.e_all;
        web::register_api(param_ptzlockfocus_set, HL_STRAND_BIND(&action_PTZLockFocusConfig, std::placeholders::_1, std::placeholders::_2));
#endif
		TimerPool::startTimer(30*1000, printCurApiCallMap);
    }

    bool handleWebEvent(const hl::json::shared_value v, const web::reply_handle_type &handle,
                        const string user_name, const string remoteip, mini_http::ACTION_TYPE type,
                        mini_http::API_SETTING_TYPE_E pgType, const string sid, bool chkFrequecy = true, bool isPassThrough = false)
    {
        ApiSetTaskQueue::MsgTask tmpMsgTask;

        tmpMsgTask.sV = v;
        tmpMsgTask.taskHandle = handle;
        tmpMsgTask.user_name = user_name;
        tmpMsgTask.remoteip = remoteip;
        tmpMsgTask.type = type;
        tmpMsgTask.sid = sid;
        tmpMsgTask.pgType = pgType;
        tmpMsgTask.chkFrequecy = chkFrequecy;
        tmpMsgTask.isPassThrough = isPassThrough;

        ApiSetTaskQueue::HandleTask(&tmpMsgTask);
        return true;
    }

    bool procWebEvent(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle,
                      ACTION_TYPE type, API_SETTING_TYPE_E pgType, bool chkFrequecy)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return false;
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;

        return handleWebEvent(*v, handle, user_name, remoteip, type, pgType, sid, chkFrequecy);
    }

    bool postWebEvent(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle,
                      ACTION_TYPE type, API_SETTING_TYPE_E pgType, bool chkFrequecy)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return false;
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;
        bool isPassThrough =  (info->plat == web::api_req_info::cloud)? true : false;

        if (ACTION_SET == type)
        {
            pSessionManage()->pushAPITaskList(*v, handle, user_name, remoteip, type, pgType, sid, chkFrequecy);
        }
        else
        {
            handleWebEvent(*v, handle, user_name, remoteip, type, pgType, sid, chkFrequecy);
        }

        return true;
    }

    bool truepostWebEvent(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle,
                          ACTION_TYPE type, API_SETTING_TYPE_E pgType, bool chkFrequecy)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return false;
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;

        pSessionManage()->pushAPITaskList(*v, handle, user_name, remoteip, type, pgType, sid, chkFrequecy);
        return true;
    }

    bool authentication(AutoReply &rep, int index, const char *password, int userId, string remoteip)
    {

        #ifdef _SUPPORT_RS_CLOUD_
        if(ProductCategoryManage::Instance()->IsSupportCloud())
        {
	        if (CLOUD_USER_INDEX == userId) 
	        {
	            userId = 0;
	        }
        }
        #endif

		if(remoteip == "CVMS_Lite") 
		{
			return true;
		}

        bool authR = RSKeyAgreenment::instance()->auth(index, password, userId); 
        int result = user_auth::authentication(userId, remoteip, authR);
        if (result > 0)
        {
            ApiRangeNode<int> ndRemainTime("remain_locked_time", 0, 0x7FFFFFFF);
            rep.AddMember(ndRemainTime, result);
            rep.SetRespond(0, "The number of user authentication has exceeded the limit!", "current_pwd_error_ntime");
            return false;
        }
        else if (result == -1)
        {
            rep.SetRespond(0, "Current password error!", "current_pwd_error");
            return false;
        }

        return true;
    }

    bool authenticationConsumer(AutoReply &rep, const bool &authResult, const int &user_id, const string &ip)
    {
        int result = user_auth::authentication(user_id, ip, authResult);
        if (result > 0)
        {
            ApiRangeNode<int> ndRemainTime("remain_locked_time", 0, 0x7FFFFFFF);
            rep.AddMember(ndRemainTime, result);
            rep.SetRespond(0, "The number of user authentication has exceeded the limit!", "current_pwd_error_ntime");
            return false;
        }
        else if (result == -1)
        {
            rep.SetRespond(0, "Current password error!", "current_pwd_error");
            return false;
        }

        return true;
    }

    void getCustomNameAndLogo(RS_S32 &logo, RS_S32 &custom_str)
    {
        logo = pIpcJParmManage().getFuncSwitch()->IECustomer;
        custom_str = 0;

        custom_str = logo;
        
    }

    void action_rangeLogin(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;

        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        AutoReply rep(*v, handle);
        if (MainThread::Instance()->m_bSystemReboot == RS_TRUE)
        {
            return rep.SetRespond(0, "Device reboot!", "device_reboot");
        }

        string Transfer;
        ApiRangeNode<string> ndDeviceType("device_type", 1, 16);
        ApiRangeNode<string> ndUserName("username", 1, 16);
        ApiRangeNode<string> ndPwd("password", 8, 16);
        ApiNode<bool> ndFirstLoginFlag("first_login_flag");
		ApiRangeNode<string> ndDefaultUserName("default_username", 1, 16);
        ApiNode<bool> ndpwtipsFlag("password_tips"); 
        ApiNode<bool> ndpwenc("password_enc");       
        ApiNode<bool> ndSupportRecoverPassword("support_recover_password");
        ApiNode<bool> ndUseRecoverPassword("use_recover_password");
		ApiNode<bool> ndRecoverPasswordNeedAuth("recover_password_need_authentication"); 
		ApiNode<bool> ndSetRecoverPasswordFlag("set_recover_password_flag");
		ApiNode<bool> ndSetRecoverPasswordEnable("set_recover_password_enable");
        ApiRangeNode<int> ndCustomName("custom_name", 0, 1000);
        ApiRangeNode<int> ndCustomLogo("custom_logo", 0, 1000);
        ApiRangeNode<string> ndSoftwareVersion("site_version", 0, 50);
        ApiNode<bool> ndnopixelCount("no_pixelCount");
        ApiFixedNode<string, 1> ndhttpapiVersion(HTTP_API_VERSION_KEY, list_of(HTTP_API_VERSION_VALUE), false, 0);
        ApiFixedNode<string, 35> ndDefaultLg("default_lang", list_of("CHS")("CHT")("CSY")("DAN")("ENU")("FIN")("FRA")("DEU")("ELL")("HEB")("HUN")("ITA")("JPN")("PLK")("PTG")("RUS")("ESN")("THA")("SLV")("ROM")("BRG")("ARA")("HIN")("VIE")("HOL")("TUR")("POS")("SVE")("KOR")("IND")("PTB")("FLM")("UKA")("SLK"), false, 0);
		ApiRangeNode<string> ndCloudId("cloud_id", 1, 32);
	
        ApiObjectNode ndLangStrs("lang_strs");
        ApiFixedNode<string, 1> ndLang1("CHS", list_of("中文"), false, 0);
        ApiFixedNode<string, 1> ndLang2("CHT", list_of("繁体中文"), false, 0);
        ApiFixedNode<string, 1> ndLang3("CSY", list_of("ČEŠTINA"), false, 0);
        ApiFixedNode<string, 1> ndLang4("DAN", list_of("DANSK"), false, 0);
        ApiFixedNode<string, 1> ndLang5("ENU", list_of("ENGLISH"), false, 0);
        ApiFixedNode<string, 1> ndLang6("FIN", list_of("FINNISH"), false, 0);
        ApiFixedNode<string, 1> ndLang7("FRA", list_of("FRANÇAIS"), false, 0);
        ApiFixedNode<string, 1> ndLang8("DEU", list_of("DEUTSCH"), false, 0);
        ApiFixedNode<string, 1> ndLang9("ELL", list_of("ΕΛΛΗΝΙΚΑ"), false, 0);
        ApiFixedNode<string, 1> ndLang10("HEB", list_of("עברית"), false, 0);
        ApiFixedNode<string, 1> ndLang11("HUN", list_of("MAGYAR"), false, 0);
        ApiFixedNode<string, 1> ndLang12("ITA", list_of("ITALIANO"), false, 0);
        ApiFixedNode<string, 1> ndLang13("JPN", list_of("日 本 語"), false, 0);
        ApiFixedNode<string, 1> ndLang14("PLK", list_of("POLSKI"), false, 0);
        ApiFixedNode<string, 1> ndLang15("PTG", list_of("PORTUGUÊS"), false, 0);
        ApiFixedNode<string, 1> ndLang16("RUS", list_of("РУССКИЙ"), false, 0);
        ApiFixedNode<string, 1> ndLang17("ESN", list_of("ESPAÑOL"), false, 0);
        ApiFixedNode<string, 1> ndLang18("THA", list_of("ไ ท ย"), false, 0);
        ApiFixedNode<string, 1> ndLang19("SLV", list_of("SLOVENIA"), false, 0);
        ApiFixedNode<string, 1> ndLang20("ROM", list_of("ROMANIAN"), false, 0);
        ApiFixedNode<string, 1> ndLang21("BRG", list_of("BULGARIAN"), false, 0);
        ApiFixedNode<string, 1> ndLang22("ARA", list_of("ARABIC"), false, 0);
        ApiFixedNode<string, 1> ndLang23("HIN", list_of("HINDI"), false, 0);
        ApiFixedNode<string, 1> ndLang24("VIE", list_of("VIETNAM"), false, 0);
        ApiFixedNode<string, 1> ndLang25("HOL", list_of("HOLLAND"), false, 0);
        ApiFixedNode<string, 1> ndLang26("TUR", list_of("TURKEY"), false, 0);
        ApiFixedNode<string, 1> ndLang27("POS", list_of("PERSIAN"), false, 0);
        ApiFixedNode<string, 1> ndLang28("SVE", list_of("SVENSKA"), false, 0);
        ApiFixedNode<string, 1> ndLang29("KOR", list_of("KOREAN"), false, 0);
        ApiFixedNode<string, 1> ndLang30("IND", list_of("INDONESIAN"), false, 0);
        ApiFixedNode<string, 1> ndLang31("PTB", list_of("PORTUGUESE"), false, 0);
        ApiFixedNode<string, 1> ndLang32("FLM", list_of("FLEMISH"), false, 0);
        ApiFixedNode<string, 1> ndLang33("UKA", list_of("Українська"), false, 0);
        ApiFixedNode<string, 1> ndLang34("SLK", list_of("Slovenčina"), false, 0);
        ApiFixedNode<string, 1> ndLangStrsItem[] = {ndLang1, ndLang2, ndLang3, ndLang4, ndLang5, ndLang6, ndLang7, ndLang8,
                                                    ndLang9, ndLang10, ndLang11, ndLang12, ndLang13, ndLang14, ndLang15,
                                                    ndLang16, ndLang17, ndLang18, ndLang19, ndLang20, ndLang21, ndLang22,
                                                    ndLang23, ndLang24, ndLang25, ndLang26, ndLang27, ndLang28, ndLang29,
                                                    ndLang30, ndLang31, ndLang32, ndLang33, ndLang34};

        Transfer = "IPC";
        rep.AddMember(ndDeviceType, Transfer);
        rep.AddMemberRange(ndUserName);

        
        rep.AddMemberRange(ndPwd);

		const IpcSysJsonPara::UserParam_t* pstUser = NULL;
		GetStructPtrM(pstUser, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
#ifndef _SUPPORT_DEV_AUTOTEST_
        rep.AddMember(ndFirstLoginFlag, pstUser[0].FirstLoginFlag ? true : false);
#else
        rep.AddMember(ndFirstLoginFlag, false);
#endif
		if(0 == pstUser[0].RecoverPasswordFlag)
		{
			Transfer = pstUser[0].UserName;
			rep.AddMember(ndDefaultUserName, Transfer);
		}
		
        
        rep.AddMember(ndpwtipsFlag, true);
        rep.AddMember(ndhttpapiVersion, 0);
        rep.AddMember(ndpwenc, true);

        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        RS_U8 u8UseAnswer = 0;
        RS_U8 u8UseEmail = 0;
        RS_U8 u8UseCertificate = 0;
        RS_U8 u8UseSuperPwd = 0;

        const IpcSysJsonPara::RecoverPwd_Param_t *pstRecoverPwd = NULL;
        GetStructPtrM(pstRecoverPwd, IpcSysJsonPara::RecoverPwd_Param_t, IpcSysJsonPara::TYPE_RECOVERPWD);

        u8UseAnswer = pstRecoverPwd->_useAnswer;
        u8UseEmail = pstRecoverPwd->_useEmail;
        u8UseCertificate = pstRecoverPwd->_useCertificate;
        u8UseSuperPwd = pstRecoverPwd->_useSuperPwd;
        if (cpstFuncSwitch->SupportAnswer || cpstFuncSwitch->SupportEmail || cpstFuncSwitch->SupportCertificate || cpstFuncSwitch->SupportSpuerPwd)
        {
            rep.AddMember(ndSupportRecoverPassword, true);
			rep.AddMember(ndRecoverPasswordNeedAuth, true);
			rep.AddMember(ndSetRecoverPasswordFlag, pstUser[0].RecoverPasswordFlag ? true : false);
			rep.AddMember(ndSetRecoverPasswordEnable, pstUser[0].RecoverPasswordFlag ? false : true);
        }

        if (u8UseAnswer || u8UseEmail || u8UseCertificate || u8UseSuperPwd)
        {
            rep.AddMember(ndUseRecoverPassword, true);
        }

        RS_S32 CustomLogo = 0, CustomName = 0;
        getCustomNameAndLogo(CustomLogo, CustomName);
        rep.AddMember(ndCustomName, CustomName);
        rep.AddMember(ndCustomLogo, CustomLogo);

        do
        {
            const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
            GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
            char buf[64] = {0};
            rs_sprintf_s(buf, sizeof(buf), "%s %s", pstKeyParam->DeviceType, cpstFuncSwitch->AppVersion);
            Transfer = buf;
            rep.AddMember(ndSoftwareVersion, Transfer);
        } while (0);

        do
        {
            hl::json::Value objLangStr(hl::json::kObjectType);
            unsigned long long u64LangStr = cpstFuncSwitch->LanguageMaskExtend;
            unsigned long long u64Temp = 0x1;
            u64LangStr = (u64LangStr << 32) + cpstFuncSwitch->LanguageMask;

            for (int i = 0; i < 34; ++i)
            {
                if (u64LangStr & (u64Temp << i))
                {
                    if(PROGRAM_SIGN_C1 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN) && i == 15)
						continue;
                    rep.AddMember(ndLangStrsItem[i], 0, &objLangStr);
                }
            }

            rep.AddMember(ndLangStrs, objLangStr);
            if(PROGRAM_SIGN_C1 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN) && cpstFuncSwitch->CurLanguage == LANGUAGE_RUSSIAN)
            	rep.AddMember(ndDefaultLg, LANGUAGE_ENGLISH);
			else
				rep.AddMember(ndDefaultLg, cpstFuncSwitch->CurLanguage);
            rep.AddMember(ndnopixelCount, false);
        } while (0);
		ReadOnlyparam_t stReadOnlyparam;
        if (pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam) != RS_TRUE)
        {
            rep.SetHttpCodeRespond(500);
            return rep.SetRespond(0, "read param error ...");
        }
		Transfer.clear();
		if(dataHaveEndl(stReadOnlyparam.CloudId,sizeof(stReadOnlyparam.CloudId)))
		{
			Transfer = stReadOnlyparam.CloudId;
			rep.AddMember(ndCloudId, Transfer);
		}
    }

    void destroyTokenCb()
    {
        strToken.clear();
    }

    void action_getCertFileToken(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        AutoReply rep(*v, handle);
        ApiRangeNode<string> ndToken("token", 0, 32);

        strToken.clear();

        unsigned char tmpBuf[32] = {0};
        char certToken[32] = {0};

        if (RAND_bytes(tmpBuf, 32) == 1)
        {
            boost::container::vector<unsigned char> vcToken;
            vcToken.insert(vcToken.end(), tmpBuf, tmpBuf + sizeof(tmpBuf));
            rs_memcpy_s(certToken, sizeof(certToken), web::base64::byte_to_hexstr(vcToken).c_str(), sizeof(vcToken));
            strToken = certToken;
            rep.AddMember(ndToken, strToken);
            desTokenTid = 60;
        }
        else
        {
            rep.SetRespond(0, "", "token_generation_failed", 500);
        }
    }

    void action_getCertFile(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        if (info->body.size() < 6)
        {
            return reqDataParseFailed(handle);
        }

        boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
        string Transfer;
        std::string sData;
        Transfer.clear();
        sData.clear();

        Transfer.assign((char *)info->body.data(), info->body.size());
        
        sData = Transfer.substr(6, Transfer.size() - 6);

        if (sData == strToken && !sData.empty())
        {
            rep->set_code((hl::http::reply::status_code_enum)200);
            std::string ca = hl::certificate::manager::get_ca();
            rep->set_content(ca.data(), ca.size());
            std::string str = "attachment; filename=\"root_cert.cer\"";
            rep->set_header("Content-disposition", str);
        }
        else
        {
            rep->set_code((hl::http::reply::status_code_enum)400);
            std::string strJson = "{\"result\":\"failed\",\"error_code\":\"token_invalid\"}";
            rep->set_content(strJson.data(), strJson.size());
            std::string str = "application/json";
            rep->set_header("Content-Type", str);
        }

        strToken.clear();
        TimerPool::killTimer(desTokenTid);

        handle(rep);
    }

    void action_getDeviceInfo(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
        std::string sid = info->session_id;
        std::string remoteip = info->remote_ip;

        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        rep.setNotReply();

        postWebEvent(info, handle, ACTION_GET, AST_GetDevInfo);
    }

    void action_SubscribeApi(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
            printJson(*v);
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;

        AutoReply rep(*v, handle, user_name, remoteip);
        vector<string> vcSubscribeApi;
        ApiArrayNode ndSubscribeApi("subscribe_api", 0, 10);
        ApiRangeNode<string> ndSubscribeApiItem("", 0, 100);

        list<string> lstApi;

        if (rep.FindMember(ndSubscribeApi, ndSubscribeApiItem, lstApi))
        {
            for (BOOST_AUTO(ptr, lstApi.begin()); ptr != lstApi.end(); ptr++)
            {
                vcSubscribeApi.push_back(*ptr);
            }
        }
        else
        {
            return rep.SetRespond(0, "The request error!!!");
        }

        pSessionManage()->addSidSubscribeApiInfo(sid, vcSubscribeApi);

        rep.SetRespond(1);
    }

    void action_UnsubscribeApi(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
            printJson(*v);
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;

        AutoReply rep(*v, handle, user_name, remoteip);
        vector<string> vcSubscribeApi;
        ApiArrayNode ndSubscribeApi("unsubscribe_api", 0, 10);
        ApiRangeNode<string> ndSubscribeApiItem("", 0, 100);

        list<string> lstApi;

        if (rep.FindMember(ndSubscribeApi, ndSubscribeApiItem, lstApi))
        {
            for (BOOST_AUTO(ptr, lstApi.begin()); ptr != lstApi.end(); ptr++)
            {
                vcSubscribeApi.push_back(*ptr);
            }
        }

        pSessionManage()->removeSidSubscribeApiInfo(sid, vcSubscribeApi);

        rep.SetRespond(1);
    }

    void res_getDeviceInfo(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
        GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        bool f_isnvrdev = pSessionManage()->getSessionDevType(sid);
        CDEBUG(DBG_COLOR_GREEN, "sid type", "[%d]<%s>", f_isnvrdev, f_isnvrdev ? "NVR" : "Other");

        int nValue = 0;
        string Transfer;
        ApiRangeNode<string> ndRequestor("requestor", 0, 16);
        ApiRangeNode<int> ndChannelNum("channel_num", 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndPreviewNum("preview_num", 0, 255);
        ApiRangeNode<int> ndLocalAlarmInNum("local_alarmin_num", 0, 16);
        ApiRangeNode<int> ndLocalAlarmOutNum("local_alarmout_num", 0, 4);
        ApiRangeNode<string> ndMacAddress("mac_addr", 0, 35);
        ApiRangeNode<string> ndp2pId("p2p_id", 0, 32);
        ApiRangeNode<string> ndmanufacturer("manufacturer", 0, 32);
        ApiRangeNode<int> ndCertificateRemainTime("certificate_remain_time", 0, 10);
        ApiRangeNode<int> ndMediaPort("media_port", 1, 65535);
        ApiRangeNode<int> ndMediaPortEx("media_external_port", 1, 65535);
        ApiRangeNode<int> ndUpgradeFileMaxSize("upgrade_file_max_size", 0, 512);                                   
        ApiRangeNode<int> ndUpgradeHeadFileMaxSize("upgrade_head_trans_size", 0, (int)(UPGRADE_HEAD_SIZE / 1024)); 
        ApiRangeNode<string> ndLocalIp("local_ip", 0, 16);

        ApiNode<bool> ndIsSupportFtpUpgrade("support_ftp_upgrade");
        ApiNode<bool> ndIsSupportHttpUpgrade("support_http_upgrade");
        ApiNode<bool> ndSupportUpurlPwd("support_get_upgradeUrlpw");
        ApiNode<bool> ndIsSupportIoRecord("support_io_record");
        ApiNode<bool> ndIsSupportManualRecord("support_manual_record");
        ApiNode<bool> ndIsSupportSoundRecord("support_sound_record");
        ApiNode<bool> ndIsPlaybackNewRecDetail("support_playback_new_rec_detail");
        ApiNode<bool> ndIsPlaybackNewRecFileDownload("support_playback_new_rec_file_download");
        ApiNode<bool> ndIsSupportMoreChnPlayback("support_more_chn_playback");
        ApiNode<bool> ndIsSupportVideoCoverRecord("support_video_cover_record");
        ApiNode<bool> ndIsSupportSmartRecord("support_smart_record");
        ApiNode<bool> ndIsSupportSmart("support_smart");
        ApiNode<bool> ndIsSupportSubstreamPlayback("support_substream_playback");
        ApiNode<bool> ndIsSupportPirRecord("support_pir_record");
        ApiNode<bool> ndIsSupportFloodLight("support_flood_light");
        ApiNode<bool> ndIsSupportSpeaker("support_speaker");
        ApiNode<bool> ndIsEnableEncryption("enable_encryption");
        ApiNode<bool> ndIsSupportAudioInOut("support_audio_volume");
        ApiNode<bool> ndIsShowCertificateRemainTime("show_certificate_remain_time");
        ApiNode<bool> ndIsSupportRecLabel("support_record_tag");
        ApiNode<bool> ndIsSupportAAC("support_aac");
        ApiNode<bool> ndIsSupportHLS("support_hls_server");
    #ifdef _SUPPOR_CERTIFICATIONS_
        ApiNode<bool> ndImortExportSupportpwdSet("support_import_export_password_set");
        ApiNode<bool> ndUpgradeFiremware("lg_upgrade_firmwareflashing");
    #endif
        ApiNode<bool> ndIsSupportEventSnap("support_eventchk_snap");
        ApiNode<bool> ndIsSupportNewSchedule("support_new_schedule");
		ApiNode<bool> ndIs56x("is_56x_device_cloud");
		ApiNode<bool> ndIsSupportAutoCalibration("support_autoCalibration");
		ApiNode<bool> ndIsSupportPanorama("panorama");
		
        if (rep.FindMember(ndIsSupportNewSchedule, nValue))
        {
            pSessionManage()->setSessionScheType(sid, nValue);
            DEBUG("sid schedule type [%d]", nValue);
        }

         
#if defined(_SUPPORT_INT_V3_)
        ApiObjectNode ndAgreementFaceFlag("agreement_face_flag");
        ApiNode<bool> ndFDAgreement("agreed_to_agreement");
        ApiRangeNode<string> ndPage("page", 0, 32);
        ApiRangeNode<string> ndPageType("page_type", 0, 32);
        ApiRangeNode<string> ndStatementFile("statement_file_name", 0, 32);
        ApiRangeNode<string> ndApplyOrClose("apply_or_close", 0, 32);
#endif
         
        ApiNode<bool> ndBackupVideoEncryption("support_backup_video_encryption");
        ApiRangeNode<string> ndEncryptionPwd("backup_video_encryption_pwd", 6, 32);
        ApiFixedNode<string, 4> ndStreamProfile("stream_profile");
        ApiFixedNode<string, 5> ndPushType("push_type", list_of("invalid")("TutkPush")("VVPush")("SelfPush")("Baidu"), false, 0); // cfg_get_push_type();
		ApiRangeNode<int> ndPushDomain("push_custom_type", 0, 32);
        ApiFixedNode<string, 2> ndDefaultStream("default_stream", list_of("Mainstream")("Substream"), false, 0);
#ifdef _SUPPORT_THERMAL_
        ApiRangeNode<string> ndShowsize("snapshot_size", 0, 127);
        ApiNode<bool> ndSupportscreendivide2("support_screen_divide_2"); 
        ApiNode<bool> ndIsThermalDev("is_thermal_dev");
#endif
        ApiFixedNode<string, 4> ndPushInfoType("pushinfo_type");
        ApiFixedNode<string, 2> ndtalkType("talkback", list_of("TalkHalf")("TalkFull"), false, 0);
        ApiFixedNode<string, 3> ndStreamLinkage("stream_linkage", list_of("normal")("none")("custom2"), false, 0); 
        ApiArrayNode ndMainMenuArryAbility("device_main_menu", 0, 4);
        ApiFixedNode<string, 4> ndMainMenuAbility("", list_of("localSetting")("remoteSetting")("playback")("preview"), list_of(0)(1)(2)(3));
        hl::json::Value arrMainarrAbility(hl::json::kArrayType);
        rep.AddMember(ndMainMenuAbility, 0, &arrMainarrAbility);
        rep.AddMember(ndMainMenuAbility, 1, &arrMainarrAbility);

        if (cpstFuncSwitch->RecToFileEnable && UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_PlayBack))
        {
            rep.AddMember(ndMainMenuAbility, 2, &arrMainarrAbility);
        }

        rep.AddMember(ndMainMenuAbility, 3, &arrMainarrAbility);
        rep.AddMember(ndMainMenuArryAbility, arrMainarrAbility);

        ApiFixedNode<string, 4> ndPreviewStreamInfo("preview_stream_info"); 
        ndPreviewStreamInfo.AddValue("resolution", 0);
        ndPreviewStreamInfo.AddValue("fps", 1);
        ndPreviewStreamInfo.AddValue("encode_type", 2);
        ndPreviewStreamInfo.AddValue("bitrate", 3);
        

#if defined(__RS_DOME__)
        ApiRangeNode<string> ndDevicePreviewDefault("device_preview_default", 0, 64); 
        Transfer.clear();
        Transfer = "ptz";
        rep.AddMember(ndDevicePreviewDefault, Transfer);
#endif

         
        ApiNode<bool> ndSupportFaceConfig("support_face_config");                     
        ApiNode<bool> ndSupportIeDownSnap("support_ie_down_snap");                    
        ApiNode<bool> ndSupportHVSearch("support_human_vehicle_search");              
        ApiNode<bool> ndSupportMTRSearch("support_MultiTypeRecognition_search");       
        ApiNode<bool> ndIsSupportRepeatVisitors("support_repeat_visitor");            
        ApiNode<bool> ndIsSupportFaceAttendance("support_face_attendance");           
#ifndef __PLATFORM_MTK_SSC369G__
		ApiNode<bool> ndSupportPidLcdSearch("support_PidLcd_search");                 
#endif
		ApiNode<bool> ndSupportLcdSearch("support_Lcd_search");                       
        ApiNode<bool> ndSupportIntrusionSearch("support_Intrusion_search");           
        ApiNode<bool> ndSupportRegionEntranceSearch("support_RegionEntrance_search"); 
        ApiNode<bool> ndSupportRegionExitingSearch("support_RegionExiting_search");   
        ApiNode<bool> ndSupportAiPidLcd("support_ai_pidlcd");
        ApiNode<bool> ndIsSupportHeatMap("support_heat_map");
        ApiNode<bool> ndIsSupportLicensePlate("support_license_plate");
        ApiNode<bool> ndIsSupportLPDEnhance("support_lpd_enhance");
		ApiNode<bool> ndLPDEnhanceTips("lpd_enhance_tips");
		ApiNode<bool> ndFDEnhanceTips("fd_enhance_tips");
        ApiArrayNode ndPreviewSidebarAbility("device_preview_ability", 0, 2);
        ApiFixedNode<string, 2> ndSidebarAbility("", list_of("manual_alarm")("face"), false, 0);
		
        ApiArrayNode ndpreview_AIInfo("device_preview_AI_item", 0, 8); 
        ApiFixedNode<string, 21> ndpreview_AIInfoItem("", list_of("FR")("Human")("Vehicle")("PID_Human")("PID_Vehicle")("LCD_Human")("LCD_Vehicle")("Non-Vehicle")("PID_Non-Vehicle")("LCD_Non-Vehicle")("LPR")("Intrusion_Human")("Intrusion_Vehicle")("Intrusion_Non-Vehicle")("RegionEntrance_Human")("RegionEntrance_Vehicle")("RegionEntrance_Non-Vehicle")("RegionExiting_Human")("RegionExiting_Vehicle")("RegionExiting_Non-Vehicle")("MultiTypeRecognition"), 
                                                            list_of(0)(1)(2)(3)(4)(5)(6)(7)(8)(9)(10)(11)(12)(13)(14)(15)(16)(17)(18)(19)(23));

         
        ApiNode<bool> ndIsUrlpwEnc("is_need_ftpurl");
         
        ApiNode<bool> ndSupportDayNightParam("support_camera_day_night_param");

        ApiRangeNode<string> ndftpUpgradeUrl("ftp_upgrade_url", 0, 256);
        ApiRangeNode<string> ndhttpUpgradeUrl("http_upgrade_url", 0, 256);
        ApiRangeNode<int> ndFRModelVersion("FR_model_version", 0, 2147483647);
        ApiRangeNode<int> ndFDModelVersion("FD_model_version", 0, 2147483647);

        ApiNode<bool> ndSupportVoicePrompts("support_voice_prompts");
        ApiNode<bool> ndSupportANR("support_ANR");

        ApiNode<bool> ndSupportSirenAudio("support_siren_audio");
        // ApiNode<bool> ndSupportFloodColorImageCtrl("support_floodlight_color_image_ctrl");
        ApiNode<bool> ndSupportParamImportExport("support_param_import_export");
        ApiNode<bool> ndSupportOcclusionDetection("support_occlusion_detection");
        ApiNode<bool> ndSupportSoundDetection("support_sound_detection");
        ApiNode<bool> ndSupportOSDTransparency("support_osd_transparency");
        ApiNode<bool> ndSupportROI("support_ROI");
        ApiNode<bool> ndIsSupportAINotificationSubscribe("support_ai_notification_subscribe");     
		ApiNode<bool> ndIsHideNotification("ishide_notification_interval");
		ApiNode<bool> ndIsHideNotificationIntervalNew824("ishide_notification_intervalnew_8.2.4"); 
        ApiNode<bool> ndSupportrecordTypeEx("support_record_type_ex");                             
        ApiNode<bool> ndSupportDisarmingOnlyset("support_disarming_onlyset");                      
        ApiNode<bool> ndSupportBox485("support_box485");                                           
        ApiNode<bool> ndSupportRecorderSmd("support_recorder_smd");
#ifdef _SUPPORT_THERMAL_
        ApiNode<bool> ndIsSupportMeasurementArea("support_measurement_area");
#endif
#if defined(_SUPPORT_CLOUDSTORAGE_)
        ApiNode<bool> ndSupportShortliveToken("support_shortlive_acctoken"); 
#endif
        ApiNode<bool> ndSupportlogcollection("support_logcollection");      
        ApiNode<bool> ndSupportTakeoverlinkage("support_linkage_takeover"); 

        
        RS_U8 Func_Shield_H265 = 0;
        ApiArrayNode ndVideoEncodeType("encode_type_ability", 0, 5);
        ApiFixedNode<string, 5> ndencodetypeabilityItem("", list_of("H.264")("H.265")("MJPEG")("H.264+")("H.265+"), false, 0);
        hl::json::Value arrencodetype(hl::json::kArrayType);

		ApiRangeNode<string> ndCloudId("cloud_id", 1, 32);
		ApiRangeNode<string> ndCloudEmail("cloud_email", 1, 64);
		ApiFixedNode<string, 3> ndCloudState("cloud_state", list_of("connecting")("online")("disconnected"),false,0);
		ApiNode<bool> ndCloudIsBound("cloud_is_bound");
		ApiNode<bool> ndIsAXIpc("is_aixin_ipc");
		ApiNode<bool> ndCertificateChange("certificate_change");
		ApiNode<bool> ndsupportdisarming("support_disarming");
		ApiNode<bool> ndDisarmNewAPI("support_disarm_new_api");

#ifdef __PLATFORM_NT9853X__
		if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
		{
			ApiArrayNode ndIdentityArryAbility("identity_type", 0, 3);
	        ApiFixedNode<string, 3> ndIdentityAbility("", list_of("userid")("name")("card_no"), list_of(0)(1)(2));
			ApiArrayNode ndCredentialArryAbility("credential_status", 0, 6);
	        ApiFixedNode<string, 6> ndCredentialAbility("", list_of("all")("credential_not_added")("face_added")("face_not_added")("card_added")("card_no_added"), list_of(0)(1)(2)(3)(4)(5));
			ApiArrayNode ndPersonTypeArryAbility("person_type", 0, 6);
	        ApiFixedNode<string, 6> ndPersonTypeAbility("", list_of("all")("administrator")("normal")("visitor")("blockList_user")("custom_user"), list_of(0)(1)(2)(3)(4)(5));
			ApiArrayNode ndAuthentcationArryAbility("authentcation", 0, 5);
	        ApiFixedNode<string, 5> ndAuthentcationAbility("", list_of("face_or_card_or_qrcode")("card")("card_and_face")("face")("qr_code"), list_of(0)(1)(2)(3)(4));
	        hl::json::Value arrcredential(hl::json::kArrayType);
	        hl::json::Value arrpersontype(hl::json::kArrayType);
	        hl::json::Value arrIdentitytype(hl::json::kArrayType);
	        hl::json::Value arrAuthentcation(hl::json::kArrayType);
			
			for(int i = 0;i < ndCredentialArryAbility.GetMaxSize(); i++)
			{
				rep.AddMember(ndCredentialAbility, i, &arrcredential);
			}
			for(int i = 0;i < ndPersonTypeArryAbility.GetMaxSize(); i++)
			{
				rep.AddMember(ndPersonTypeAbility, i, &arrpersontype);
			}
			for(int i = 0;i < ndIdentityArryAbility.GetMaxSize(); i++)
			{
				rep.AddMember(ndIdentityAbility, i, &arrIdentitytype);
			}
			for(int i = 0;i < ndAuthentcationArryAbility.GetMaxSize(); i++)
			{
				rep.AddMember(ndAuthentcationAbility, i, &arrAuthentcation);
			}
	        rep.AddMember(ndCredentialArryAbility, arrcredential);
	        rep.AddMember(ndPersonTypeArryAbility, arrpersontype);
	        rep.AddMember(ndIdentityArryAbility, arrIdentitytype);
			rep.AddMember(ndAuthentcationArryAbility, arrAuthentcation);
		}
#endif
		

        rep.AddMember(ndencodetypeabilityItem, 0, &arrencodetype);
#ifdef _SUPPORT_CUSTOM_CONFIG_
        Func_Shield_H265 = cpstFuncSwitch->Func_Shield_H265;
#endif
        if (!Func_Shield_H265)
        {
            rep.AddMember(ndencodetypeabilityItem, 1, &arrencodetype);
        }
        // #ifndef __PLATFORM_MTK_SSC335X__
        // rep.AddMember(ndquick_useInfoItem, 2, &arrencodetype);
        // #endif

        if (cpstFuncSwitch->VirtualIFrameEnable)
        {
            rep.AddMember(ndencodetypeabilityItem, 3, &arrencodetype);
            rep.AddMember(ndencodetypeabilityItem, 4, &arrencodetype);
        }
        rep.AddMember(ndVideoEncodeType, arrencodetype);

        ApiArrayNode ndLinkageScheduleAbility("concentrate_linkage_schedule_ability", 0, 5); 
        ApiFixedNode<string, 5> ndlinkageschedabilityItem("", list_of("FloodLight")("Siren")("EnforcerLight"), false, 0);
        hl::json::Value arrlinkagesched(hl::json::kArrayType);

#if !defined(__PLATFORM_AX620__)
        if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
        {
            rep.AddMember(ndlinkageschedabilityItem, 0, &arrlinkagesched);
        }
#endif
        if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
        {
            rep.AddMember(ndlinkageschedabilityItem, 1, &arrlinkagesched);
        }
        if (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
        {
            rep.AddMember(ndlinkageschedabilityItem, 2, &arrlinkagesched);
        }

        rep.AddMember(ndLinkageScheduleAbility, arrlinkagesched);
        

        ApiObjectNode ndptz_ability("ptz_ability");
        ApiNode<bool> ndBTAutofocus("btn_autofocus");
        hl::json::Value ptzobj(hl::json::kObjectType);
        if (cpstFuncSwitch->IsRsDomeProduct)
        {
            ApiFixedNode<string, 3> ndPtzVersion("ptz_version", list_of("1.0")("2.0")("3.0"), list_of(0)(1)(2));
            ApiNode<bool> ndShowIris("iris_minus_add");
            ApiArrayNode ndQuickUse("quick_use", 0, 7);
            ApiFixedNode<string, 7> ndquick_useInfoItem("", list_of("Ptz_QuickUse_3DPosition")("Ptz_QuickUse_AutoFocus")("Ptz_QuickUse_PtzReset")("Ptz_QuickUse_LensReset")("Ptz_QuickUse_WatchMode")("Ptz_QuickUse_ManualHumanTrace"), false, 0);
            hl::json::Value arrquickInfo(hl::json::kArrayType);

            rep.AddMember(ndquick_useInfoItem, 0, &arrquickInfo);
            rep.AddMember(ndquick_useInfoItem, 1, &arrquickInfo);
            rep.AddMember(ndquick_useInfoItem, 2, &arrquickInfo);

            if (cpstFuncSwitch->SupportNoMcuDome)
            {
                rep.AddMember(ndquick_useInfoItem, 3, &arrquickInfo);
            }
            else
            {
                rep.AddMember(ndquick_useInfoItem, 4, &arrquickInfo);
            }

            rep.AddMember(ndPtzVersion, 2, &ptzobj);
            rep.AddMember(ndQuickUse, arrquickInfo, &ptzobj);
            if (pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
            {
                rep.AddMember(ndShowIris, 1, &ptzobj);
            }
        }

        if (cpstFuncSwitch->ZoomFocusEnable || cpstFuncSwitch->IsRsDomeProduct)
        {
            rep.AddMember(ndBTAutofocus, 1, &ptzobj);
        }
        rep.AddMember(ndptz_ability, ptzobj);

        hl::json::Value arrSidebarAbility(hl::json::kArrayType);

        ApiArrayNode ndSupportSubscribeApi("support_subscribe_api", 0, 12);
        ApiFixedNode<string, 20> ndSupportSubscribeApiItem("");
        int apiNum = 0;
        std::map<mini_http::API_SETTING_TYPE_E, std::string>::iterator it;
        for (it = pSessionManage()->m_mSupportSubscribeApi.begin(); it != pSessionManage()->m_mSupportSubscribeApi.end(); it++)
        {
            std::string urlRange = it->second + "Range";
            std::string urlGet = it->second + "Get";
            ndSupportSubscribeApiItem.AddValue(urlRange, apiNum);
            apiNum++;
            ndSupportSubscribeApiItem.AddValue(urlGet, apiNum);
            apiNum++;
        }

        hl::json::Value arrApi(hl::json::kArrayType);
        for (int i = 0; i < 20; i++)
        {
            rep.AddMember(ndSupportSubscribeApiItem, i, &arrApi);
        }
        rep.AddMember(ndSupportSubscribeApi, arrApi);

#ifdef _SUPPORT_INT_V3_
        if (cpstFuncSwitch->SupportAIv2Analisys)
        {
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID) ||
                CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
            {
                rep.AddMember(ndSupportAiPidLcd, true);
            }

            rep.AddMember(ndIsSupportFaceAttendance, false);

            hl::json::Value arrAIInfo(hl::json::kArrayType);

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD) &&
                CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
            {
                rep.AddMember(ndSupportFaceConfig, true);
#ifdef __PLATFORM_NT9853X__
                rep.AddMember(ndIsSupportRepeatVisitors, pIpcJParmManage().getFuncSwitch()->DoorBellFlag ? false : true);
#else
                rep.AddMember(ndIsSupportRepeatVisitors, true);
#endif
                rep.AddMember(ndpreview_AIInfoItem, ACPT_Face, &arrAIInfo);
            }
            else
            {
                rep.AddMember(ndSupportFaceConfig, false);
                rep.AddMember(ndIsSupportRepeatVisitors, false);
            }
            
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD) ||
                CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
            {
                #if !defined(__PLATFORM_NT9852X__)
				rep.AddMember(ndFDEnhanceTips, true);
				#endif
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
            {
                rep.AddMember(ndSupportHVSearch, true);

                rep.AddMember(ndpreview_AIInfoItem, ACPT_HumanBody, &arrAIInfo); // pd human
                rep.AddMember(ndpreview_AIInfoItem, ACPT_Vehicle, &arrAIInfo);   // pd vehicle

                if (pIpcJParmManage().getFuncSwitch()->SupportNewAIDetectType)
                {
                    rep.AddMember(ndpreview_AIInfoItem, ACPT_NonVehicle, &arrAIInfo); // pd non-vehicle
                }
            }
            else
            {
                rep.AddMember(ndSupportHVSearch, false);
            }
           
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_MULTITYPE))
            {  
                rep.AddMember(ndSupportMTRSearch, true);
                rep.AddMember(ndpreview_AIInfoItem, ACPT_MULTITYPE, &arrAIInfo); 
            }
            else
            {
                rep.AddMember(ndSupportMTRSearch, false);
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
            {
                rep.AddMember(ndpreview_AIInfoItem, ACPT_PIDHumanBody, &arrAIInfo); // pid human
                rep.AddMember(ndpreview_AIInfoItem, ACPT_PIDVehicle, &arrAIInfo);   // pid vehicle

                if (pIpcJParmManage().getFuncSwitch()->SupportNewAIDetectType)
                {
                    rep.AddMember(ndpreview_AIInfoItem, ACPT_PIDNonVehicle, &arrAIInfo); // pid non-vehicle
                }
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
            {
                rep.AddMember(ndpreview_AIInfoItem, ACPT_LCDHumanBody, &arrAIInfo); // lcd human
                rep.AddMember(ndpreview_AIInfoItem, ACPT_LCDVehicle, &arrAIInfo);   // lcd vehicle

                if (pIpcJParmManage().getFuncSwitch()->SupportNewAIDetectType)
                {
                    rep.AddMember(ndpreview_AIInfoItem, ACPT_LCDNonVehicle, &arrAIInfo); // lcd non-vehicle
                }
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
            {
            #ifndef __PLATFORM_MTK_SSC369G__
                rep.AddMember(ndSupportPidLcdSearch, true);
			#endif
            }
            else
            {
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
                {
                    rep.AddMember(ndSupportLcdSearch, true);
                }
                else
                {
                    rep.AddMember(ndSupportLcdSearch, false);
                }
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_HEATMAP))
            {
                rep.AddMember(ndIsSupportHeatMap, true);
            }
            else
            {
                rep.AddMember(ndIsSupportHeatMap, false);
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
            {
                rep.AddMember(ndIsSupportLicensePlate, true);
                rep.AddMember(ndpreview_AIInfoItem, ACPT_LicensePlate, &arrAIInfo);
#ifndef NOT_SUPPORT_LPD_ENHANCE
				if(ProductType::Instance()->GetProductTypeInfo()->sensorType[0] != SENSOR_OV12895_12M)
				{
                	rep.AddMember(ndIsSupportLPDEnhance, true);
					rep.AddMember(ndLPDEnhanceTips, true);
				}
#endif
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
            {
                rep.AddMember(ndpreview_AIInfoItem, ACPT_IntrusionHumanBody, &arrAIInfo);
                rep.AddMember(ndpreview_AIInfoItem, ACPT_IntrusionVehicle, &arrAIInfo);
                rep.AddMember(ndpreview_AIInfoItem, ACPT_IntrusionNonVehicle, &arrAIInfo);
                rep.AddMember(ndSupportIntrusionSearch, true);
            }
            else
            {
                rep.AddMember(ndSupportIntrusionSearch, false);
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
            {
                rep.AddMember(ndpreview_AIInfoItem, ACPT_RegionEntranceHumanBody, &arrAIInfo);
                rep.AddMember(ndpreview_AIInfoItem, ACPT_RegionEntranceVehicle, &arrAIInfo);
                rep.AddMember(ndpreview_AIInfoItem, ACPT_RegionEntranceNonVehicle, &arrAIInfo);
                rep.AddMember(ndSupportRegionEntranceSearch, true);
            }
            else
            {
                rep.AddMember(ndSupportRegionEntranceSearch, false);
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
            {
                rep.AddMember(ndpreview_AIInfoItem, ACPT_RegionExitingHumanBody, &arrAIInfo);
                rep.AddMember(ndpreview_AIInfoItem, ACPT_RegionExitingVehicle, &arrAIInfo);
                rep.AddMember(ndpreview_AIInfoItem, ACPT_RegionExitingNonVehicle, &arrAIInfo);
                rep.AddMember(ndSupportRegionExitingSearch, true);
            }
            else
            {
                rep.AddMember(ndSupportRegionExitingSearch, false);
            }

            if (arrAIInfo.Size() > 0)
            {
                rep.AddMember(ndpreview_AIInfo, arrAIInfo);
            }

            rep.AddMember(ndSidebarAbility, 1, &arrSidebarAbility);
        }
        else
#endif
        {
            rep.AddMember(ndSupportFaceConfig, false);
            rep.AddMember(ndSupportHVSearch, false);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
        {
            rep.AddMember(ndSupportOcclusionDetection, true);
        }
#endif

        if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
        {
            rep.AddMember(ndSidebarAbility, 0, &arrSidebarAbility);
        }

        if (arrSidebarAbility.Size() > 0)
        {
            rep.AddMember(ndPreviewSidebarAbility, arrSidebarAbility);
        }

        ApiRangeNode<int> ndDevplayBack_cap("dev_play_backcap", 0, 16);
        rep.AddMember(ndDevplayBack_cap, 2); 
        ApiRangeNode<unsigned long long> ndDevType("dev_type", 0, 0xffffffffffffffffULL);
        rep.AddMember(ndDevType, pstKeyParam->DeviceTypeCode);
        ApiRangeNode<string> nddevice_type("device_type", 0, 32);
        Transfer = pstKeyParam->DeviceType;
        rep.AddMember(nddevice_type, Transfer); 

#ifdef _SUPPORT_RS_CLOUD_
    if(ProductCategoryManage::Instance()->IsSupportCloud())
    {
        ApiRangeNode<string> ndproduct_code("product_code", 0, 32);
		Transfer.clear();
        char CloudProductCodeStr[32] = {0};
		
	    if(strlen(pIpcJParmManage().getFuncSwitch()->product_code))
		{
			rs_strncpy_s(CloudProductCodeStr, sizeof(CloudProductCodeStr), (char *)pIpcJParmManage().getFuncSwitch()->product_code, sizeof(pIpcJParmManage().getFuncSwitch()->product_code) - 1);
			Transfer = IsInvalidchar(CloudProductCodeStr, sizeof(CloudProductCodeStr)) ? "" : CloudProductCodeStr;
		}
		else
		{
			Transfer = "";
		}
        rep.AddMember(ndproduct_code, Transfer);
    }
        ApiRangeNode<string> ndDeviceTypeCloud("device_type_cloud", 0, 6);
        Transfer = "ipc";
        rep.AddMember(ndDeviceTypeCloud, Transfer);
#endif

        if (cpstFuncSwitch->AudioShowFlag)
        {
            
            ApiNode<bool> ndIsSound("sound"); 
            rep.AddMember(ndIsSound, true);
            
        }

        ApiNode<bool> ndcheckftpupgrade("check_ftp_upgrade");
        ApiRangeNode<string> curVerNode("cur_version", 0, 64);
        ApiRangeNode<string> newVerNode("new_version", 0, 64);
        ApiObjectNode ndFtpChkUpgrade("ftp_check_update");
        ApiObjectNode ndLangStrs("lang_strs");
        if (cpstFuncSwitch->FtpUpgradeEnable)
        {
            if (Upgrade::Instance()->m_serverHaveNewVersion)
            {
                if (Upgrade::Instance()->m_newGrade == 2)
                {
                    hl::json::Value ObjChkUpgrade(hl::json::kObjectType);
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
                    rep.AddMember(ndFtpChkUpgrade, ObjChkUpgrade);
                    rep.AddMember(ndcheckftpupgrade, RS_FALSE);
                }
                else if (Upgrade::Instance()->m_newGrade == 1)
                {
					const IpcSysJsonPara::FtpUpgradeParam_t* pFtpUpgradeparam = NULL;
					GetStructPtrM(pFtpUpgradeparam, IpcSysJsonPara::FtpUpgradeParam_t, IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
					if(pFtpUpgradeparam->FtpAutoTestSwitch)
					{
						rep.AddMember(ndcheckftpupgrade, RS_TRUE);
					}
					else
					{
						rep.AddMember(ndcheckftpupgrade, RS_FALSE);
					}
                }
                else
                {
                    rep.AddMember(ndcheckftpupgrade, RS_FALSE);
                }
            }
            else
            {
                rep.AddMember(ndcheckftpupgrade, RS_FALSE);
            }
        }

        ApiNode<bool> ndSupportSnap("support_screen_shots");
        Resolution_E enDstRes = RES_MAX;
        enDstRes = MediaManage::MediaSnapResolutuonConfig(0);

        if (enDstRes == RES_MAX)
        {
            rep.AddMember(ndSupportSnap, false);
        }
        else
        {
            rep.AddMember(ndSupportSnap, true);
        }

        do
        {
            rep.AddMember(ndChannelNum, GetMaxChnNum());

            ndStreamProfile.AddValue("Mainstream", 0);
            ndStreamProfile.AddValue("Substream", 1);
            if (MediaManage::HasChnSupportMobileStream())
            {
                ndStreamProfile.AddValue("Mobilestream", 2);
            }
#ifdef _SUPPORT_STREAM_FOURTH_
            ndStreamProfile.AddValue("Fourthstream", 4);
#endif
            rep.AddMemberRange(ndStreamProfile);

            if (cpstFuncSwitch->IPC4KEnable)
            {
                rep.AddMember(ndDefaultStream, 1);
            }
            else
            {
                rep.AddMember(ndDefaultStream, 0);
            }

#ifdef _SUPPORT_THERMAL_
            Transfer = "640x480";
            rep.AddMember(ndShowsize, Transfer); 
            rep.AddMember(ndSupportscreendivide2, true);
            rep.AddMember(ndIsThermalDev, true);
#endif

            if (cpstFuncSwitch->FtpUpgradeEnable)
            {
                const IpcSysJsonPara::FtpUpgradeParam_t *pFtpUpgrade = NULL;
                GetStructPtrM(pFtpUpgrade, IpcSysJsonPara::FtpUpgradeParam_t, IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
                int nValue = 0;
                if (!rep.FindMember(ndIsUrlpwEnc, nValue) && f_isnvrdev) 
                {
                    Transfer = GetOnlineUpgradeURL("", true);
                    if (!strncmp(Transfer.c_str(), "ftp", strlen("ftp")))
                    {
                        rep.AddMember(ndftpUpgradeUrl, Transfer);
                    }
                    else if (!strncmp(Transfer.c_str(), "http", strlen("http")))
                    {
                        rep.AddMember(ndhttpUpgradeUrl, Transfer);
                    }
                }

                rep.AddMember(ndIsSupportFtpUpgrade, true);
                rep.AddMember(ndIsSupportHttpUpgrade, true);
                rep.AddMember(ndSupportUpurlPwd, true); 
            }

            const IpcSysJsonPara::P2PParam_t *pst2pParam = NULL;
            GetStructPtrM(pst2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
             
            rep.AddMemberRange(ndEncryptionPwd);
            rep.AddMember(ndBackupVideoEncryption, true);

            do
            {
#ifdef _SUPPORT_NETWORK_P2PPUSH_
                if (pCMainThread()->GetP2pType() == P2P_INVALID)
                {
                    rep.AddMember(ndPushType, 0);
                }
                else if (pCMainThread()->GetP2pType() == P2P_RST_TUTK)
                {
                    rep.AddMember(ndPushType, 1);
                }
#ifdef _SUPPORT_RSPUSH_
                else if (pCMainThread()->CheckUUIDKey())
                {
                    rep.AddMember(ndPushType, 3);
                }
#endif
                else
                {
                    rep.AddMember(ndPushType, 4);
                }

#ifdef _SUPPORT_RSP2P_
                ReadOnlyparam_t stReadOnlyparam = {0};
                pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
                if (strlen((char *)stReadOnlyparam.rsIotId) > 0)
                {
                    rep.AddMember(ndPushType, 3);
                }
#endif
#endif
				if(PROGRAM_SIGN_C3 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))
				{
					ReadOnlyparam_t stReadOnlyparam = {0};
					pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
					if(memcmp(stReadOnlyparam.UUID, "opru", 4) == 0)
					{
						rep.AddMember(ndPushDomain, 7);
					}
				}
                else if(PROGRAM_SIGN_C2 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))
				{
					ReadOnlyparam_t stReadOnlyparam = {0};
					pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
					if(memcmp(stReadOnlyparam.UUID, "scyz", 4) == 0)
					{
						rep.AddMember(ndPushDomain, 5);
					}
				}
				
#if defined(PUSH_CHN_CONFIG) // check
                int k = 0;
                ndPushInfoType.AddValue("Motion", k++);
                ndPushInfoType.AddValue("Io", k++);
                ndPushInfoType.AddValue("Videoloss", k++);

#if defined(SUPPORTED_NORMAL_PIR)
                ndPushInfoType.AddValue("Pir", k++);
#endif
#endif

                rep.AddMemberRange(ndPushInfoType);
            } while (0);

            if(cpstFuncSwitch->u8IOAlarmInNum != 0)
            {
                rep.AddMember(ndLocalAlarmInNum, cpstFuncSwitch->u8IOAlarmInNum);
            }

            if(cpstFuncSwitch->u8IOAlarmOutNum != 0)
            {
                rep.AddMember(ndLocalAlarmOutNum, cpstFuncSwitch->u8IOAlarmOutNum);
            }

            if (cpstFuncSwitch->SupportImageSearch)
            {
                rep.AddMember(ndSupportIeDownSnap, true);
            }
            else
            {
                rep.AddMember(ndSupportIeDownSnap, false);
            }

            rep.AddMember(ndPreviewNum, 0);

            std::string sMacAddr;
#ifdef _SUPPORT_NETWORK_WIFI_
            sMacAddr = GetDevMacAddr();
            if (sMacAddr.empty())
            {
                sMacAddr = GetDevMacAddr(NULL, "wlan0");
            }
            else
#endif
            {
                char buf[64]{};
                rs_sprintf_s(buf, sizeof(buf), "%02X-%02X-%02X-%02X-%02X-%02X", pstKeyParam->MacAddr[0],
                             pstKeyParam->MacAddr[1], pstKeyParam->MacAddr[2], pstKeyParam->MacAddr[3],
                             pstKeyParam->MacAddr[4], pstKeyParam->MacAddr[5]);
                sMacAddr = buf;
            }
            rep.AddMember(ndMacAddress, sMacAddr);
#ifdef _SUPPORT_NETWORK_P2PPUSH_
            if (P2P_RST_TUTK == pCMainThread()->GetP2pType())
            {
                RS_S8 TempP2pUID[32] = {0};
                rs_memcpy_s(&TempP2pUID, sizeof(TempP2pUID), pst2pParam->Uid + 3, sizeof(pst2pParam->Uid) - 3);
                Transfer.clear();
                Transfer = TempP2pUID;
            }
            else
            {
                Transfer.clear();
                Transfer = pst2pParam->Uid;
            }
            rep.AddMember(ndp2pId, Transfer);
#endif
            Transfer = "";
            rep.AddMember(ndmanufacturer, Transfer);

#ifdef _SUPPORT_MOTIONSEARCH_
            if (cpstFuncSwitch->MotionSearchFlag)
            {
                rep.AddMember(ndIsSupportSmart, true);
                rep.AddMember(ndIsSupportSmartRecord, true);
            }
            else
            {
                rep.AddMember(ndIsSupportSmart, false);
                rep.AddMember(ndIsSupportSmartRecord, false);
            }
#endif

            rep.AddMember(ndIsSupportSubstreamPlayback, false);
            rep.AddMember(ndIsSupportPirRecord, cpstFuncSwitch->PirEnable ? true : false);
#if !defined(__PLATFORM_AX620__)
            rep.AddMember(ndIsSupportFloodLight, (cpstFuncSwitch->FloodLightFlag || cpstFuncSwitch->SMDFloodLightFlag) ? true : false);
#endif
            rep.AddMember(ndIsSupportRecLabel, cpstFuncSwitch->DoorBellFlag ? false : true);
            rep.AddMember(ndIsSupportAAC, cpstFuncSwitch->SupportAacEncoder ? true : false);
#ifdef _SUPPORT_HLS_STREAM_
            rep.AddMember(ndIsSupportHLS, true);
#else
            rep.AddMember(ndIsSupportHLS, false);
#endif
#ifdef _SUPPOR_CERTIFICATIONS_
            rep.AddMember(ndImortExportSupportpwdSet, true);
            if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_PG)
            {
                rep.AddMember(ndUpgradeFiremware, true);
            }
#endif
            if (cpstFuncSwitch->DualTalkEnable)
            {
                rep.AddMember(ndSupportVoicePrompts, true);
                rep.AddMember(ndIsSupportSpeaker, true);
#if defined(_SDK_SC327DE_128M_) || defined(_SDK_SC335X_16M_)
                rep.AddMember(ndtalkType, 0); 
#else
                rep.AddMember(ndtalkType, 1);
#endif
            }
            else
            {
                rep.AddMember(ndIsSupportSpeaker, false);
            }

            rep.AddMember(ndIsSupportAudioInOut, pIpcJParmManage().getFuncSwitch()->AudioShowFlag ? true : false);
            rep.AddMember(ndIsSupportSoundRecord, false);
            rep.AddMember(ndIsSupportManualRecord, false);
            rep.AddMember(ndIsSupportVideoCoverRecord, false);
            rep.AddMember(ndIsSupportMoreChnPlayback, false);
            rep.AddMember(ndIsSupportAINotificationSubscribe, true); 
            if(PUSH_TUTK_NEW == pIpcJParmManage().getFuncSwitch()->PushType)
			{
				rep.AddMember(ndIsHideNotification, true);
				rep.AddMember(ndIsHideNotificationIntervalNew824, true);
            }
			else
			{
				rep.AddMember(ndIsHideNotificationIntervalNew824, false);
			}

            rep.AddMember(ndIsPlaybackNewRecDetail, true);
            rep.AddMember(ndIsPlaybackNewRecFileDownload, true);
            rep.AddMember(ndIsSupportIoRecord, true);
            if (cpstFuncSwitch->RecToFileEnable)
            {
                rep.AddMember(ndSupportANR, true);
            }

            if (GetCertificateRemainTime() >= 0 && GetCertificateRemainTime() < 8)
            {
                rep.AddMember(ndIsShowCertificateRemainTime, true);
                rep.AddMember(ndCertificateRemainTime, GetCertificateRemainTime());
            }

            rep.AddMember(ndIsEnableEncryption, net_interface::protocol_need_encrypto());

            // const IpcSysJsonPara::HttpsParam_t* pstHttpsParam =
            //					pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
            const IpcSysJsonPara::HttpsParam_t *pstHttpsParam = NULL;
            GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
            rep.AddMember(ndMediaPort, pstHttpsParam->HttpsPort);
            rep.AddMember(ndMediaPortEx, pstHttpsParam->HttpsPort);
            rep.AddMember(ndUpgradeFileMaxSize, UPGRADE_PHYADDR_PREFIX >> 20);
            rep.AddMember(ndUpgradeHeadFileMaxSize, (int)(UPGRADE_HEAD_SIZE / 1024));  
            rep.AddMember(ndIsSupportEventSnap, true);

            do
            {
                Transfer.clear();
                char buf[32] = {0};
                unsigned char pctmpIp[4];
                rs_memset_s(pctmpIp, sizeof(pctmpIp), 0, sizeof(pctmpIp));
                GetIpAndNetMask(pctmpIp, NULL, "eth0");
                rs_sprintf_s(buf, sizeof(buf), "%d.%d.%d.%d", pctmpIp[0], pctmpIp[1], pctmpIp[2], pctmpIp[3]);
                Transfer = buf;
                rep.AddMember(ndLocalIp, Transfer);
            } while (0);

#ifdef _SUPPORT_URMET_BITRATE_
            rep.AddMember(ndStreamLinkage, 2);
#else
            rep.AddMember(ndStreamLinkage, 0);
#endif

#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
            rep.AddMember(ndFRModelVersion, SdkCp::GetModelVersion(SdkCp::FR_E));
            rep.AddMember(ndFDModelVersion, SdkCp::GetModelVersion(SdkCp::FD_E));
#endif
            if (cpstFuncSwitch->SupportSirenAudioType == RS_TRUE)
            {
                rep.AddMember(ndSupportSirenAudio, true);
            }

            if (cpstFuncSwitch->UseParamControl)
            {
                rep.AddMember(ndSupportParamImportExport, true);
            }
#ifdef _SUPPORT_AUDIODETECTION_
            if (cpstFuncSwitch->SoundDetectionEnable)
            {
                rep.AddMember(ndSupportSoundDetection, true);
            }
#endif

#if 0 
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
            {
                const IpcSysJsonPara::PDFDCCParam_t *pstFDParam = NULL;
                GetStructPtrM(pstFDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
                if (pstFDParam->PrivacyAgreement == RS_FALSE || pstFDParam->PrivacyAgreement == 0XFF)
                {
                    hl::json::Value objAgreementFaceAlarm(hl::json::kObjectType);
                    Transfer = "chn_ai_fd";
                    rep.AddMember(ndPage, Transfer, &objAgreementFaceAlarm);
                    Transfer = "InitAgreementFace";
                    rep.AddMember(ndPageType, Transfer, &objAgreementFaceAlarm);
                    Transfer = "privacy_statement";
                    rep.AddMember(ndStatementFile, Transfer, &objAgreementFaceAlarm);
                    rep.AddMember(ndFDAgreement, RS_FALSE, &objAgreementFaceAlarm);
                    Transfer = "";
                    rep.AddMember(ndApplyOrClose, Transfer, &objAgreementFaceAlarm);
                    rep.AddMember(ndAgreementFaceFlag, objAgreementFaceAlarm);
                }
            }
#endif

#if defined(__PLATFORM_MTK_SSC339G__) || (defined(__PLATFORM_MTK_SSC379G__) && !defined(_SUPPORT_THERMAL_)) || defined(__PLATFORM_AX620__) || \
    defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_MTK_SSC369G__)
            rep.AddMember(ndSupportROI, cpstFuncSwitch->SupportRoi ? true : false);
#endif
            rep.AddMember(ndSupportrecordTypeEx, true);
            rep.AddMember(ndSupportDisarmingOnlyset, true);

#ifdef _SUPPORT_THERMAL_
            rep.AddMember(ndIsSupportMeasurementArea, true);
#endif
        } while (0);

#if defined(_SDK_SC327DE_128M_) || defined(_SDK_SC335X_16M_)
        rep.AddMember(ndSupportRecorderSmd, true);
#else
        if (cpstFuncSwitch->FishEyeEnable || cpstFuncSwitch->FishEyeResolutionEnable)
            rep.AddMember(ndSupportRecorderSmd, true);
        else
            rep.AddMember(ndSupportRecorderSmd, false);
#endif

#if defined(_SUPPORT_CLOUDSTORAGE_)
        rep.AddMember(ndSupportShortliveToken, true);
#endif
        if (rep.FindMember(ndRequestor, Transfer))
        {
            if (Transfer == "NVR")
            {
                NVRSupportAbility_t nvrAbility{};
                if (rep.FindMember(ndSupportDayNightParam, nValue))
                {
                    nvrAbility.support_camera_day_night_param = true;
                }
                MainThread::Instance()->m_mapNVRSid.emplace(sid, nvrAbility);
            }
        }

        if (!cpstFuncSwitch->Box485Enable && cpstFuncSwitch->IsRsDomeProduct)
        {
            rep.AddMember(ndSupportBox485, false);
        }
        
        rep.AddMember(ndSupportlogcollection, true);
        rep.AddMember(ndSupportTakeoverlinkage, true);
        rep.AddMember(ndIsSupportNewSchedule, true);
#ifdef __PLATFORM_NT9856X__
		rep.AddMember(ndIs56x, true);
#endif

#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
		rep.AddMember(ndIsSupportPanorama, true);
		rep.AddMember(ndIsSupportAutoCalibration,true);
#endif

#if defined(__PLATFORM_AX620__)
		rep.AddMember(ndIsAXIpc,true); 
#else
		rep.AddMember(ndIsAXIpc,false);
#endif
	
		#ifdef _SUPPORT_RS_CLOUD_
        if(ProductCategoryManage::Instance()->IsSupportCloud())
        {
            ReadOnlyparam_t stReadOnlyparam;
            if (pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam) == RS_TRUE)
            {
                Transfer.clear();
                if(dataHaveEndl(stReadOnlyparam.CloudId,sizeof(stReadOnlyparam.CloudId)))
                {
                    Transfer = stReadOnlyparam.CloudId;
                    rep.AddMember(ndCloudId, Transfer);
                }
                
                const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
                GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
                Transfer.clear();
                Transfer = pstConsumerInfo->user_email;
                rep.AddMember(ndCloudEmail, Transfer);

                unsigned int u32CodeLifespan = 0;
                int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
                if (s32CodeStatus == RsCloud::DynamicQRCode_S::Bound_E)
                {
                    rep.AddMember(ndCloudIsBound, true);
                }
                else
                {
                    rep.AddMember(ndCloudIsBound, false);
                }

                int state = RsCloud::Instance()->GetConnectState();
                rep.AddMember(ndCloudState, state);
            }
        }
		#endif
		
		const IpcSysJsonPara::RecoverPwd_Param_t *pstRecoverPwd = NULL;
		GetStructPtrM(pstRecoverPwd, IpcSysJsonPara::RecoverPwd_Param_t, IpcSysJsonPara::TYPE_RECOVERPWD);
		char compsalt[32] = {0};
		if((0 == atoi(user_name.c_str())) && pstRecoverPwd->_useCertificate && (memcmp(pstRecoverPwd->_salt, compsalt, sizeof(pstRecoverPwd->_salt)) == 0))
		{
			rep.AddMember(ndCertificateChange, true);
		}
		rep.AddMember(ndsupportdisarming, true); 
		rep.AddMember(ndDisarmNewAPI,true); 
        return rep.SetRespond(1);
    }

    void action_getDevicePage(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        std::string user_name = info->user;
        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        ApiObjectNode ndItem("");
        ApiObjectNode ndConfigMenu("config_menu");
        ApiArrayNode ndMainMenu("main", 0, 8);          
        ApiArrayNode ndSubMenu("sub", 0, 12);           
        ApiArrayNode ndPages("pages", 0, 20);           
        ApiRangeNode<string> ndSubPage("page", 0, 64);  
        ApiRangeNode<string> ndTitle("title", 0, 64);

#if defined(_SUPPORT_BEIJING_SMART_)
        string DevTransfer;
        const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
        GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
#endif
        hl::json::Value arrayMain(hl::json::kArrayType);

        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        string Transfer;

        /* main menu -- Channel */
        do
        {
            hl::json::Value objMain(hl::json::kObjectType);
            hl::json::Value arraySub(hl::json::kArrayType);

            // Transfer.clear();Transfer = "Channel";
            Transfer.clear();
            Transfer = "Display";
            rep.AddMember(ndTitle, Transfer, &objMain);

            /* sub menu -- Live */
            do
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Live";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Live */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "Live";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "chn_osd";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);

            /* sub menu -- Image Control */
            do
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Image Control";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Image Control */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "Image Control";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "chn_imgCtrl";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);

            /* sub menu -- Video Cover */
            if (MediaManage::HasChnSupportCover())
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Video Cover";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Video Cover */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "Video Cover";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "chn_videoCover";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            /* sub menu -- Video Paramters */
            do
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "VideoParamters";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Record */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Record";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "rec_param";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                /* sub page -- Mainstream */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Mainstream";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "stm_main";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                /* sub page -- Substream */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Substream";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "stm_sub";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                /* sub page -- MobileStream */
                if (MediaManage::HasChnSupportMobileStream())
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "ThirdStream";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "stm_mob";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }

/* sub page -- FourthStream */
#ifdef _SUPPORT_STREAM_FOURTH_
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "FourthStream";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "stm_fourth";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);
#endif

                /* sub menu -- Audio Setting */
                if (cpstFuncSwitch->AudioShowFlag)
                {
                    /* sub page -- Audio Setting */
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Audio";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "device_audio";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);

            /* sub menu -- Capture */
            if (cpstFuncSwitch->SupportImageSearch)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Capture";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Capture */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Capture";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "stm_capture";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            /* sub menu -- PTZ */
            if (cpstFuncSwitch->Box485Enable || cpstFuncSwitch->SupportMcuDome)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "PTZ";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- PTZ */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "PTZ";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "chn_ptz";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                /* sub page -- Scheduled Tasks */
                if (cpstFuncSwitch->SupportMcuDome)
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Scheduled Tasks";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "scheduled_ptz_tasks";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            rep.AddMember(ndSubMenu, ndItem, arraySub, &objMain);
            rep.AddMember(ndItem, objMain, &arrayMain);
        } while (0);

        /* main menu -- Storage */
        do
        {
            hl::json::Value objMain(hl::json::kObjectType);
            hl::json::Value arraySub(hl::json::kArrayType);

            Transfer.clear();
            Transfer = "Storage";
            rep.AddMember(ndTitle, Transfer, &objMain);

            /* sub menu -- Schedule */
            if (cpstFuncSwitch->RecToFileEnable)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Schedule";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Record Schedule */
                if (cpstFuncSwitch->RecToFileEnable)
                {
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Record";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "schedules_rec_cloud";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);
                }
                
#ifdef _SUPPORT_SDCAPTURE_
                /* sub page --Capture Schedule */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Capture";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "schedules_capture_cloud";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);
#endif
                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            /* sub menu -- Disk */
            if (cpstFuncSwitch->RecToFileEnable)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Disk";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Disk */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "Disk";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "storage_disk";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            /* sub menu -- Cloud */
            if (cpstFuncSwitch->DropBoxEnable)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Cloud";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Cloud */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "Cloud";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "storage_cloud";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            /* sub menu -- FTP */
            if (cpstFuncSwitch->FtpEnable)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "FTP";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- FTP */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "FTP Configuration";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "net_ftp";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            rep.AddMember(ndSubMenu, ndItem, arraySub, &objMain);
            rep.AddMember(ndItem, objMain, &arrayMain);
        } while (0);

        /* main menu -- Alarm */
        do
        {
            hl::json::Value objMain(hl::json::kObjectType);
            hl::json::Value arraySub(hl::json::kArrayType);
			if (!cpstFuncSwitch->u8IOAlarmInNum && !cpstFuncSwitch->u8IOAlarmOutNum && \
				!cpstFuncSwitch->FloodLightFlag && !cpstFuncSwitch->SMDFloodLightFlag && \
                !cpstFuncSwitch->RedBlueLightEnable && !cpstFuncSwitch->AudioAlarmFlag && \
                !cpstFuncSwitch->EmailEnable && !cpstFuncSwitch->SupportInprivateMode)
            {
				break;
            }

            Transfer.clear();
            Transfer = "Alarm";
            rep.AddMember(ndTitle, Transfer, &objMain);

            /* sub menu --  IO*/
            if (cpstFuncSwitch->u8IOAlarmInNum || cpstFuncSwitch->u8IOAlarmOutNum)
            {
                do
                {
                    hl::json::Value objsub(hl::json::kObjectType);
                    hl::json::Value arrayPages(hl::json::kArrayType);

                    Transfer.clear();
                    Transfer = "IO";
                    rep.AddMember(ndTitle, Transfer, &objsub);

                     if (cpstFuncSwitch->u8IOAlarmInNum)
                     {
                        /* sub page -- IO Configuration */
                        do
                        {
                            hl::json::Value objItem(hl::json::kObjectType);
                            Transfer.clear();
                            Transfer = "Alarm Input";
                            rep.AddMember(ndTitle, Transfer, &objItem);
                            Transfer.clear();
                            Transfer = "alarm_input";
                            rep.AddMember(ndSubPage, Transfer, &objItem);
                            rep.AddMember(ndItem, objItem, &arrayPages);
                        } while (0);
                     }
                   
                    if (cpstFuncSwitch->u8IOAlarmOutNum)
                    {
                        /* sub page -- Alarm Output */
                        do
                        {
                            hl::json::Value objItem(hl::json::kObjectType);
                            Transfer.clear();
                            Transfer = "Alarm Output";
                            rep.AddMember(ndTitle, Transfer, &objItem);
                            Transfer.clear();
                            Transfer = "alarm_output";
                            rep.AddMember(ndSubPage, Transfer, &objItem);
                            rep.AddMember(ndItem, objItem, &arrayPages);
                        } while (0);

                    }

                    rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                    rep.AddMember(ndItem, objsub, &arraySub);
                } while (0);
            }
#ifdef _SUPPORT_COMBINED_ALARM_
            /* sub menu --  Combination Alarm*/
            do
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Combination Alarm";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Siren */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Combination Alarm";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "alarm_combination";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);
#endif

            /* sub menu --  Deterrences*/
            if (cpstFuncSwitch->FloodLightFlag || cpstFuncSwitch->SMDFloodLightFlag || cpstFuncSwitch->RedBlueLightEnable)
            {
                do
                {
                    hl::json::Value objsub(hl::json::kObjectType);
                    hl::json::Value arrayPages(hl::json::kArrayType);

                    Transfer.clear();
                    Transfer = "FloodLight";
                    rep.AddMember(ndTitle, Transfer, &objsub);

                    /* sub page -- Deterrences */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "FloodLight";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "chn_floodlight";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                    rep.AddMember(ndItem, objsub, &arraySub);
                } while (0);
            }

            /* sub menu --  Siren*/
            if (cpstFuncSwitch->AudioAlarmFlag)
            {
                do
                {
                    hl::json::Value objsub(hl::json::kObjectType);
                    hl::json::Value arrayPages(hl::json::kArrayType);

                    Transfer.clear();
                    Transfer = "Siren";
                    rep.AddMember(ndTitle, Transfer, &objsub);

                    /* sub page -- Siren */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Voice Alarm";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "chn_siren_cloud";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                    rep.AddMember(ndItem, objsub, &arraySub);
                } while (0);
            }

/* sub menu --  VoiceTest Alarm*/
#if defined(_SUPPORT_COLLECTVOICE_)
            if (MainThread::Instance()->m_bRSTestVoice)
            {
                if (cpstFuncSwitch->AudioAlarmFlag)
                {
                    do
                    {
                        hl::json::Value objsub(hl::json::kObjectType);
                        hl::json::Value arrayPages(hl::json::kArrayType);

                        Transfer.clear();
                        Transfer = "VoiceTest Alarm";
                        rep.AddMember(ndTitle, Transfer, &objsub);

                        /* sub page -- VoiceTest Alarm */
                        do
                        {
                            hl::json::Value objItem(hl::json::kObjectType);
                            Transfer.clear();
                            Transfer = "VoiceTest Alarm";
                            rep.AddMember(ndTitle, Transfer, &objItem);
                            Transfer.clear();
                            Transfer = "alarm_testvoice";
                            rep.AddMember(ndSubPage, Transfer, &objItem);
                            rep.AddMember(ndItem, objItem, &arrayPages);
                        } while (0);

                        rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                        rep.AddMember(ndItem, objsub, &arraySub);
                    } while (0);
                }
            }
#endif
#if 0
            /* sub menu --  Soud Detection*/
            do
            {
            	if(!pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
					break;
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Sound Detection";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Sound Detection */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Sound Detection";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "chn_sound_detection";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);

            /* sub menu --  Occlusion Detection */
#if 0 //def _SUPPORT_INT_V3_
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD) && \
            pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable == RS_FALSE)
            {
                do
                {
                    hl::json::Value objsub(hl::json::kObjectType);
                    hl::json::Value arrayPages(hl::json::kArrayType);

                    Transfer.clear();
                    Transfer = "Occlusion Detection";
                    rep.AddMember(ndTitle, Transfer, &objsub);

                    /* sub page -- Occlusion Detection */
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD) &&\
                 pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable == RS_FALSE)
				{

                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Occlusion Detection";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "chn_occlusion_detection";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);
                }
                    rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                    rep.AddMember(ndItem, objsub, &arraySub);
                } while (0);
            }
#endif
#endif
			do
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);
                Transfer.clear();
                Transfer = "Disarming";
                rep.AddMember(ndTitle, Transfer, &objsub);
                
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Disarming";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "disarming";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);
                 
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Schedule Disarming";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "schedule_disarming";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);
                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);
            rep.AddMember(ndSubMenu, ndItem, arraySub, &objMain);
            rep.AddMember(ndItem, objMain, &arrayMain);
        } while (0);

#if defined(_SUPPORT_INT_V3_)
        /* main menu -- Event */
        if ((CIntelligent::Instance()->HasChnSupportAiInt() || cpstFuncSwitch->SupportRSD) ||
            ((pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable == RS_TRUE) &&
             CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_MD)))
        {
            hl::json::Value objMain(hl::json::kObjectType);
            hl::json::Value arraySub(hl::json::kArrayType);

            /* sub menu -- Event */
            Transfer.clear();
            Transfer = "Event";
            rep.AddMember(ndTitle, Transfer, &objMain);

            do
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Event Settings";
                rep.AddMember(ndTitle, Transfer, &objsub);

                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "Event";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "chn_smart";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);
                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);

            /* sub menu -- Recognition */
#ifdef __PLATFORM_NT9853X__
            if (RS_FALSE == pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
#endif
            {
#if !defined(_SDK_SC338Q_64M_)
            if (cpstFuncSwitch->SupportAIv2Analisys &&
                ((CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD) &&
                  CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR)) ||
                 CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD)) && 
				 (info->session_id != PASSTHOUGH_SID))
            {
                hl::json::Value objsub(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "List Management";
                rep.AddMember(ndTitle, Transfer, &objsub);

                    hl::json::Value arrayPages(hl::json::kArrayType);
                    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD) &&
                        CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Database Management";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "ai_database_management";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    }

                    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "License Plate Management";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "ai_license_plate_management";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    }

                    rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                    rep.AddMember(ndItem, objsub, &arraySub);
                }
#endif

#if !defined(__PLATFORM_NT9856X__)
            /* sub menu -- Statistics */
            if (cpstFuncSwitch->SupportAIv2Analisys &&
                (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD) ||
                 CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD) ||
                 CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC) ||
                CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_HEATMAP)) && 
				(info->session_id != PASSTHOUGH_SID))
            {
                hl::json::Value objsub(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "Statistics Analysis";
                rep.AddMember(ndTitle, Transfer, &objsub);

                    hl::json::Value arrayPages(hl::json::kArrayType);

                    /* sub page -- Face Detection */
                    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD) &&
                        CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "FR";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "ai_fd_statistics";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    }

                    /* sub page -- Human&Vehicle Detection */
                    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD) ||
                        CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID) ||
                        CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "PD&VD";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "ai_pvd_statistics";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    }

                    /* sub page -- Cross Counting */
                    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "CC";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "ai_cc_statistics";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    }

                    /* sub page -- Heat Map */
                    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_HEATMAP))
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "HM";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "ai_hm_statistics";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    }

                    rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                    rep.AddMember(ndItem, objsub, &arraySub);
                }
#endif
            }

            rep.AddMember(ndSubMenu, ndItem, arraySub, &objMain);
            rep.AddMember(ndItem, objMain, &arrayMain);
        }
#endif

        /* main menu -- Network */
        do
        {
            hl::json::Value objMain(hl::json::kObjectType);
            hl::json::Value arraySub(hl::json::kArrayType);

            Transfer.clear();
            Transfer = "Network";
            rep.AddMember(ndTitle, Transfer, &objMain);

            /* sub menu -- General */
            do
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Net General";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- General */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "General";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "net_general";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

/* sub page -- PPPoE */
#if !defined(_SDK_FLASH_8M_) && !defined(__PLATFORM_MTK_SSC335X__) && !defined(__PLATFORM_NT9856X__)
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "PPPOE";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "net_pppoe";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);
#endif

                /* sub page -- Wireless */
				#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
                if (cpstFuncSwitch->WifiEnable || cpstFuncSwitch->WirelessEnable || cpstFuncSwitch->SupportWifiOn56x)
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Wireless";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "net_wireless";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }
				#endif    

/* sub page -- Snmp */
#ifdef _SUPPORT_SNMPD_
                if (cpstFuncSwitch->SnmpEnable)
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "SNMP";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "net_snmp";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }
#endif

                /* sub page -- IEEE8021X */
#ifdef _SUPPORT_NETWORK_IEEE8021X_
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "ieee8021x";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "net_ieee8021x";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);
#endif

                /* sub page -- Port Configuration */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Port Configuration";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "net_port_conf";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);

            /* sub page -- Cloud Service */
#ifndef _SUPPOR_CERTIFICATIONS_
    #ifdef _SUPPORT_RS_CLOUD_
            if(ProductCategoryManage::Instance()->IsSupportCloud())
            {
                do
                {
                    hl::json::Value objsub(hl::json::kObjectType);
                    hl::json::Value arrayPages(hl::json::kArrayType);

                    Transfer.clear();
                    Transfer = "Cloud Service";
                    rep.AddMember(ndTitle, Transfer, &objsub);

                    /* sub page -- Cloud Service */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Cloud Service Configuration";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "net_cloud_service";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                    rep.AddMember(ndItem, objsub, &arraySub);
                } while (0);
            }
    #endif
#endif
            /* sub menu -- Email */
            if (cpstFuncSwitch->EmailEnable)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Email";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Email Configuration */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Email Configuration";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "net_email";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                /* sub page -- Email Schedule */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Email Schedule";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "schedules_email_cloud";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            /* sub menu -- RTSP */
            if (cpstFuncSwitch->RtspEnable)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "RTSP";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- RTSP */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "RTSP Configuration";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "net_rtsp";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            /* sub menu -- DDNS */
            if (cpstFuncSwitch->DdnsEnable)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "DDNS";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- DDNS */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "DDNS Configuration";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "net_ddns";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            /* sub menu -- HTTPS */
            if (cpstFuncSwitch->HttpsEnable)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "HTTPS";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- HTTPS */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "HTTPS";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "net_https";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            /* sub menu -- IP Filter */
            if (cpstFuncSwitch->IPFilterFlag)
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "IP FILTER";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- IP Filter */
                hl::json::Value objItem(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "IP FILTER";
                rep.AddMember(ndTitle, Transfer, &objItem);
                Transfer.clear();
                Transfer = "net_ipFilter";
                rep.AddMember(ndSubPage, Transfer, &objItem);
                rep.AddMember(ndItem, objItem, &arrayPages);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

#if defined(_SUPPORT_RTMP_) || defined(_SUPPORT_EVENTPUSH_) || defined(_SUPPORT_NETWORK_GB28181_)
            /* sub menu -- Platform Access */
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Platform Access";
                rep.AddMember(ndTitle, Transfer, &objsub);
/* sub page -- RTMP */
#ifdef _SUPPORT_RTMP_
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "RTMP";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "net_rtmp";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);
#endif

/* sub page -- Event Push */
#ifdef _SUPPORT_EVENTPUSH_
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Event Push";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "alarm_event_push";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);
#endif

/* sub page -- GB2181 */
#ifdef _SUPPORT_NETWORK_GB28181_
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "T28181 Config";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "net_gb28181";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);
#endif
                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }
#endif
            rep.AddMember(ndSubMenu, ndItem, arraySub, &objMain);
            rep.AddMember(ndItem, objMain, &arrayMain);
        } while (0);

        /* main menu -- Access System */
#ifdef __PLATFORM_NT9853X__
        if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
        {
                hl::json::Value objMain(hl::json::kObjectType);
                hl::json::Value arraySub(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "AccessSystem";
                rep.AddMember(ndTitle, Transfer, &objMain);

                /* sub page -- Access Control */
                do
                {
                    hl::json::Value objsub(hl::json::kObjectType);
                    hl::json::Value arrayPages(hl::json::kArrayType);

                    Transfer.clear();
                    Transfer = "Access Control";
                    rep.AddMember(ndTitle, Transfer, &objsub);

                    /* sub page -- Authentication Settings */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Authentication Settings";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "acc_authentication_settings";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    /* sub page -- Door Parameters */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Door Parameters";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "acc_door_parameters";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    /* sub page -- RS-485 */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "RS-485";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "acc_rs_485";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    /* sub page -- Wiegand Settings */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Wiegand Settings";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "acc_wiegand_settings";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                    rep.AddMember(ndItem, objsub, &arraySub);
                } while (0);

                /* sub menu -- User */
                do
                {
                    hl::json::Value objsub(hl::json::kObjectType);
                    hl::json::Value arrayPages(hl::json::kArrayType);

                    Transfer.clear();
                    Transfer = "User";
                    rep.AddMember(ndTitle, Transfer, &objsub);

                    /* sub page -- User Infomation */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "User Information";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "acc_user_information";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    /* sub page -- User Managerment */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "User Managerment";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "acc_user_managerment";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                    rep.AddMember(ndItem, objsub, &arraySub);
                } while (0);

                /* sub menu -- Card Settings */
                do
                {
                    hl::json::Value objsub(hl::json::kObjectType);
                    hl::json::Value arrayPages(hl::json::kArrayType);

                    Transfer.clear();
                    Transfer = "Card Settings";
                    rep.AddMember(ndTitle, Transfer, &objsub);

                    /* sub page -- Card Type */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Card Type";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "acc_card_type";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    /* sub page -- Card No. Auth. Settings */
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Card No. Auth. Settings";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "acc_card_settings";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    } while (0);

                    rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                    rep.AddMember(ndItem, objsub, &arraySub);
                } while (0);
            
                rep.AddMember(ndSubMenu, ndItem, arraySub, &objMain);
                rep.AddMember(ndItem, objMain, &arrayMain);
        }
#endif

        /* main menu -- System */
        do
        {
            hl::json::Value objMain(hl::json::kObjectType);
            hl::json::Value arraySub(hl::json::kArrayType);

            Transfer.clear();
            Transfer = "System";
            rep.AddMember(ndTitle, Transfer, &objMain);

            /* sub menu -- General */
            do
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Sys General";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Date and Time */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Date and Time";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sys_date_ntp";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);
                /* sub page -- Daylight Saving Time */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Daylight Saving Time";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sys_dst";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);

            /* sub menu -- Multi-User */
            do
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                /* sub page -- Multi-User or Sub-User */
                if (UserManage::checkAdminUser(user_name.c_str()))
                {
                    Transfer.clear();
                    Transfer = "Multi-User";
                    rep.AddMember(ndTitle, Transfer, &objsub);

                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Multi-User";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sys_user";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }
                else
                {
                    Transfer.clear();
                    Transfer = "Sub-User";
                    rep.AddMember(ndTitle, Transfer, &objsub);

                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Sub-User";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sys_sub_user";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);

            /* sub menu -- Maintenance */
            do
            {
                hl::json::Value objsub(hl::json::kObjectType);
                hl::json::Value arrayPages(hl::json::kArrayType);

                Transfer.clear();
                Transfer = "Maintenance";
                rep.AddMember(ndTitle, Transfer, &objsub);

                /* sub page -- Log */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Log";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sys_maint_log";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                /* sub page -- Load Default */
                if (UserManage::checkAdminUser(user_name.c_str()))
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Sys Load Default";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sys_load_default_cloud";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }

                /* sub page -- Upgrade */
                if (UserManage::checkAdminUser(user_name.c_str()))
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_PG)
                    {
                        Transfer = "Firmware Flashing";
                    }
                    else
                    {
                        Transfer = "Sys Upgrade";
                    }
                    
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sys_upgrade";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }

                /* sub page -- Parameter Management */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Sys Parameter Management";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sys_param_mgt";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                /* sub page -- Auto Reboot */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Sys Auto Reboot";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sys_auto_reboot";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

#if 0 
                
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();Transfer = "Sys Recover Password";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();Transfer = "sys_recover_password";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }while(0);
#endif
#if 0
				if(cpstFuncSwitch->SupportDefogFan)
				{
					/* sub page -- Defogging fan */
					do
					{
						hl::json::Value objItem(hl::json::kObjectType);
						Transfer.clear();Transfer = "Sys Defogging Fan";
						rep.AddMember(ndTitle, Transfer, &objItem);
						Transfer.clear();Transfer = "sys_defogging_fan";
						rep.AddMember(ndSubPage, Transfer, &objItem);
						rep.AddMember(ndItem, objItem, &arrayPages);
					}while(0);
				}
#endif
#ifndef _SDK_NT98566_F16M_
                /* sub page -- Developer mode */
                do
                {
                    if (UserManage::checkAdminUser(user_name.c_str()))
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();
                        Transfer = "Sys Developer Mode";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();
                        Transfer = "sys_developer_mode";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    }
                } while (0);
#endif

                /* sub menu --  Sensor Degug*/
                if(SensorManage::Instance()->IsWebShowDebugPage())
                {
                    do
                    {
                        hl::json::Value objItem(hl::json::kObjectType);
                        Transfer.clear();Transfer = "Sys Sensor Debug";
                        rep.AddMember(ndTitle, Transfer, &objItem);
                        Transfer.clear();Transfer = "sys_sensor_debug";
                        rep.AddMember(ndSubPage, Transfer, &objItem);
                        rep.AddMember(ndItem, objItem, &arrayPages);
                    }while(0);
                }

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            } while (0);

            {
                /* Information subMenu */
                hl::json::Value objsub(hl::json::kObjectType);
                Transfer.clear();
                Transfer = "Information";
                rep.AddMember(ndTitle, Transfer, &objsub);

                hl::json::Value arrayPages(hl::json::kArrayType);
                {
                    /* Information Page */
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Information";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sysInfo_base";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                }

                /* sub page -- Privacy Statement */
                do
                {
                    hl::json::Value objItem(hl::json::kObjectType);
                    Transfer.clear();
                    Transfer = "Privacy Statement";
                    rep.AddMember(ndTitle, Transfer, &objItem);
                    Transfer.clear();
                    Transfer = "sys_pricacy_statement";
                    rep.AddMember(ndSubPage, Transfer, &objItem);
                    rep.AddMember(ndItem, objItem, &arrayPages);
                } while (0);

                rep.AddMember(ndPages, ndItem, arrayPages, &objsub);
                rep.AddMember(ndItem, objsub, &arraySub);
            }

            rep.AddMember(ndSubMenu, ndItem, arraySub, &objMain);
            rep.AddMember(ndItem, objMain, &arrayMain);
        } while (0);

        rep.AddMember(ndMainMenu, ndItem, arrayMain);

        return rep.SetRespond(1);
    }

    void GetChannelAbility(int s32Chn, AutoReply &rep, hl::json::Value &item)
    {
        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        ApiArrayNode ndAbility("ability", 0, 23);
        ApiArrayNode ndIntelligentAbility("intelligent_ability", 0, 12);
        ApiFixedNode<string, 35> ndAbilityItem("", list_of("FaceAlarm")("BehicleAlarm")("Fisheye")("Binoculars")("Floodlight")\
															("AudioAlarm")("TalkHalf")("TalkFull")("Speaker")("Loud")\
															("Ptz")("NewPtz")("Iris")("HkPtz")("Mainstream")\
															("Substream")("Mobilestream")("Color")("Fourthstream")("Ptz_3D")\
															("IntelligentSwitch")("Pir")("Cover")("RedBlueLight")("Eventstream")\
															("AIMutex")("MutexRelation")("SpotMeasurement")("PrivacyProtection")("RedBlueLightDisable")\
															("FloodlightDisable")("RegionFocus")("FisheyeHwDecode")("DoorControlStatus")("PreviewCalibration"), false, 0);
        ApiFixedNode<string, 18> ndIntelligentAbilityItem("", list_of("PID")("LCD")("SOD")("CrossCount")("HeatMap")("PVD")("FD")("AttributeDetect")("CrowdDensity")("QD")("LPD")("RSD")("Intrusion")("RegionEntrance")("RegionExiting")("FireDetect")("TempMeas")("MULTITYPE"), false, 0);

        ApiRangeNode<int> ndAlarmInNum("alarm_in_num", 0, cpstFuncSwitch->u8IOAlarmInNum);
        ApiRangeNode<int> ndAlarmOutNum("alarm_out_num", 0, cpstFuncSwitch->u8IOAlarmOutNum);
        ApiNode<bool> ndNotSupportMotion("not_support_motion");

        ApiNode<bool> ndMainSound("Mainstream");
        ApiNode<bool> ndSubSound("Substream");
        ApiNode<bool> ndMobSound("Mobilestream");
        ApiObjectNode ndsoundDisable("live_sound_disable");
		ApiNode<bool> ndSupportRotateRuleDirect("support_rotation_change_direction_of_rules");

        hl::json::Value arrAbility(hl::json::kArrayType);
        hl::json::Value arrIntelligentAbility(hl::json::kArrayType);

        rep.AddMember(ndAbilityItem, 14, &arrAbility);
        rep.AddMember(ndAbilityItem, 15, &arrAbility);

        const IpcSysJsonPara::MobileStreamParam_t *pMobileStream = NULL;
        GetStructPtrM(pMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
        const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
        GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
        const IpcSysJsonPara::MainStreamParam_t *pstMainStreamEffect = NULL;
        GetStructPtrM(pstMainStreamEffect, IpcSysJsonPara::MainStreamParam_t,
                      MediaManage::Instance()->GetAlarmStreamState() ? IpcSysJsonPara::TYPE_STREAM_ALARM
                                                                     : IpcSysJsonPara::TYPE_STREAM_MAIN);

        if (MediaManage::IsChnSupportMobileStream(s32Chn) && pMobileStream[s32Chn].VideoSwtich)
        {
            rep.AddMember(ndAbilityItem, 16, &arrAbility);
        }

#ifdef _SUPPORT_STREAM_FOURTH_
        const IpcSysJsonPara::MobileStreamParam_t *pFourthStream = NULL;
        GetStructPtrM(pFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
        if (pFourthStream[s32Chn].VideoSwtich == SWITCH_ON)
        {
            rep.AddMember(ndAbilityItem, 18, &arrAbility);
        }
#endif

        
        rep.AddMember(ndAbilityItem, 17, &arrAbility);

        if (cpstFuncSwitch->FishEyeEnable || cpstFuncSwitch->FishEyeResolutionEnable)
        {
            rep.AddMember(ndAbilityItem, 2, &arrAbility);
        }

        if (cpstFuncSwitch->FloodLightFlag || cpstFuncSwitch->SMDFloodLightFlag)
        {
            const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
            GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

            
            if ((cpstFuncSwitch->SupportFullColorMode && pCamera[s32Chn].ImageSetting == 1) ||
                (cpstFuncSwitch->SupportFullColorMode == RS_FALSE))
            {
                rep.AddMember(ndAbilityItem, 4, &arrAbility);
            }
            
            if (cpstFuncSwitch->SupportFullColorMode && pCamera[s32Chn].ImageSetting != 1)
            {
                #if !defined(__PLATFORM_AX620__)
                rep.AddMember(ndAbilityItem, 30, &arrAbility);
                #endif
            }
        }

        if (cpstFuncSwitch->AudioAlarmFlag)
        {
            rep.AddMember(ndAbilityItem, 5, &arrAbility);
        }

#if (MAX_CHN_NUM == 1) 
        if (cpstFuncSwitch->DualTalkEnable)
        {
            rep.AddMember(ndAbilityItem, 6, &arrAbility);
        }
#endif

        if (cpstFuncSwitch->IsRsDomeProduct)
        {
            rep.AddMember(ndAbilityItem, 10, &arrAbility);
            rep.AddMember(ndAbilityItem, 31, &arrAbility);
        }
        else
        {
        	#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
			rep.AddMember(ndAbilityItem, 10, &arrAbility);
			#else
            if (cpstFuncSwitch->ZoomFocusEnable)
            {
                rep.AddMember(ndAbilityItem, 10, &arrAbility);
                rep.AddMember(ndAbilityItem, 31, &arrAbility);
            }
			#endif
        }

        
        // rep.AddMember(ndAbilityItem, 19, &arrAbility);
#ifdef _SUPPORT_INT_V3_
        if (cpstFuncSwitch->IntCrossEnable)
        {
            rep.AddMember(ndAbilityItem, 20, &arrAbility);
        }
#endif

        if (cpstFuncSwitch->PirEnable)
        {
            rep.AddMember(ndAbilityItem, 21, &arrAbility);
        }
        rep.AddMember(ndAbilityItem, 22, &arrAbility);

        if (cpstFuncSwitch->RedBlueLightEnable)
        {
            const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
            GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
            
            if ((cpstFuncSwitch->SupportFullColorMode) ||
                (cpstFuncSwitch->SupportFullColorMode == RS_FALSE))
            {
                rep.AddMember(ndAbilityItem, 23, &arrAbility);
            }
        }

        if (cpstFuncSwitch->AlarmStreamEnable)
        {
            rep.AddMember(ndAbilityItem, 24, &arrAbility);
        }

        if (pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
        {
            rep.AddMember(ndAbilityItem, 26, &arrAbility);
        }

#ifdef _SUPPORT_THERMAL_
        const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
        GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);
        if (s32Chn >= MAX_OPTICAL_CHN_NUM &&
            pstMeasureParam->ChnSwitch &&
            pstMeasureParam->SpotMeasurementSwitch)
        {
            rep.AddMember(ndAbilityItem, 27, &arrAbility); 
        }
#endif

		if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
        {
            rep.AddMember(ndAbilityItem, 28, &arrAbility);
        }

#ifdef __PLATFORM_NT9853X__
        if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
        {
            rep.AddMember(ndAbilityItem, 32, &arrAbility);
        }
        if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
        {
            rep.AddMember(ndAbilityItem, 33, &arrAbility);
            rep.AddMember(ndAbilityItem, 34, &arrAbility);
        }
#endif
		
#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn))
        {
            rep.AddMember(ndAbilityItem, 25, &arrAbility);
        }
        if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_MD))
        {
            rep.AddMember(ndNotSupportMotion, true, &item);
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_PID))
        {
            rep.AddMember(ndIntelligentAbilityItem, 0, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LCD))
        {
            rep.AddMember(ndIntelligentAbilityItem, 1, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_SOD))
        {
            rep.AddMember(ndIntelligentAbilityItem, 2, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CC))
        {
            rep.AddMember(ndIntelligentAbilityItem, 3, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_HEATMAP))
        {
            rep.AddMember(ndIntelligentAbilityItem, 4, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLPD))
        {
            rep.AddMember(ndIntelligentAbilityItem, 5, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLFD))
        {
            rep.AddMember(ndIntelligentAbilityItem, 6, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_FR))
        {
            rep.AddMember(ndIntelligentAbilityItem, 7, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CD))
        {
            rep.AddMember(ndIntelligentAbilityItem, 8, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_QD))
        {
            rep.AddMember(ndIntelligentAbilityItem, 9, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD))
        {
            rep.AddMember(ndIntelligentAbilityItem, 10, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_INTRUSION))
        {
            rep.AddMember(ndIntelligentAbilityItem, 12, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONENTRANCE))
        {
            rep.AddMember(ndIntelligentAbilityItem, 13, &arrIntelligentAbility);
        }
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONEXITING))
        {
            rep.AddMember(ndIntelligentAbilityItem, 14, &arrIntelligentAbility);
        }
#ifdef _SUPPORT_THERMAL_
        if (s32Chn >= MAX_OPTICAL_CHN_NUM)
        {
            rep.AddMember(ndIntelligentAbilityItem, 15, &arrIntelligentAbility); 
            rep.AddMember(ndIntelligentAbilityItem, 16, &arrIntelligentAbility); 
        }
#endif
        if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_MULTITYPE))
        {
            rep.AddMember(ndIntelligentAbilityItem, 17, &arrIntelligentAbility);
        }

#endif
#ifdef _SUPPORT_THERMAL_
        if (s32Chn < MAX_OPTICAL_CHN_NUM)
#endif
        {
            if (cpstFuncSwitch->SupportRSD)
            {
                rep.AddMember(ndIntelligentAbilityItem, 11, &arrIntelligentAbility);
            }
        }

        rep.AddMember(ndAbility, arrAbility, &item);

#ifdef _SUPPORT_INT_V3_
        if (!pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable)
        {
            rep.AddMember(ndIntelligentAbility, arrIntelligentAbility, &item);
        }
#endif

        if (cpstFuncSwitch->u8IOAlarmInNum)
            rep.AddMember(ndAlarmInNum, cpstFuncSwitch->u8IOAlarmInNum, &item);
        if (cpstFuncSwitch->u8IOAlarmOutNum)
            rep.AddMember(ndAlarmOutNum, cpstFuncSwitch->u8IOAlarmOutNum, &item);

        if (cpstFuncSwitch->AudioShowFlag)
        {
            hl::json::Value objSound(hl::json::kObjectType);
            rep.AddMember(ndMainSound, pstMainStreamEffect[s32Chn].AudioSwitch ? false : true, &objSound);
            rep.AddMember(ndSubSound, pstSubStream[s32Chn].AudioSwitch ? false : true, &objSound);
            if (MediaManage::IsChnSupportMobileStream(s32Chn))
                rep.AddMember(ndMobSound, pMobileStream[s32Chn].AudioSwitch ? false : true, &objSound);
            rep.AddMember(ndsoundDisable, objSound, &item);
        }
		rep.AddMember(ndSupportRotateRuleDirect, false, &item);
    }

    void action_getChannelInfo(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        std::string user_name = info->user;
        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        ApiObjectNode ndObjItem("");
        ApiArrayNode ndChannelInfo("channel_param", 0, MAX_CHN_NUM);
        ApiFixedNode<string, 5> ndConnectStatus("connect_status", list_of("NotConfigured")("Online")("Offline")("Sleep")("Privacy_Mode"), list_of(0)(1)(2)(3)(4));
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        ApiRangeNode<string> ndChannelName("channel_name", 0, 32);
        ApiRangeNode<string> ndChannelAlias("channel_alias", 0, 8);
        ApiRangeNode<int> ndAlarmInNum("alarm_in_num", 0, MAX_ALARMIO_GROUPNUM);
        ApiRangeNode<int> ndAlarmOutNum("alarm_out_num", 0, MAX_ALARMIO_GROUPNUM);
		ApiNode<bool> ndPreviewPermission("preview_permission");

		const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
		
        for (int ch = ndChannelInfo.GetMinSize(); ch != ndChannelInfo.GetMaxSize(); ++ch)
        {
            if (ch >= GetMaxChnNum())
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

            hl::json::Value &channelItem = rep.AddItemsMemberRange(ndObjItem, pChannelInfo);
            rep.AddMember(ndChannel, ch, &channelItem);
#ifdef _SUPPORT_PIC_PRIVACY_
			if(pstOsdParam[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch)
			{
                rep.AddMember(ndConnectStatus, 4, &channelItem);
			}
			else
#endif
			{
				rep.AddMember(ndConnectStatus, 1, &channelItem);
			}
            
			const IpcSysJsonPara::UserParam_t *pUserParam = NULL;
            GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
            rep.AddMember(ndPreviewPermission, UserManage::canPreview(atoi(user_name.c_str()), -1), &channelItem);

            string Transfer;
            const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
            GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
            Transfer = pstOsdParam[ch][OSD_CHN_NAME].Content;
            rep.AddMember(ndChannelName, Transfer, &channelItem);
            
            GetChannelAbility(ch, rep, channelItem);
        }

        return rep.SetRespond(1);
    }

    void action_getMutexParam(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        std::string user_name = info->user;
        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        ApiArrayNode ndCloudVideoIsUsed("cloud_video_is_used", 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndCloudVideoItem("", 0, 1);
        ApiRangeNode<int> ndMaxCloudVideoUploadNum("max_cloud_video_upload_num", 1, 1);

        const IpcSysJsonPara::CloudStorageParam_t *pstCloudParam = NULL;
        GetStructPtrM(pstCloudParam, IpcSysJsonPara::CloudStorageParam_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD);

        hl::json::Value arrCloudVideo(hl::json::kArrayType);
        for (int ch = 0; ch < MAX_CHN_NUM; ++ch)
        {
            if (pstCloudParam->MotionSwitch == 1)
            {
                rep.AddMember(ndCloudVideoItem, 1, &arrCloudVideo);
            }
            else if (pstCloudParam->CloudEmail.EmailSwitch == 1)
            {
                rep.AddMember(ndCloudVideoItem, 1, &arrCloudVideo);
            }
            else if (pstCloudParam->CloudFtp.FtpSwitch == 1)
            {
                rep.AddMember(ndCloudVideoItem, 1, &arrCloudVideo);
            }
            else
            {
                rep.AddMember(ndCloudVideoItem, 0, &arrCloudVideo);
            }
        }

        rep.AddMember(ndCloudVideoIsUsed, ndCloudVideoItem, arrCloudVideo);
        rep.AddMember(ndMaxCloudVideoUploadNum, 1);

        return rep.SetRespond(1);
    }

    void action_setCloudAccesstoken(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
            printJson(*v);
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        AutoReply rep(*v, handle, user_name, remoteip);

#if defined(_SUPPORT_CLOUDSTORAGE_)
        /* old web and mobile */
        ApiRangeNode<string> accesstokenNode("accesstoken", 0, 256);
        std::vector<char> accToken(256, 0);

        /* new web */
        ApiRangeNode<string> codeNode("code", 0, 512);
        std::vector<char> code(256, 0);

        /* new mobile */
        ApiRangeNode<string> ndClient("client", 0, 16);
        ApiObjectNode ndencAppSecret("enc_app_secret");
        ApiRangeNode<string> ndrefreshToken("refresh_token", 0, 512);
        ApiRangeNode<string> ndAppKey("app_key", 0, 64);
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        char client[16] = {0};
        char appkey[32] = {0};
        std::vector<char> refreshToken(512, 0);
        string appsecret;

        /*     dropbox  ：    web         ，
 
 
 
         */
        bool bFind1 = rep.FindMember(codeNode, code.data(), code.size(), v);
        bool bFind2 = rep.FindMember(accesstokenNode, accToken.data(), accToken.size(), v);
        bool bFind3 = rep.FindMember(ndrefreshToken, refreshToken.data(), refreshToken.size(), v);
        if (false == bFind1 && false == bFind2 && false == bFind3)
        {
            return rep.SetRespond(0, "The request error: no accesstoken or refreshToken or code!");
        }

        IpcSysJsonPara::NewCloudStorage_t stNewCloudStorage;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stNewCloudStorage);
         
        if (rep.FindMember(ndClient, client, sizeof(client), v)) 
        {
            if (strcmp(client, "mobile") == 0)
            {
                if (false == bFind3)
                {
                    DEBUG("Not found refreshToken!!!");
                }

                if (!rep.FindMember(ndAppKey, appkey, sizeof(appkey), v))
                {
                    DEBUG("Not found appkey!!!");
                }

                bool bFind4 = false;
                const hl::json::Value &objInfo = rep.FindMember(ndencAppSecret, bFind4, v);
                if (bFind4 && objInfo.IsObject())
                {
                    string Transfer, peer_key;
                    RS_S32 nValue = -1;

                    if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) && rep.FindMember(ndPeerKey, peer_key, &objInfo))
                    {
                        
                        if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, appsecret) && appsecret.size())
                        {
                            // DBG_PRINT(LEVEL_ERR, "appsecret:%s.\n",appsecret.c_str());
                        }
                        else
                        {
                            Transfer = "< " + (ndencAppSecret.ObjName() + " is invalid! >,");
                            rep.AddInValidMember(Transfer);
                        }
                    }
                }

                CDropbox::Instance()->setAppKeySecretAndRefreshToken(appkey, appsecret, refreshToken.data());
                CDropbox::Instance()->refreshAccToken();

                rs_snprintf_s(stNewCloudStorage.DropboxRefreshToken, sizeof(stNewCloudStorage.DropboxRefreshToken),
                              sizeof(stNewCloudStorage.DropboxRefreshToken) - 1, "%s", refreshToken.data());
                rs_snprintf_s(stNewCloudStorage.AppKey, sizeof(stNewCloudStorage.AppKey),
                              sizeof(stNewCloudStorage.AppKey) - 1, "%s", appkey);
                rs_snprintf_s(stNewCloudStorage.AppSecret, sizeof(stNewCloudStorage.AppSecret),
                              sizeof(stNewCloudStorage.AppSecret) - 1, "%s", appsecret.c_str());
                CloudController::resetCloudStatus(0);
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stNewCloudStorage, true);
            }
        }

         
        if (bFind1) 
        {
             
            rs_memset_s(refreshToken.data(), refreshToken.size(), 0, refreshToken.size());
            base64_64_to_bits(refreshToken.data(), code.data());
            std::string srCode = refreshToken.data();
            TimerPool::singleShot(1000, std::bind(&CDropbox::startRequestAuth, CDropbox::Instance(), srCode), TimerDriverType("14startRequestAuth"));
        }

         
        if (bFind2)
        {
             
            rs_memset_s(refreshToken.data(), refreshToken.size(), 0, refreshToken.size());
            CDropbox::Instance()->setAppKeySecretAndRefreshToken(appkey, appsecret, refreshToken.data());
            CDropbox::Instance()->timeToRefreshAccToken(1);
            rs_memset_s(stNewCloudStorage.DropboxRefreshToken, sizeof(stNewCloudStorage.DropboxRefreshToken), 0, sizeof(stNewCloudStorage.DropboxRefreshToken));

             
            base64_64_to_bits(refreshToken.data(), accToken.data());
            rs_snprintf_s(stNewCloudStorage.Dropboxtoken, sizeof(stNewCloudStorage.Dropboxtoken),
                          sizeof(stNewCloudStorage.Dropboxtoken) - 1, "%s", refreshToken.data());
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stNewCloudStorage, true);

            CDropbox::Instance()->setAccessToken(stNewCloudStorage.Dropboxtoken);
            CloudController::resetCloudStatus(0);
        }
#else
        return rep.SetRespond(0, "not support ...");
#endif
    }

    void action_setPassword(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;

        AutoReply rep(*v, handle, user_name, remoteip);

        if (pSessionManage()->judgeSessionFrequecy(sid))
        {
            return rep.SetRespond(0, "Too frequent operation!", "frequent_operation");
        }

        const IpcSysJsonPara::UserParam_t *pstUserParam = NULL;
        GetStructPtrM(pstUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        bool deviceFirstLogin = pstUserParam[0].FirstLoginFlag ? true : false;

        if (!rep.IsValid(user_name, ACTION_LoginSetPwd))
        {
            return;
        }

        int index;
        char password[32] = {0};
        char confirmPassword[32] = {0};
        char currentUserPassword[32] = {0};
        ApiObjectNode ndCurrentUserPassword("base_secondary_authentication");
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiNode<bool> ndsetrecoverpwd("support_recover_pwd");
        RS_U8 supportcoverpwd = 1;
        
        if (deviceFirstLogin)
        {
            index = 0;
        }
        else
        {
            index = atoi(user_name.c_str());
        }

        httpoptlog::AccoutOptLog optlog(NET_ATLT_MODIFY, index, remoteip);
        int passwdState = UserManage::instance()->getUserPasswdState(index);

        if (!deviceFirstLogin && !UserManage::isUserFirstLogin(index) &&
            (passwdState != PES_MustModify) && (passwdState != PES_WeakRule) &&
            (passwdState != PES_SuggestedModify) && (passwdState != PES_Normal))
        {
            optlog.SetOpResult(RE_PARAMETER_ERROR);
            return rep.SetRespond(0, "Illegal request!", "illegal_request");
        }

        string Transfer;
        RS_S32 nValue = -1;
        bool bFind = false, bFindEncPwd = false, bFindEncCurrentUserPassword = false;
        const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);

        if (bFind && objInfo.IsObject())
        {
            string peer_key;

            if (rep.FindMember(ndcipher, Transfer, &objInfo) &&
                rep.FindMember(ndseq, nValue, &objInfo) &&
                rep.FindMember(ndPeerKey, peer_key, &objInfo))
            {
                bFindEncPwd = true;
                string out;

                
                if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                {
                    rs_strncpy_s(password, sizeof(password), out.c_str(), out.length());
                }
                else
                {
                    Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                    rep.AddInValidMember(Transfer);
                }
            }
        }

        if (rep.FindMember(ndsetrecoverpwd, nValue))
        {
            supportcoverpwd = nValue;
        }

        const hl::json::Value &curobjInfo = rep.FindMember(ndCurrentUserPassword, bFind);

        if (bFind && curobjInfo.IsObject())
        {
            if (rep.FindMember(ndcipher, Transfer, &curobjInfo) && rep.FindMember(ndseq, nValue, &curobjInfo))
            {
                bFindEncCurrentUserPassword = true;
                if (!authentication(rep, nValue, Transfer.c_str(), atoi(user_name.c_str()), remoteip))
                {
                    return;
                }
            }
        }

        if (!bFindEncPwd || (!deviceFirstLogin && !bFindEncCurrentUserPassword))
        {
            rs_memset_s(password, sizeof(password), 0, sizeof(password));
            rs_memset_s(currentUserPassword, sizeof(currentUserPassword), 0, sizeof(currentUserPassword));
            return rep.SetRespond(0, "The request data error!");
        }

        int result = UserManage::validatePassword(index, pstUserParam[index].UserName, password);
        if (UserManage::PVR_OK != result)
        {
            optlog.SetOpResult(RE_PARAMETER_ERROR);

            if (UserManage::PVR_Empty == result)
            {
                return rep.SetRespond(0, "The password is empty!", "pwd_empty");
            }
            else if (UserManage::PVR_TooShort == result || UserManage::PVR_TooLong == result)
            {
                return rep.SetRespond(0, "The password length error!", "pwd_length_err");
            }
            else if (UserManage::PVR_TooWeak == result)
            {
                return rep.SetRespond(0, "The password is not conform to rules!", "pwd_weak_rule");
            }
            else if (UserManage::PVR_NoContinuity == result)
            {
                return rep.SetRespond(0, "8~9 characters:Combination of alphabet,number and special character.10~15 characters:Combination of two or more of alphabets,numbers and special characters.Contiguous or repeated characters or key arrangement are prohibited.", "c23_pwd_check_failed");
            }
            else if (UserManage::PVR_Repeated == result)
            {
                return rep.SetRespond(0, "The new and old passwords must be two characters different!", "pwd_repeated");
            }
            else
            {
                return rep.SetRespond(0, "The password is invalid!", "pwd_invalid");
            }
        }
        else
        {
            IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM], stUserParamBp[MAX_USER_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);
            IpcSysJsonPara::RtspParam_t stRtsp, stRtspBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtsp);

            rs_memcpy_s(stUserParamBp, sizeof(stUserParam), stUserParam, sizeof(stUserParam));
            rs_memcpy_s(stUserParam[index].Password, sizeof(stUserParam[index].Password), password, sizeof(stUserParam[index].Password));
            rs_memcpy_s(&stRtspBp, sizeof(IpcSysJsonPara::RtspParam_t), &stRtsp, sizeof(IpcSysJsonPara::RtspParam_t));
            rs_memcpy_s(stRtsp.RtspPassword, sizeof(stRtsp.RtspPassword), password, sizeof(stRtsp.RtspPassword));

			stUserParam[0].FirstLoginFlag = 0;
            if (!supportcoverpwd)
            {
                stUserParam[0].RecoverPasswordFlag = 2;
            }

            if (0 != memcmp(stUserParam[index].Password, stUserParamBp[index].Password, sizeof(stUserParam[index].Password)) ||
                0 != memcmp(stUserParam[index].UserName, stUserParamBp[index].UserName, sizeof(stUserParam[index].UserName))) 
            {
                DEBUG("\033[1;31;40m<%s>(%d) admin user info changed! Please relogin!\033[0m\n", __func__, __LINE__);
                ALARM_INFO_S stAlarmInfo{};
                stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
                stAlarmInfo.AlarmType = ADMINUSER_INFO_CHANGE_E;
                stAlarmInfo.GeneralAlarm.s32Status = 1;
                stAlarmInfo.GeneralAlarm.s32Channel = 0;
				newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
            }

            stUserParam[index].stLastModifyPasswd = SysTimeManage::GetSysTime();
            stUserParam[index].stLastModifyPasswd.year -= 2000;

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam, false);
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtsp, true);
            //RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &stUserParamBp, &stUserParam);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspBp, &stRtsp);
        }

        rep.SetRespond(1);
    }

    void action_getLoginTransKey(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        DEBUG("\033[1;33;47m[url=%s]<%d>\033[0m\n", __FUNCTION__, __LINE__);
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;
        AutoReply rep(*v, handle, user_name, remoteip);

        ApiFixedNode<string, 2> ndtypeArray("type", list_of("base_salt")("base_x_public"), false, 0);
        ApiObjectNode ndKeyList("Key_lists");
        ApiRangeNode<string> ndkey("key", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<int> ndIter("iter", 0, 1000000);
        vector<ApiObjectNode> ndtypeReq;
        ApiObjectNode ndkey1("base_x_public");
        ndtypeReq.push_back(ndkey1);
        ApiObjectNode ndTypeObj("");
        vector<int> vcReqArray;
        bool bFind = false;

        const hl::json::Value &objTypeInfo = rep.FindMember(ndtypeArray, bFind);
        if (bFind && objTypeInfo.IsArray())
        {
            int cnt = objTypeInfo.Size();
            if (cnt != 1)
            {
                return rep.SetRespond(0, "Lists limit just one!", "param_error");
            }

            const hl::json::Value &typeValue = objTypeInfo[0];
            int ch = -1;

            if (typeValue.IsString() && ndtypeArray.GetSrcValue(typeValue.GetString(), ch))
            {
                vcReqArray.push_back(ch);
            }
            else
            {
                return rep.SetRespond(0, "The request data type error!", "param_error");
            }
        }

        if (vcReqArray.size() == 0)
        {
            return rep.SetRespond(0, "Required data type array error!", "param_error");
        }

        for (int i = 0; i < (int)vcReqArray.size(); i++)
        {
            int seq = -1;
            string out;
            RSKeyAgreenment::instance()->request_key(vcReqArray[0], seq, out);

            if (seq < 0 || out.empty())
                return rep.SetRespond(0, "Failed to request key!", "internal_server_error", 500);
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndKeyList, bFind));
            if (!bFind)
            {
                hl::json::Value objKeyInfo(hl::json::kArrayType);
                hl::json::Value &retValue = rep.AddMember(ndKeyList, objKeyInfo);
                if (retValue != rep.GetData())
                {
                    pChannelInfo = &retValue;
                }
            }
            hl::json::Value objChannel(hl::json::kObjectType);
            rep.AddMember(ndtypeArray, vcReqArray[0], &objChannel);
            rep.AddMember(ndkey, out, &objChannel);
            if (vcReqArray[i] == 0)
            {
                rep.AddMember(ndIter, PBK_ITER, &objChannel);
            }
            rep.AddMember(ndseq, seq, &objChannel);
            rep.AddMember(ndTypeObj, objChannel, pChannelInfo);
        }
    }

    void action_transkey(const hl::json::Value &v, const web::reply_handle_type &handle, const string &user_name, const string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        ApiFixedNode<string, 2> ndtypeArray("type", list_of("base_salt")("base_x_public"), false, 0);
        ApiObjectNode ndKeyList("Key_lists");
        ApiRangeNode<string> ndkey("key", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<int> ndIter("iter", 0, 1000000);
        vector<ApiObjectNode> ndtypeReq;
        bool bFind = false;
        ApiObjectNode ndkey1("base_salt");
        ApiObjectNode ndkey2("base_x_public");
        ndtypeReq.push_back(ndkey1);
        ndtypeReq.push_back(ndkey2);
        ApiObjectNode ndTypeObj("");
        vector<int> vcReqArray;
        int maxcnt = 5;
        AutoReply rep(v, handle, user_name, remoteip);

        const hl::json::Value &objTypeInfo = rep.FindMember(ndtypeArray, bFind);
        if (bFind)
        {
            if (objTypeInfo.IsArray())
            {
                int cnt = objTypeInfo.Size();

                if (cnt > maxcnt || cnt <= 0)
                {
                    return rep.SetRespond(0, "Lists limit!", "param_error");
                }

                for (int i = 0; i < cnt; i++)
                {
                    const hl::json::Value &typeValue = objTypeInfo[i];
                    int ch = -1;

                    if (typeValue.IsString() && ndtypeArray.GetSrcValue(typeValue.GetString(), ch))
                    {
                        vcReqArray.push_back(ch);
                    }
                    else
                    {
                        return rep.SetRespond(0, "The request data error <type out of range>!", "param_error");
                    }
                }
            }
            else
            {
                return rep.SetRespond(0, "The request data error <type is not array>!", "param_error");
            }
        }
        else
        {
            return rep.SetRespond(0, "The request data error!", "param_error");
        }

        if (vcReqArray.size() == 0)
        {
            return rep.SetRespond(0, "Required data type array size error!", "param_error");
        }

        for (int i = 0; i < (int)vcReqArray.size(); i++)
        {
            int seq = -1;
            string out;
            RSKeyAgreenment::instance()->request_key(vcReqArray[i], seq, out);

            if (seq < 0 || out.empty())
            {
                return rep.SetRespond(0, "Failed to request key!", "internal_server_error", 500);
            }

            bool bFind = false;
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndKeyList, bFind));
            if (!bFind)
            {
                hl::json::Value objKeyInfo(hl::json::kArrayType);
                hl::json::Value &retValue = rep.AddMember(ndKeyList, objKeyInfo);

                if (retValue != rep.GetData())
                {
                    pChannelInfo = &retValue;
                }
            }

            hl::json::Value objChannel(hl::json::kObjectType);
            rep.AddMember(ndtypeArray, vcReqArray[i], &objChannel);
            rep.AddMember(ndkey, out, &objChannel);

            if (vcReqArray[i] == 0)
            {
                rep.AddMember(ndIter, PBK_ITER, &objChannel);
            }

            rep.AddMember(ndseq, seq, &objChannel);
            rep.AddMember(ndTypeObj, objChannel, pChannelInfo);
        }
    }

    void action_AccountRules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        AutoReply rep(*v, handle);
        ApiObjectNode ndUsername("username");
        ApiObjectNode ndPassword("password");
        ApiRangeNode<int> ndMinLength("min_length", USERNAME_MIN_LENGTH, PASSWORD_MIN_LENGTH);
        ApiRangeNode<int> ndMaxLength("max_length", SYS_MAX_PASSWORD_LENGTH, SYS_MAX_PASSWORD_LENGTH);
        ApiRangeNode<int> ndCharacterCombinationNum("character_combinations_num", 1, 4);
        ApiFixedNode<string, 5> ndCharacterItem("", list_of("ALPHA")("alpha")("Alpha")("digit")("special"), false, 0);
        ApiArrayNode ndCharacterCombination("character_combinations", 1, 4);
        ApiNode<bool> ndNotSameName("not_same_username");
        ApiRangeNode<string> ndSpecial("special", 1, 36);

        hl::json::Value nameObj(hl::json::kObjectType);
        rep.AddMember(ndMinLength, USERNAME_MIN_LENGTH, &nameObj);
        rep.AddMember(ndMaxLength, SYS_MAX_PASSWORD_LENGTH, &nameObj);
        {
            hl::json::Value Special_Array(hl::json::kArrayType);
            rep.AddMember(ndCharacterItem, 2, &Special_Array);
            rep.AddMember(ndCharacterItem, 3, &Special_Array);
            rep.AddMember(ndCharacterItem, 4, &Special_Array);
            rep.AddMember(ndCharacterCombination, ndCharacterItem, Special_Array, &nameObj);
        }

        string Transfer = "_";
        rep.AddMember(ndSpecial, Transfer, &nameObj);
        rep.AddMember(ndUsername, nameObj);

        hl::json::Value pwdObj(hl::json::kObjectType);
        rep.AddMember(ndMinLength, PASSWORD_MIN_LENGTH, &pwdObj);
        rep.AddMember(ndMaxLength, SYS_MAX_PASSWORD_LENGTH, &pwdObj);
        rep.AddMember(ndNotSameName, true, &pwdObj);
        rep.AddMember(ndCharacterCombinationNum, 2, &pwdObj);

        {
            hl::json::Value Special_Array(hl::json::kArrayType);
            rep.AddMember(ndCharacterItem, 0, &Special_Array);
            rep.AddMember(ndCharacterItem, 1, &Special_Array);
            rep.AddMember(ndCharacterItem, 3, &Special_Array);
            rep.AddMember(ndCharacterItem, 4, &Special_Array);
            rep.AddMember(ndCharacterCombination, ndCharacterItem, Special_Array, &pwdObj);
        }

        Transfer = SPECIAL_CHAR;
        rep.AddMember(ndSpecial, Transfer, &pwdObj);
        rep.AddMember(ndPassword, pwdObj);

        return rep.SetRespond(1);
    }

    void action_setControlByRemote(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
            printJson(*v);
        }

        std::string sid = info->session_id;
        AutoReply rep(*v, handle);

        int nValue;
        bool bFind = false;
        string Transfer;

        ApiArrayNode ndControlAlarm("control_alarm", 0, 5);
        ApiFixedNode<string, 1> ndAlarmType("alarm_type", list_of("motionSmd"), false, 0);
        ApiNode<bool> ndReportPush("report_push");
        ApiRangeNode<unsigned int> ndReaderID("reader_id", 1, 0xFFFFFFFF);

        unsigned int u32ReadIndex = 0, u32ReadPos = 0;

        const hl::json::Value &controlAlarmArray = rep.FindMember(ndControlAlarm, bFind);
        if (bFind && controlAlarmArray.IsArray())
        {
            for (unsigned int i = 0; i < controlAlarmArray.Size(); i++)
            {
                const hl::json::Value &objcontrolAlarm = controlAlarmArray[i];

                if (rep.FindMember(ndAlarmType, Transfer, &objcontrolAlarm))
                {
#if defined(_SDK_SC327DE_128M_) || defined(_SDK_SC335X_16M_)
                    if (Transfer == "motionSmd")
                    {
                        if (rep.FindMember(ndReportPush, nValue, &objcontrolAlarm))
                        {
                            rep.FindMember(ndReaderID, u32ReadIndex);
                            if (nValue)
                            {
                                MainThread::Instance()->m_mdControlByRemote = RS_TRUE;
                                std::bitset<SUBS_MAX_NUM> subscribe_type;
                                newEventManage::instance().GetSubscribeType(sid, u32ReadIndex, subscribe_type);
                                subscribe_type[SUBS_REPORTMOTION] = 1;
                                newEventManage::instance().subscribe(sid, u32ReadIndex, u32ReadPos, subscribe_type, NO_SNAP);
                            }
                            else
                            {
                                MainThread::Instance()->m_mdControlByRemote = RS_FALSE;
                                std::bitset<SUBS_MAX_NUM> subscribe_type;
                                subscribe_type[SUBS_REPORTMOTION] = 1;
                                newEventManage::instance().subscribe(sid, u32ReadIndex, u32ReadPos, subscribe_type, NO_SNAP, true);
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

        rep.SetRespond(1);
    }

    void action_setRemoteAbilityStatus(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
            printJson(*v);
        }
        std::string sid = info->session_id;
        AutoReply rep(*v, handle);
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiNode<bool> ndCovert("privacy_protection");	
        //RS_BOOL bResetVi[MAX_CHN_NUM]{};
        IpcSysJsonPara::OSDParam_t OsdPram[MAX_CHN_NUM][MAX_OSD_NUM], OsdPramBp[MAX_CHN_NUM][MAX_OSD_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram);
        rs_memcpy_s(OsdPramBp, sizeof(OsdPram), OsdPram, sizeof(OsdPram));
        int nValue = 0;
        unsigned int u32ChnParamBit = 0;
        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        for (int ch = 0; ch < MAX_CHN_NUM; ch++)
        {
            bool bFind = false;
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                if (bFind && objChannel.IsObject())
                {
                    SET_BIT_UNINT(&u32ChnParamBit, ch);
                }
#ifdef _SUPPORT_PIC_PRIVACY_
                if (cpstFuncSwitch->SupportInprivateMode && rep.FindMember(ndCovert, nValue, &objChannel))
                {
                    OsdPram[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch = nValue;
                }
#endif
            }
        }

#if defined(__PLATFORM_NT9852X__) && defined(_SUPPORT_PIC_PRIVACY_)
        if(pIpcJParmManage().getFuncSwitch()->CGJFlag && cpstFuncSwitch->SupportInprivateMode)
        {
            bool isopen = false;

            if(OsdPram[0][OSD_CHN_PRIVACY_PIC].OSDSwitch !=OsdPramBp[0][OSD_CHN_PRIVACY_PIC].OSDSwitch)
            {
                isopen = true;
            }

            pCMainThread()->DillwithCGJCOVER(isopen);
        }
#endif

        if (memcmp(OsdPram, OsdPramBp, sizeof(OsdPram)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram, u32ChnParamBit, false);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, OsdPramBp, OsdPram, u32ChnParamBit);
        }
        rep.SetRespond(1);
    }

    void action_AuthorizationConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        int nValue = 0;
        AutoReply rep(*v, handle);
        
        #ifndef _SUPPOR_CERTIFICATIONS_
        ApiNode<bool> ndSerialStatus("serial_status");
        ApiNode<bool> ndTelnetStatus("telnet_status");
        #endif

        #ifndef _SUPPOR_CERTIFICATIONS_
        if (rep.FindMember(ndSerialStatus, nValue))
        {
            OperateSerial(nValue);
        }

        if (rep.FindMember(ndTelnetStatus, nValue))
        {
            OperateTelnet(nValue);
        }
        #endif

        return rep.SetRespond(1);
    }

#ifdef __RS_DOME__
    void action_PTZLockFocusConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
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
        ApiFixedNode<std::string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        std::vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);

        ApiNode<bool> ndPtzLockFocus("ptz_lock_focus");

        bool bFind = false;
        int nValue = 0;

        if (rep.FindMember(ndPtzLockFocus, nValue))
        {
            if(nValue == 1)
            {
                DomeRsPrivateInfo_T PtzCtrlInfo = {0};
                PtzCtrlInfo.SpeedOrIndex = 1;
                CIntfDomeManage::Instance()->CtrPtzMode(DOME_RSPRIVATE_CTRL_CMD_LOCKFOCUS, &PtzCtrlInfo);
                return rep.SetRespond(1);
            }
        }

        return rep.SetRespond(0, "The request data error!");
    }
#endif

    void action_RequestIDR(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        ApiRangeNode<int> ndchnid("chn_no", 0, MAX_CHN_NUM);
        ApiFixedNode<string, 3> ndStreamType("stream_type", list_of("Mainstream")("Substream")("Mobilestream"), list_of(MENC_TYPE_BIGSTREAM)(MENC_TYPE_SMALLSTREAM)(MENC_TYPE_MOBILESTREAM));
        int type = 0, chnid = 0;

        if (rep.FindMember(ndStreamType, type) && rep.FindMember(ndchnid, chnid))
        {
            if (false == MediaManage::Instance()->StreamForceIFrame(chnid, (MENC_STREAM_TYPE_E)type))
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] StreamForceIFrame failed, type = %d", chnid + 1, type);
                return rep.SetRespond(0, "StreamForceIFrame failed");
            }
        }
        else
        {
            return rep.SetRespond(0, "Data invaild");
        }

        rep.SetRespond(1);
    }

#ifdef _SUPPORT_NETWORK_WIFI_
    void action_setWifiStaparam(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
            printJson(*v);
        }
        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;

        AutoReply rep(*v, handle, user_name, remoteip);
        if (pSessionManage()->judgeSessionFrequecy(sid))
        {
            return rep.SetRespond(0, "Too frequent operation!", "frequent_operation");
        }
        
        if (!RsWpaCtrlAdapter::Instance()->GetAPModeInitStatus() && RsWpaCtrlAdapter::Instance()->GetWifiInitStatus())
        {
            /*STA  
            m_isInitAPMode = RS_FALSE;
            m_isInitWifi = RS_TRUE;*/
            return rep.SetRespond(0, "WiFi mode error <STA>!");
        }

        ApiObjectNode ndWifi("wifi");
        ApiRangeNode<string> ndSsid("ssid", 1, 64);
        ApiRangeNode<string> ndencryptionType("encryptionType", 1, 64);
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);

        string Transfer;
        int nValue = 0;
        bool bFind = false;
        char ssid[128] = {0};
        char encryptType[32] = {0};
        char pwd[128] = {0};
        IpcSysJsonPara::NetGeneralParam_t netParam, netParamBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam);
        rs_memcpy_s(&netParamBp, sizeof(netParam), &netParam, sizeof(netParam));
        IpcSysJsonPara::NewWifiParam_t stWifiParam, stWifiParamBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam);
        rs_memcpy_s(&stWifiParamBp, sizeof(stWifiParam), &stWifiParam, sizeof(stWifiParam));

#if 0
		NewWifiParam_t WiFiParam,WiFiParambp;
        rs_memset_s(&WiFiParam, sizeof(WiFiParam), 0, sizeof(WiFiParam));
        rs_memset_s(&WiFiParambp, sizeof(WiFiParambp), 0, sizeof(WiFiParambp));
        IpcParameter::Instance()->GetParameter(TYPE_NETWORK_WIFI_NEW,&WiFiParam);
        rs_memcpy_s(&WiFiParambp, sizeof(WiFiParam), &WiFiParam, sizeof(WiFiParam));
#endif

        const hl::json::Value &objWifi = rep.FindMember(ndWifi, bFind);
        // if (bFind && objWifi.IsObject())
        {
            if (rep.FindMember(ndSsid, Transfer, &objWifi))
            {
                rs_strcpy_s(ssid, sizeof(ssid), Transfer.c_str());
            }
            if (rep.FindMember(ndencryptionType, Transfer, &objWifi))
            {
                rs_strcpy_s(encryptType, sizeof(encryptType), Transfer.c_str());
                CDEBUG(DBG_COLOR_GREEN, "enc type", "[%s]", encryptType);
            }
        }
        
        const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind, &objWifi);
        if (bFind && objInfo.IsObject())
        {
            string peer_key;

            if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                rep.FindMember(ndPeerKey, peer_key, &objInfo))
            {
                string out;

                if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                {
                    if (out.length() > 0 && out.length() < 129)
                    {
                        rs_strcpy_s(pwd, sizeof(pwd), out.c_str());
                        CDEBUG(DBG_COLOR_GREEN, "enc passw", "[%s]", pwd);
                    }
                    else
                    {
                        MainThread::Instance()->m_IPChangeFlag = 0;
                        return rep.SetRespond(0, "The  Wifi Password out of range !");
                    }
                }
                else
                {
                    Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                    return rep.SetRespond(0, Transfer);
                }
            }
        }
        // WiFiParam.wifiSwitch = 1;
        // WiFiParam.netMode = 0;

        if (0 == strlen(stWifiParam.ssid))
        {
            rs_strcpy_s(stWifiParam.ssid, sizeof(stWifiParam.ssid), ssid);
            rs_strcpy_s(stWifiParam.pwd, sizeof(stWifiParam.pwd), pwd);
            DEBUG("<SSID>%s , <pw>%s", ssid, pwd);

            if (strstr(encryptType, "WPA-PSK") || strstr(encryptType, "WPA_PSK") || strstr(encryptType, "WPAPSK"))
            {
                stWifiParam.encryptType = 2;
            }
            else if (strstr(encryptType, "WPA2-PSK") || strstr(encryptType, "WPA2_PSK") || strstr(encryptType, "WPA2PSK"))
            {
                stWifiParam.encryptType = 3;
            }
            else if (strstr(encryptType, "NONE"))
            {
                stWifiParam.encryptType = 0;
            }
            else
            {

                DEBUG("No support WifiEncryptType :%s", encryptType);
                // return RS_FALSE;
            }

            stWifiParam.wifiSwitch = 1;
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam, false);
        }

        if (0 != memcmp(&netParam, &netParamBp, sizeof(IpcSysJsonPara::NetGeneralParam_t)))
        {
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam, true);
            MainThread::Instance()->DelaySetNetParamter(&netParamBp, &netParam);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &netParamBp, &netParam);
            SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 1);
        }
        MainThread::Instance()->setAPwifitoSTA();
        return rep.SetRespond(1, "Wifi start to connect");
    }
#endif

#ifdef _SUPPORT_NETWORK_WIFI_56X_
    struct WifiStaParam_S
    {
        bool offline_add;
        std::string ssid;
        std::string password;
        std::string server_domain;
        std::string cloud_port;
        std::string user_did;
        std::string user_uid;
        std::string client_customer;
		std::string authpasswd;
    };
    void DelayHandleWifiStaParam(WifiStaParam_S stWifiStaParam)
    {
        /****************************************************************************************************
 
 
 
        ****************************************************************************************************/
        
        CDEBUG(DBG_COLOR_GREEN, "Start to handle wifi sta param ...");
        DEBUG("offline_add = %d", stWifiStaParam.offline_add);
        DEBUG("ssid:%s", stWifiStaParam.ssid.c_str());
        DEBUG("server_domain:%s", stWifiStaParam.server_domain.c_str());
        DEBUG("cloud_port:%s", stWifiStaParam.cloud_port.c_str());
        DEBUG("user_did:%s", stWifiStaParam.user_did.c_str());
        DEBUG("user_uid:%s", stWifiStaParam.user_uid.c_str());
        DEBUG("client_customer:%s", stWifiStaParam.client_customer.c_str());
        
        
        struct timespec stStartTime {};
        clock_gettime(CLOCK_MONOTONIC, &stStartTime);
        IpcSysJsonPara::NetGeneralParam_t netParam, netParamBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam);
        rs_memcpy_s(&netParamBp, sizeof(netParam), &netParam, sizeof(netParam));

        do
        {
            
            RouterInfo_S stRouterInfo {};
            rs_strcpy_s(stRouterInfo.ssid, sizeof(stRouterInfo.ssid), stWifiStaParam.ssid.c_str());
            rs_strcpy_s(stRouterInfo.password, sizeof(stRouterInfo.password), stWifiStaParam.password.c_str());

            
            bool bConnectOk = true;
            while(WifiManage::Instance()->ConnectRouter(&stRouterInfo) != 1)
            {
                struct timespec stCurTime {};
                clock_gettime(CLOCK_MONOTONIC, &stCurTime);
                if(stCurTime.tv_sec - stStartTime.tv_sec >= 50)
                {
                    bConnectOk = false;
                    break;
                }

                CDEBUG(DBG_COLOR_YELLOW, "WiFi connect failed, trying again ...");
                sleep(1);
            }

            if(bConnectOk == false)
            {
                
                CDEBUG(DBG_COLOR_RED, "WiFi connect failed");
                WifiManage::Instance()->StopWpaModule();
                break;
            }
             if(stWifiStaParam.offline_add == false)
            {
                std::string sAuthKeyData, sAuthKeyEncodeData;
                sl::crypto::ed25519_signature *pSignature = new sl::crypto::ed25519_signature;
                if(false == pSignature->gen())
                {
                    delete pSignature;
                    CDEBUG(DBG_COLOR_RED, "gen failed");
                    break;
                }
                if(false == pSignature->get_raw_private_key(sAuthKeyData))
                {
                    delete pSignature;
                    CDEBUG(DBG_COLOR_RED, "get_raw_private_key failed");
                    break;
                }
                
                delete pSignature;
                if(!sl::crypto::base64::encode(sAuthKeyData, sAuthKeyEncodeData))
            	{
            	    CDEBUG(DBG_COLOR_RED, "encode failed");
                    break;
            	}
            	IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{}, stConsumerInfoBp{};
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
                rs_memcpy_s(&stConsumerInfoBp, sizeof(stConsumerInfoBp), &stConsumerInfo, sizeof(stConsumerInfo));  

                
                rs_memset_s(stConsumerInfo.user_uid, sizeof(stConsumerInfo.user_uid), 0, sizeof(stConsumerInfo.user_uid));
                rs_memset_s(stConsumerInfo.user_did, sizeof(stConsumerInfo.user_did), 0, sizeof(stConsumerInfo.user_did));
                rs_memset_s(stConsumerInfo.auth_key, sizeof(stConsumerInfo.auth_key), 0, sizeof(stConsumerInfo.auth_key));
                rs_memset_s(stConsumerInfo.country_code, sizeof(stConsumerInfo.country_code), 0, sizeof(stConsumerInfo.country_code));
                rs_memset_s(stConsumerInfo.server_port, sizeof(stConsumerInfo.server_port), 0, sizeof(stConsumerInfo.server_port));
                rs_memset_s(stConsumerInfo.key_iv, sizeof(stConsumerInfo.key_iv), 0, sizeof(stConsumerInfo.key_iv));
                //rs_memset_s(stConsumerInfo.client_customer, sizeof(stConsumerInfo.client_customer), 0, sizeof(stConsumerInfo.client_customer));
                stConsumerInfo.cloud_switch = 1;
                stConsumerInfo.privacy_clause_switch = 1;
                rs_strcpy_s(stConsumerInfo.user_uid, sizeof(stConsumerInfo.user_uid), stWifiStaParam.user_uid.c_str());
                rs_strcpy_s(stConsumerInfo.user_did, sizeof(stConsumerInfo.user_did), stWifiStaParam.user_did.c_str());
                rs_strcpy_s(stConsumerInfo.auth_key, sizeof(stConsumerInfo.auth_key), sAuthKeyEncodeData.c_str());
                
                std::string str_server_domain = stWifiStaParam.server_domain.substr(0, stWifiStaParam.server_domain.find_first_of("."));
                rs_strcpy_s(stConsumerInfo.country_code, sizeof(stConsumerInfo.country_code), str_server_domain.c_str());
                rs_strcpy_s(stConsumerInfo.server_port, sizeof(stConsumerInfo.server_port), stWifiStaParam.cloud_port.c_str());
                //rs_strcpy_s(stConsumerInfo.client_customer, sizeof(stConsumerInfo.client_customer), stWifiStaParam.client_customer.c_str());

                if (memcmp(&stConsumerInfo, &stConsumerInfoBp, sizeof(stConsumerInfo)))
                {
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);
                    //RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, &stConsumerInfoBp, &stConsumerInfo);
                }   
            }

            
            RsCloud::Instance()->Start(stWifiStaParam.offline_add ? false : true, false);

            
            while(1)
            {
                if(RsCloud::ONLINE != RsCloud::Instance()->GetConnectState())
                {
                    struct timespec stCurTime {};
                    clock_gettime(CLOCK_MONOTONIC, &stCurTime);
                    if(stCurTime.tv_sec - stStartTime.tv_sec >= 100)
                    {
                        CDEBUG(DBG_COLOR_RED, "Connect cloud failed");
                        break;
                    }
                    else
                    {
                        CDEBUG(DBG_COLOR_YELLOW, "Wait for the connection to the server to succeed ...");
                        sleep(1);
                    }
                }
                else        
                {
                    CDEBUG(DBG_COLOR_GREEN, "Handle wifi sta param finished");

                    
                    IpcSysJsonPara::NewWifiParam_t stWifiParam, stWifiParamBp;
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam);
                    //RSParam<RS_WIFI_PARAM_S> stWifiParam(RSPT_WIFI);
                    //RSParamManger::Instance()->GetParameter<RS_WIFI_PARAM_S>(stWifiParam);
                    stWifiParam.wifiSwitch = 1;
                    rs_memset_s(stWifiParam.ssid, sizeof(stWifiParam.ssid), 0, sizeof(stWifiParam.ssid));
                    rs_strcpy_s(stWifiParam.ssid, sizeof(stWifiParam.ssid), stRouterInfo.ssid);
                    rs_memset_s(stWifiParam.pwd, sizeof(stWifiParam.pwd), 0, sizeof(stWifiParam.pwd));
            	    rs_strcpy_s(stWifiParam.pwd, sizeof(stWifiParam.pwd), stRouterInfo.password);
                     
                    if (!strcmp(stRouterInfo.encryption_type, "WPA-PSK") || !strcmp(stRouterInfo.encryption_type, "WPA_PSK") || !strcmp(stRouterInfo.encryption_type, "WPAPSK"))
                    {
                        stWifiParam.encryptType = 2;
                    }
                    else if (!strcmp(stRouterInfo.encryption_type, "WPA2-PSK") || !strcmp(stRouterInfo.encryption_type, "WPA2_PSK") || !strcmp(stRouterInfo.encryption_type, "WPA2PSK"))
                    {
                        stWifiParam.encryptType = 3;
                    }
                    else if (!strcmp(stRouterInfo.encryption_type, "NONE"))
                    {
                        stWifiParam.encryptType = 0;
                    }
            	    
                    //rs_memset_s(stWifiParam.encryptType, sizeof(stWifiParam.encryptType), 0, sizeof(stWifiParam.encryptType));
            	    //rs_strcpy_s(stWifiParam.encryptType, sizeof(stWifiParam.encryptType), stRouterInfo.encryption_type);
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam, false);
                    //RSParamManger::Instance()->SetParameter<RS_WIFI_PARAM_S>(stWifiParam);
 					IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM], stUserParamBp[MAX_USER_NUM];
            		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);
					rs_memcpy_s(stUserParamBp, sizeof(stUserParam), stUserParam, sizeof(stUserParam));
					
					if(stUserParam[0].FirstLoginFlag && strlen(stWifiStaParam.authpasswd.c_str()))
					{
						IpcSysJsonPara::RtspParam_t stRtsp, stRtspBp;
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtsp);
						
	            		rs_memcpy_s(stUserParam[0].Password, sizeof(stUserParam[0].Password), stWifiStaParam.authpasswd.c_str(), sizeof(stUserParam[0].Password));
						rs_memcpy_s(&stRtspBp, sizeof(IpcSysJsonPara::RtspParam_t), &stRtsp, sizeof(IpcSysJsonPara::RtspParam_t));
						rs_memcpy_s(stRtsp.RtspPassword, sizeof(stRtsp.RtspPassword), stWifiStaParam.authpasswd.c_str(), sizeof(stRtsp.RtspPassword));
						stUserParam[0].FirstLoginFlag = 0;
					
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam, false);
		            	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtsp, false);
		            	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &stUserParamBp, &stUserParam);
		           	    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspBp, &stRtsp);
					}					

                    
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam, true);
                    MainThread::Instance()->DelaySetNetParamter(&netParamBp, &netParam);
                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &netParamBp, &netParam);
                    SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 1);

                    /* RSParam<RS_NET_PARAM_S> stNetParam(RSPT_NETWORK);
                    RSParamManger::Instance()->GetParameter<RS_NET_PARAM_S>(stNetParam);
                    RSParam<RS_NET_PARAM_S> stNetParamOld(RSPT_NETWORK, stNetParam.data());
                    ipccommon::set_bit<unsigned int>(&stNetParam.data().net_mode, WIFI);
                    if(memcmp(stNetParam.access(), stNetParamOld.access(), stNetParam.size()))
                    {
                        RSParamManger::Instance()->SetParameter<RS_NET_PARAM_S>(stNetParam);
                    } */

                    
                    //HttpManage::Instance()->StopHttp();
                    
                    return;
                }
            }
        }while(0);

        
        while(1)
        {
            struct timespec stCurTime {};
            clock_gettime(CLOCK_MONOTONIC, &stCurTime);
            if(stCurTime.tv_sec - stStartTime.tv_sec < 100)
            {
                sleep(1);
            }
            else
            {
            #ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
                VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_CONFIGURE_WIFI_FAILED, true);
            #endif

                CDEBUG(DBG_COLOR_YELLOW, "Change to ap mode ...");
                WifiManage::Instance()->StartWpaModule(WifiManage::AP_MODE);
                return;
            }
        }
    }

    /* Url:/API/APNetworkCfg/DateTime */
    void AppApi_DateTime(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle, int type)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if(info->body.size())
        {
            if(d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        
        AutoReply rep(*v, handle, user_name, remoteip);
        int s32Value = 0;
        
    #ifdef _SUPPORT_NETWORK_WIFI_56X_
		if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
		{
			if(WifiManage::AP_MODE != WifiManage::Instance()->GetWpaMode())
			{
				return rep.SetRespond(0, "Device not ap_mode", "no_support");
			}
		}
    #endif
        
        ApiRangeNode<int> ndDateTime("date_time", 0, 0x7fffffff);

        if(type == ACTION_SET)
        {
            if(rep.FindMember(ndDateTime, s32Value))
            {
                unsigned long long u64DateTime = s32Value;
                u64DateTime *= 1000000;
                DateTime_t dt {};
                U64ToDateTime(u64DateTime, &dt);
                dt.year += 2000;
                SysTimeManage::SetSysTime(&dt);
            }
        }
        
        CDEBUG(DBG_COLOR_GREEN, "Ok");
        return rep.SetRespond(1);
    }

    /* Url:/API/APNetworkCfg/TransKey/Get */
    void AppApi_TransKey(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle, int type)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if(info->body.size())
        {
            if(d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        
        AutoReply rep(*v, handle, user_name, remoteip);
    
    #ifdef _SUPPORT_NETWORK_WIFI_56X_
		if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
		{
			if(WifiManage::AP_MODE != WifiManage::Instance()->GetWpaMode())
			{
				return rep.SetRespond(0, "Device not ap_mode", "no_support");
			}
		}
    #endif

        ApiRangeNode<string> ndKey("key", 0, 1024);
        ApiRangeNode<int> ndSeq("seq", 0, 1000000);

        if(type == ACTION_GET)
        {
            int s32Seq = 0;
            std::string strKey;
            RSKeyAgreenment::instance()->request_key(1, s32Seq, strKey);    //base_x_public

            if(s32Seq < 0 || strKey.empty())
            {
                return rep.SetRespond(0, "Request key failed", "operation_failed");
            }

            rep.AddMember(ndSeq, s32Seq);
            rep.AddMember(ndKey, strKey);
        }
        
        CDEBUG(DBG_COLOR_GREEN, "Ok");
        return rep.SetRespond(1);
    }

    /* Url:/API/APNetworkCfg/WifiStaParam */
    void AppApi_WifiStaParam(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle, int type)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if(info->body.size())
        {
            if(d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        
        AutoReply rep(*v, handle, user_name, remoteip);
        std::string sTransfer;

        /* if(RSParamManger::Instance()->CheckFuncSwitch()->support_network_wifi == 0)
        {
            CDEBUG(DBG_COLOR_RED, "Device not support");
            return rep.SetRespond(0, "Device not support", "no_support");
        } */

        if(WifiManage::AP_MODE != WifiManage::Instance()->GetWpaMode())
        {
            CDEBUG(DBG_COLOR_RED, "Device not ap_mode");
            return rep.SetRespond(0, "Device not ap_mode", "no_support");
        }

		ApiNode<bool> ndOfflineAdd("offline_add");
        
        ApiRangeNode<string> ndSsid("ssid", 1, 128);
        ApiObjectNode ndEncryptionPassword("encryption_password");
        ApiRangeNode<string> ndCipher("cipher", 0, 1024);
		ApiRangeNode<string> ndPasswd("password", 0, 1024);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<int> ndSeq("seq", 0, 1000000);
        
        ApiRangeNode<string> ndCloudHost("cloud_host", 1, 128);
        ApiRangeNode<string> ndCloudPort("cloud_port", 1, 128);
        ApiRangeNode<string> ndDid("user_did", 1, 128);
        ApiRangeNode<string> ndUid("user_uid", 1, 128);
        ApiRangeNode<string> ndCid("customer_id", 1, 128);
        
        if(type == ACTION_SET)
        {
            WifiStaParam_S stWifiStaParam {};

            
            /* if(rep.FindMember(ndCid, sTransfer))
            {
                stWifiStaParam.client_customer = sTransfer;
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Not found customer_id data");
                return rep.SetRespond(0, "Not found customer_id data", "param_error");
            } */
            if (rep.FindMember(ndCid, sTransfer))
            {
                
				std::string sCustomer = GetCustomerCode(0);
				if(PROGRAM_SIGN_C1 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))//GP
				{
					if ((sTransfer != "a06") && (sCustomer != "a06") && (sCustomer != sTransfer))
					{
						CDEBUG(DBG_COLOR_RED, "customer_id from app not match");
						return rep.SetRespond(0, "customer_id from app not match", "customer_id not match");
					}
				}
				else if(PROGRAM_SIGN_C2 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))//RP
				{
					if ((sTransfer != "a05") && (sCustomer != "a05") && (sCustomer != sTransfer))
					{
						CDEBUG(DBG_COLOR_RED, "customer_id from app not match");
						return rep.SetRespond(0, "customer_id from app not match", "customer_id not match");
					}
				}
				else if(PROGRAM_SIGN_C3 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))//OP
				{
					if ((sTransfer != "a07") && (sCustomer != "a07") && (sCustomer != sTransfer))
					{
						CDEBUG(DBG_COLOR_RED, "customer_id from app not match");
						return rep.SetRespond(0, "customer_id from app not match", "customer_id not match");
					}
				}
				else
				{
					CDEBUG(DBG_COLOR_RED, "customer_id from app not match");
					return rep.SetRespond(0, "customer_id from app not match", "customer_id not match");
				}
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Not found customer_id data");
                return rep.SetRespond(0, "Not found customer_id data", "param_error");
            }

            
            if(rep.FindMember(ndDid, sTransfer))
            {
                stWifiStaParam.user_did = sTransfer;
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Not found user_did data");
                return rep.SetRespond(0, "Not found user_did data", "param_error");
            }

            
            if(rep.FindMember(ndUid, sTransfer))
            {
                stWifiStaParam.user_uid = sTransfer;
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Not found user_uid data");
                return rep.SetRespond(0, "Not found user_uid data", "param_error");
            }

            
            if(rep.FindMember(ndCloudHost, sTransfer))
            {
                if(strlen(pIpcJParmManage().getFuncSwitch()->cloud_server_domain))
                {
                    std::string str = sTransfer.substr(0, sTransfer.find_first_of("."));
                    stWifiStaParam.server_domain = str + "." + pIpcJParmManage().getFuncSwitch()->cloud_server_domain;
                }
                else
                {
                    stWifiStaParam.server_domain = sTransfer;
                }
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Not found cloud_host data");
                return rep.SetRespond(0, "Not found cloud_host data", "param_error");
            }

            
            if(rep.FindMember(ndCloudPort, sTransfer))
            {
                stWifiStaParam.cloud_port = sTransfer;
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Not found cloud_port data");
                return rep.SetRespond(0, "Not found cloud_port data", "param_error");
            }

            
            int s32AddMode = 0;
            if(rep.FindMember(ndOfflineAdd, s32AddMode))
            {
                stWifiStaParam.offline_add = s32AddMode;
                
                if(stWifiStaParam.offline_add)
                {
                    
                    
                    /* const RS_CONSUMERINFO_PARAM_S *pstConsumerInfo = RSParamManger::Instance()->GetStructPtr<RS_CONSUMERINFO_PARAM_S>(RSPT_CONSUMER_INFO);
                    if(strcmp(stWifiStaParam.user_did.c_str(), pstConsumerInfo->user_did) || \
                       strcmp(stWifiStaParam.user_uid.c_str(), pstConsumerInfo->user_uid) || \
                       strcmp(stWifiStaParam.server_domain.c_str(), pstConsumerInfo->server_domain) || \
                       strcmp(stWifiStaParam.cloud_port.c_str(), pstConsumerInfo->server_port) || \
                       strcmp(stWifiStaParam.client_customer.c_str(), pstConsumerInfo->client_customer))
                    {
                        CDEBUG(DBG_COLOR_RED, "Info not match");
                        CDEBUG(DBG_COLOR_RED, "[user_did] get:%s, param:%s", stWifiStaParam.user_did.c_str(), pstConsumerInfo->user_did);
                        CDEBUG(DBG_COLOR_RED, "[user_uid] get:%s, param:%s", stWifiStaParam.user_uid.c_str(), pstConsumerInfo->user_uid);
                        CDEBUG(DBG_COLOR_RED, "[server_domain] get:%s, param:%s", stWifiStaParam.server_domain.c_str(), pstConsumerInfo->server_domain);
                        CDEBUG(DBG_COLOR_RED, "[server_port] get:%s, param:%s", stWifiStaParam.cloud_port.c_str(), pstConsumerInfo->server_port);
                        CDEBUG(DBG_COLOR_RED, "[client_customer] get:%s, param:%s", stWifiStaParam.client_customer.c_str(), pstConsumerInfo->client_customer);
                        return rep.SetRespond(0, "Info not match", "param_error", 200);
                    } */
                }
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Not found offline_add data");
                return rep.SetRespond(0, "Not found offline_add data", "param_error");
            }

            
            if(rep.FindMember(ndSsid, sTransfer))
            {
                stWifiStaParam.ssid = sTransfer;
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Not found ssid data");
                return rep.SetRespond(0, "Not found ssid data", "param_error");
            }

            bool bFind = false;
			std::string authEnPasswd,outAuthpasswd;
			int s32Seq = 0;
			const hl::json::Value &objInfo = rep.FindMember(ndEncryptionPassword, bFind);
	        if(bFind && objInfo.IsObject())
	        {
	            std::string strPeerKey, strCipher, strPassword;
	            
	            if(rep.FindMember(ndPeerKey, strPeerKey, &objInfo) && rep.FindMember(ndCipher, strCipher, &objInfo) && \
	               rep.FindMember(ndSeq, s32Seq, &objInfo) && rep.FindMember(ndPasswd, authEnPasswd, &objInfo))
	            {
	                if(RSKeyAgreenment::instance()->translate(strPeerKey, s32Seq, strCipher, strPassword) && \
	                   (strPassword.size() >= 0 && strPassword.size() < 128))
	                {
                        stWifiStaParam.password = strPassword;
	                }
	                else
	                {
	                    CDEBUG(DBG_COLOR_RED, "Translate failed");
                        return rep.SetRespond(0, "Translate failed", "operation_failed");
	                }
					if(RSKeyAgreenment::instance()->translate(strPeerKey, s32Seq, authEnPasswd, outAuthpasswd) && \
	                   (outAuthpasswd.size() >= 0 && outAuthpasswd.size() < 128))
	                {
                        stWifiStaParam.authpasswd = outAuthpasswd;
	                }
	                else
	                {
	                    CDEBUG(DBG_COLOR_RED, "Translate failed");
                        return rep.SetRespond(0, "Translate failed", "operation_failed");
	                }
	            }
	        }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Not found password data");
                return rep.SetRespond(0, "Not found password data", "param_error");
            }

			IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM], stUserParamBp[MAX_USER_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);
	        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
			if(stUserParam[0].FirstLoginFlag)
			{
				int result = UserManage::validatePassword(0, stUserParam[0].UserName, outAuthpasswd.c_str());
        		if (UserManage::PVR_OK != result)
		        {
		            if (UserManage::PVR_Empty == result)
		            {
		                return rep.SetRespond(0, "The password is empty!", "pwd_empty");
		            }
		            else if (UserManage::PVR_TooShort == result || UserManage::PVR_TooLong == result)
		            {
		                return rep.SetRespond(0, "The password length error!", "pwd_length_err");
		            }
		            else if (UserManage::PVR_TooWeak == result)
		            {
		                return rep.SetRespond(0, "The password is not conform to rules!", "pwd_weak_rule");
		            }
		            else if (UserManage::PVR_NoContinuity == result)
		            {
		                return rep.SetRespond(0, "8~9 characters:Combination of alphabet,number and special character.10~15 characters:Combination of two or more of alphabets,numbers and special characters.Contiguous or repeated characters or key arrangement are prohibited.", "c23_pwd_check_failed");
		            }
		            else if (UserManage::PVR_Repeated == result)
		            {
		                return rep.SetRespond(0, "The new and old passwords must be two characters different!", "pwd_repeated");
		            }
		            else
		            {
		                return rep.SetRespond(0, "The password is invalid!", "pwd_invalid");
		            }
		        }
				
				stWifiStaParam.authpasswd = outAuthpasswd;
			}
			else
			{
				if(strcmp(outAuthpasswd.c_str(),stUserParam[0].Password))
				{
					return rep.SetRespond(0, "current_pwd_error!", "current_pwd_error");
				}
			}
            
            TimerPool::singleShot(3000, std::bind(&DelayHandleWifiStaParam, stWifiStaParam), TimerDriverType("15HandleWifiStaParam"));
            
        #ifdef _SUPPORT_DEVICE_LEDSTATUS_
            if(pIpcJParmManage().getFuncSwitch()->LedStatuMode)
            {
                LedManage::Instance()->SetStatus(LedManage::WIFI_CONNECTING);
            }
        #endif
        
        #ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
            VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_WIFI_CONNECTING);
        #endif
        }
        printJson(rep.GetData());
        CDEBUG(DBG_COLOR_GREEN, "Ok");
        return rep.SetRespond(1);
    }

	void DelayHandleRxcamviewWifi(WifiStaParam_S stWifiStaParam)
    {
      	CDEBUG(DBG_COLOR_GREEN, "Start to handle wifi sta param ...");
       	
        DEBUG("ssid:%s", stWifiStaParam.ssid.c_str());
		
		 
        struct timespec stStartTime {};
        clock_gettime(CLOCK_MONOTONIC, &stStartTime);
        IpcSysJsonPara::NetGeneralParam_t netParam, netParamBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam);
        rs_memcpy_s(&netParamBp, sizeof(netParam), &netParam, sizeof(netParam));

		do
        {
             
            RouterInfo_S stRouterInfo {};
            rs_strcpy_s(stRouterInfo.ssid, sizeof(stRouterInfo.ssid), stWifiStaParam.ssid.c_str());
            rs_strcpy_s(stRouterInfo.password, sizeof(stRouterInfo.password), stWifiStaParam.password.c_str());

            
            bool bConnectOk = true;
            while(WifiManage::Instance()->ConnectRouter(&stRouterInfo) != 1)
            {
                struct timespec stCurTime {};
                clock_gettime(CLOCK_MONOTONIC, &stCurTime);
                if(stCurTime.tv_sec - stStartTime.tv_sec >= 50)
                {
                    bConnectOk = false;
                    break;
                }

                CDEBUG(DBG_COLOR_YELLOW, "WiFi connect failed, trying again ...");
                sleep(1);
            }

            if(bConnectOk == false)
            {
                
                CDEBUG(DBG_COLOR_RED, "WiFi connect failed");
                WifiManage::Instance()->StopWpaModule();
                break;
            }
			
			MainThread::Instance()->CloseP2P();
			sleep(1);
			MainThread::Instance()->OpenP2P();
			bool connetP2p = false;

			
			while(1)
            {
            	FILE *fp;
				char buffer[128] = {0};
				fp = popen("cat /tmp/p2pState.dat","r");
				fgets(buffer,sizeof(buffer),fp);
				CDEBUG(DBG_COLOR_RED, "Connect cloud buffer = %s",buffer);
				pclose(fp);
				int p2pStatus = atoi(buffer);
                if(p2pStatus != 7 && p2pStatus != 1) 
                {
                    struct timespec stCurTime {};
                    clock_gettime(CLOCK_MONOTONIC, &stCurTime);
                    if(stCurTime.tv_sec - stStartTime.tv_sec >= 100)
                    {
                        CDEBUG(DBG_COLOR_RED, "Connect cloud failed");
						#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
			                VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_CONFIGURE_WIFI_FAILED, true);
			            #endif

		                CDEBUG(DBG_COLOR_YELLOW, "Change to ap mode ...");
		                WifiManage::Instance()->StartWpaModule(WifiManage::AP_MODE);
		                return;
                    }
                    else
                    {
                        CDEBUG(DBG_COLOR_YELLOW, "Wait for the connection to the server to succeed ...");
                        sleep(1);
                    }
                }
                else        
                {
                	connetP2p = true;
				#if defined(_SUPPORT_SYSTEM_VOICEBROADCAST_)
					VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_CONFIGURE_WIFI_SUCCESS);
            	#endif

				#ifdef _SUPPORT_DEVICE_LEDSTATUS_
		            if(pIpcJParmManage().getFuncSwitch()->LedStatuMode)
		            {
		                LedManage::Instance()->SetStatus(LedManage::WIFI_CONNECTED);
		            }
       		 	#endif

				    WifiManage::Instance()->SetFirstConnet(true);
					
                    CDEBUG(DBG_COLOR_GREEN, "Handle wifi sta param finished");

		            
		            IpcSysJsonPara::NewWifiParam_t stWifiParam, stWifiParamBp;
		            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam);
		            //RSParam<RS_WIFI_PARAM_S> stWifiParam(RSPT_WIFI);
		            //RSParamManger::Instance()->GetParameter<RS_WIFI_PARAM_S>(stWifiParam);
		            stWifiParam.wifiSwitch = 1;
		            rs_memset_s(stWifiParam.ssid, sizeof(stWifiParam.ssid), 0, sizeof(stWifiParam.ssid));
		            rs_strcpy_s(stWifiParam.ssid, sizeof(stWifiParam.ssid), stRouterInfo.ssid);
		            rs_memset_s(stWifiParam.pwd, sizeof(stWifiParam.pwd), 0, sizeof(stWifiParam.pwd));
		    	    rs_strcpy_s(stWifiParam.pwd, sizeof(stWifiParam.pwd), stRouterInfo.password);
		             
		            if (!strcmp(stRouterInfo.encryption_type, "WPA-PSK") || !strcmp(stRouterInfo.encryption_type, "WPA_PSK") || !strcmp(stRouterInfo.encryption_type, "WPAPSK"))
		            {
		                stWifiParam.encryptType = 2;
		            }
		            else if (!strcmp(stRouterInfo.encryption_type, "WPA2-PSK") || !strcmp(stRouterInfo.encryption_type, "WPA2_PSK") || !strcmp(stRouterInfo.encryption_type, "WPA2PSK"))
		            {
		                stWifiParam.encryptType = 3;
		            }
		            else if (!strcmp(stRouterInfo.encryption_type, "NONE"))
		            {
		                stWifiParam.encryptType = 0;
		            }
		    	    
		            //rs_memset_s(stWifiParam.encryptType, sizeof(stWifiParam.encryptType), 0, sizeof(stWifiParam.encryptType));
		    	    //rs_strcpy_s(stWifiParam.encryptType, sizeof(stWifiParam.encryptType), stRouterInfo.encryption_type);
		            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam, false);
		            //RSParamManger::Instance()->SetParameter<RS_WIFI_PARAM_S>(stWifiParam);
					
					
					IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM], stUserParamBp[MAX_USER_NUM];
		    		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);
					rs_memcpy_s(stUserParamBp, sizeof(stUserParam), stUserParam, sizeof(stUserParam));
					
					if(stUserParam[0].FirstLoginFlag && strlen(stWifiStaParam.authpasswd.c_str()))
					{
						IpcSysJsonPara::RtspParam_t stRtsp, stRtspBp;
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtsp);
						
			    		rs_memcpy_s(stUserParam[0].Password, sizeof(stUserParam[0].Password), stWifiStaParam.authpasswd.c_str(), sizeof(stUserParam[0].Password));
						rs_memcpy_s(&stRtspBp, sizeof(IpcSysJsonPara::RtspParam_t), &stRtsp, sizeof(IpcSysJsonPara::RtspParam_t));
						rs_memcpy_s(stRtsp.RtspPassword, sizeof(stRtsp.RtspPassword), stWifiStaParam.authpasswd.c_str(), sizeof(stRtsp.RtspPassword));
						stUserParam[0].FirstLoginFlag = 0;
					
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam, false);
			        	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtsp, false);
			        	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &stUserParamBp, &stUserParam);
			       	    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspBp, &stRtsp);
					}

		            
		            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam, true);
		            MainThread::Instance()->DelaySetNetParamter(&netParamBp, &netParam);
		            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &netParamBp, &netParam);
		            SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 1);
					break;
                }
            }
			
		}while(0);
		
	}

	void AppApi_rxcamviewWifi(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle, int type)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if(info->body.size())
        {
            if(d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }
		printJson(*v);

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        
        AutoReply rep(*v, handle, user_name, remoteip);
        std::string sTransfer;

        /* if(RSParamManger::Instance()->CheckFuncSwitch()->support_network_wifi == 0)
        {
            CDEBUG(DBG_COLOR_RED, "Device not support");
            return rep.SetRespond(0, "Device not support", "no_support");
        } */

        if(WifiManage::AP_MODE != WifiManage::Instance()->GetWpaMode())
        {
            CDEBUG(DBG_COLOR_RED, "Device not ap_mode");
            return rep.SetRespond(0, "Device not ap_mode", "no_support");
        }

        ApiRangeNode<string> ndSsid("ssid", 1, 128);
        ApiObjectNode ndEncryptionPassword("encryption_password");
		ApiRangeNode<string> ndPasswd("password", 0, 1024);
		ApiRangeNode<string> ndCipher("cipher", 0, 1024);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<int> ndSeq("seq", 0, 1000000);
		ApiRangeNode<string> ndencryptType("encryptType", 1, 128);
		ApiRangeNode<string> ndItem("", 1, 256);
        bool bFind = false;
		int s32Seq = 0;
		string peer_key,out,ssid,encryptType,wifipasswd,passwd,outPasswd,outWifiPasswd;
		WifiStaParam_S stWifiStaParam {};
        
        if(type == ACTION_SET)
        {
        	CDEBUG(DBG_COLOR_RED, "Device not ap_mode");
        	IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM], stUserParamBp[MAX_USER_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);
	        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

			IpcSysJsonPara::NewWifiParam_t stWifiParam, stWifiParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam);

			const hl::json::Value &objInfo = rep.FindMember(ndEncryptionPassword, bFind);
			if (bFind && objInfo.IsObject())
            {
				if(!rep.FindMember(ndCipher, wifipasswd, &objInfo))
				{
					return rep.SetRespond(0, "The request data error!");
				}
				if(!rep.FindMember(ndPasswd, passwd, &objInfo))
				{
					return rep.SetRespond(0, "The request data error!");
				}
			}

			if (rep.FindMember(ndSeq, s32Seq, &objInfo) && rep.FindMember(ndPeerKey, peer_key, &objInfo))
            {
                
                if (RSKeyAgreenment::instance()->translate(peer_key, s32Seq, wifipasswd, outWifiPasswd) && out.size())
                {
                	CDEBUG(DBG_COLOR_RED, "Device not ap_mode outWifiPasswd:%s",outWifiPasswd.c_str());
					
                }
				if (RSKeyAgreenment::instance()->translate(peer_key, s32Seq, passwd, outPasswd) && out.size())
                {
                	CDEBUG(DBG_COLOR_RED, "Device not ap_modeoutPasswd:%s",outPasswd.c_str());
					
                }
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Translate failed");
                return rep.SetRespond(0, "Translate failed", "operation_failed");
            }
			if(!rep.FindMember(ndSsid, ssid))
			{
				CDEBUG(DBG_COLOR_RED, "Not found ssid data");
                return rep.SetRespond(0, "Not found ssid data", "param_error");
			}

			if (!rep.FindMember(ndencryptType, encryptType))
			{
				CDEBUG(DBG_COLOR_RED, "Not found encryptType data");
			}
			
			if(stUserParam[0].FirstLoginFlag)
			{
				int result = UserManage::validatePassword(0, stUserParam[0].UserName, outPasswd.c_str());
        		if (UserManage::PVR_OK != result)
		        {
		            if (UserManage::PVR_Empty == result)
		            {
		                return rep.SetRespond(0, "The password is empty!", "pwd_empty");
		            }
		            else if (UserManage::PVR_TooShort == result || UserManage::PVR_TooLong == result)
		            {
		                return rep.SetRespond(0, "The password length error!", "pwd_length_err");
		            }
		            else if (UserManage::PVR_TooWeak == result)
		            {
		                return rep.SetRespond(0, "The password is not conform to rules!", "pwd_weak_rule");
		            }
		            else if (UserManage::PVR_NoContinuity == result)
		            {
		                return rep.SetRespond(0, "8~9 characters:Combination of alphabet,number and special character.10~15 characters:Combination of two or more of alphabets,numbers and special characters.Contiguous or repeated characters or key arrangement are prohibited.", "c23_pwd_check_failed");
		            }
		            else if (UserManage::PVR_Repeated == result)
		            {
		                return rep.SetRespond(0, "The new and old passwords must be two characters different!", "pwd_repeated");
		            }
		            else
		            {
		                return rep.SetRespond(0, "The password is invalid!", "pwd_invalid");
		            }
		        }
				CDEBUG(DBG_COLOR_RED, "Device not ap_mode");

				stWifiStaParam.authpasswd = outPasswd;
			}
			else
			{	
				CDEBUG(DBG_COLOR_GREEN, "pass = %s pa=%s",outPasswd.c_str(), stUserParam[0].Password);
				if(strcmp(outPasswd.c_str(),stUserParam[0].Password))
				{
					return rep.SetRespond(0, "current_pwd_error!", "current_pwd_error");
				}
        		
			CDEBUG(DBG_COLOR_GREEN, "pass = %s pa=%s",outPasswd.c_str(), stUserParam[0].Password);
			}

			stWifiStaParam.password = outWifiPasswd;
			stWifiStaParam.ssid = ssid;

			rs_memcpy_s(stWifiParam.pwd, sizeof(stWifiParam.pwd), outWifiPasswd.c_str(), sizeof(stWifiParam.pwd));
			rs_memcpy_s(stWifiParam.ssid, sizeof(stWifiParam.ssid), ssid.c_str(), sizeof(stWifiParam.ssid));
			if (strstr(encryptType.c_str(), "WPA-PSK") || strstr(encryptType.c_str(), "WPA_PSK") || strstr(encryptType.c_str(), "WPAPSK"))
            {
                stWifiParam.encryptType = 2;
            }
            else if (strstr(encryptType.c_str(), "WPA2-PSK") || strstr(encryptType.c_str(), "WPA2_PSK") || strstr(encryptType.c_str(), "WPA2PSK"))
            {
                stWifiParam.encryptType = 3;
            }
            else if (strstr(encryptType.c_str(), "NONE"))
            {
                stWifiParam.encryptType = 0;
            }
            else
            {

                DEBUG("No support WifiEncryptType :%s", encryptType);
                // return RS_FALSE;
            }	
			CDEBUG(DBG_COLOR_RED, "Device not ap_mode");
            TimerPool::singleShot(3000, std::bind(&DelayHandleRxcamviewWifi, stWifiStaParam), TimerDriverType("16HandleRxcamviewWifi"));
            
        #ifdef _SUPPORT_DEVICE_LEDSTATUS_
            if(pIpcJParmManage().getFuncSwitch()->LedStatuMode)
            {
                LedManage::Instance()->SetStatus(LedManage::WIFI_CONNECTING);
            }
        #endif
        
        #ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
            VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_WIFI_CONNECTING);
        #endif       

		}
		CDEBUG(DBG_COLOR_GREEN, "Ok");
        return rep.SetRespond(1);
    }

    /* Url:/API/APNetworkCfg/DeviceInfo/Get */
    void AppApi_DeviceInfo(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle, int type)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if(info->body.size())
        {
            if(d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        
        AutoReply rep(*v, handle, user_name, remoteip);

    #ifdef _SUPPORT_NETWORK_WIFI_56X_
		if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
		{
			if(WifiManage::AP_MODE != WifiManage::Instance()->GetWpaMode())
			{
				return rep.SetRespond(0, "Device not ap_mode", "no_support");
			}
		}
    #endif

        ApiArrayNode ndSupportWifiType("support_wifi_type", 0, 2);
        ApiFixedNode<string, 2> ndSupportWifiTypeItems("", list_of("2.4G")("5G"), list_of(0)(1));
		ApiNode<bool> ndIsActive("is_active");

        if (type == ACTION_GET)
        {
            hl::json::Value jvArrWifiType(hl::json::kArrayType);
            ReadOnlyparam_t stReadOnly{};
            //RsIpcDeviceParam_t stIpcDevice{};
            //RSParamManger::Instance()->ReadFactoryParam(&stReadOnly, &stIpcDevice);
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnly);
            switch (stReadOnly.FunctionParam.WifiType)
            {
                case RSWT_RTL8192FU:
                case RSWT_RTL8188FU:
                    rep.AddMember(ndSupportWifiTypeItems, 0, &jvArrWifiType);
                    break;
                case RSWT_RTL8731BU:
                    rep.AddMember(ndSupportWifiTypeItems, 0, &jvArrWifiType);
                    rep.AddMember(ndSupportWifiTypeItems, 1, &jvArrWifiType);
                    break;
                default:
                    return rep.SetRespond(0, "Request wifi type failed", "operation_failed");
                    break;
            }
			const IpcSysJsonPara::UserParam_t* pstUser = NULL;
			GetStructPtrM(pstUser, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
        	rep.AddMember(ndIsActive, pstUser[0].FirstLoginFlag?false:true);

            rep.AddMember(ndSupportWifiType, jvArrWifiType);
        }
		printJson(rep.GetData());
        CDEBUG(DBG_COLOR_GREEN, "ok");
        return rep.SetRespond(1);
    }
#endif

#if defined(_SUPPORT_RSPUSH_)
    void action_GetToken(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        ApiRangeNode<string> ndToken("Token", 0, 512);
        ApiRangeNode<string> ndAccessToken("AccessToken", 0, 512);
        std::string token, accestoken;
        if (rep.FindMember(ndToken, token))
        {
            std::string arr = "[\"ps_del\"]";
            if (token != "")
            {
                accestoken = dev_auth_service::sigAccessToken(token, arr);
                rep.AddMember(ndAccessToken, accestoken);
                return rep.SetRespond(1);
            }
        }
        return rep.SetRespond(0);
    }

    void action_Query(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
        bSendAINotification = false;

        std::string verifyString;
        std::string tokenFormMobile;
        std::string uuidFormMobile;
        std::string tokenFormFlash;
        std::string uuidFormFlash;

        rapidjson::Document documentVerify;
        rapidjson::Document queryResult;
        rapidjson::Document documentAll;
        hl::json::document doc;
        queryResult.SetObject();
        documentAll.Parse(RsPushManage::Instance()->GetMobilePushInfoJson().c_str());
        hl::json::document::AllocatorType &allocator = queryResult.GetAllocator();

         
        if (d.IsObject())
        {
            if (d.HasMember("data"))
            {
                hl::json::Value &MobileData = d["data"];
                if (MobileData.HasMember("app_support_ai_notification_subscribe"))
                {
                    hl::json::Value &SupportAINotificationValue = MobileData["app_support_ai_notification_subscribe"];
                    bSendAINotification = SupportAINotificationValue.GetBool();
                }
            }
        }

        ApiObjectNode ndDefault("Default");
        ApiObjectNode ndFilter("Filter");

        ApiObjectNode ndNotification("Notification");
        ApiRangeNode<int> ndnotification_interval_max("notification_interval_max", 0, 64);
        ApiRangeNode<int> ndnotification_interval_min("notification_interval_min", 0, 64);
        ApiRangeNode<int> ndnotification_interval("notification_interval", 0, 64);
        ApiNode<bool> ndnotification_interval_switch("notification_interval_switch"); 
        ApiFixedNode<string, 2> ndStorageError("StorageError", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndStorageFull("StorageFull", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndStorageUnformatted("StorageUnformatted", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndStorageNull("StorageNull", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndStorageReadOnly("StorageReadOnly", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndMotion("Motion", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndIOAlarm("IOAlarm", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndPIRAlarm("PIRAlarm", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndSDAlarm("SD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndAiHuman("AiHuman", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndAiVehicle("AiVehicle", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndFDAlarm("FD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndADAlarm("AD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndPDAlarm("PD&VD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndPIDAlarm("PID", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndLCDAlarm("LCD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndSODAlarm("SOD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndCCAlarm("CC", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndCDAlarm("CD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndQDAlarm("QD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndRSDAlarm("RSD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndLPDAlarm("LPD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndVTAlarm("VT", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndIntrusionAlarm("Intrusion", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndRegionEntranceAlarm("RegionEntrance", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndRegionExitingAlarm("RegionExiting", list_of("False")("True"), false, 0);
#if defined(_SUPPORT_THERMAL_)
        ApiFixedNode<string, 2> ndFireDetection("FireDetection", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndTempMeas("TempMeas", list_of("False")("True"), false, 0);
#endif
		ApiRangeNode<string> ndGrpName("Name", 1, 127);
		ApiNode<bool> ndAutoSubscribe("AutoSubscribe");
		ApiObjectNode ndAiFaceDetection("AiFaceDetection");
		ApiObjectNode ndLPR("LPR");
		ApiArrayNode ndGroup("Group", 0, 16);
		ApiObjectNode ndGroupItem("");
		std::string transfer;
        hl::json::Value objDefault(hl::json::kObjectType);

        if (bSendAINotification)
        {
            // notification
            int interval, intervalMax, intervalMin;
            intervalMax = 60;//30;
            intervalMin = 1;
            interval = 1;
            rep.AddMember(ndnotification_interval_max, intervalMax, &objDefault);
            rep.AddMember(ndnotification_interval_min, intervalMin, &objDefault);
            rep.AddMember(ndnotification_interval, interval, &objDefault);
            //rep.AddMember(ndnotification_interval_switch, true, &objDefault);
        }
        rep.AddMember(ndStorageNull, 1, &objDefault);
        rep.AddMember(ndMotion, 1, &objDefault);
        if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
            rep.AddMember(ndIOAlarm, 1, &objDefault);
        }
        if (pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            rep.AddMember(ndPIRAlarm, 1, &objDefault);
        }
        if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
            rep.AddMember(ndSDAlarm, 1, &objDefault);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            rep.AddMember(ndFDAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
        {
		#ifndef __PLATFORM_NT9856X__
            //rep.AddMember(ndADAlarm, 1, &objDefault);
		 	hl::json::Value AiFaceDetectionItem(hl::json::kObjectType);
			hl::json::Value GroupArr(hl::json::kArrayType);
			SGVector<SharedDLGroup> faceGroups(AIDBEngine::self()->getFaceGroupConfigs(0x1 << DLDT_Face, false, false));
			for (int gi = 0; gi < faceGroups.size(); gi++) 
			{
				hl::json::Value GroupArrItem(hl::json::kObjectType);
				transfer = faceGroups[gi]->Name;
				rep.AddMember(ndGrpName, transfer, &GroupArrItem);
				rep.AddMember(ndAutoSubscribe, 1, &GroupArrItem);
				rep.AddMember(ndGroupItem, GroupArrItem, &GroupArr);
			}
			
			rep.AddMember(ndGroup, GroupArr, &AiFaceDetectionItem);
			rep.AddMember(ndAiFaceDetection, AiFaceDetectionItem, &objDefault);
		#endif
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            rep.AddMember(ndPDAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            //rep.AddMember(ndPIDAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            rep.AddMember(ndLCDAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            rep.AddMember(ndSODAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            rep.AddMember(ndCCAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            rep.AddMember(ndCDAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            rep.AddMember(ndQDAlarm, 1, &objDefault);
        }

        if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
            rep.AddMember(ndRSDAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
		#ifndef __PLATFORM_NT9856X__
            rep.AddMember(ndLPDAlarm, 1, &objDefault);
		 	hl::json::Value LPRItem(hl::json::kObjectType);
			hl::json::Value GroupArr(hl::json::kArrayType);
			SGVector<SharedDLGroup> pltGroups(AIDBEngine::self()->getPlateGroupConfigs());
			for (int gi = 0; gi < pltGroups.size(); gi++) 
			{
				hl::json::Value GroupArrItem(hl::json::kObjectType);
				transfer = pltGroups[gi]->Name;
				rep.AddMember(ndGrpName, transfer, &GroupArrItem);
				rep.AddMember(ndAutoSubscribe, 1, &GroupArrItem);
				rep.AddMember(ndGroupItem, GroupArrItem, &GroupArr);
			}
			
			rep.AddMember(ndGroup, GroupArr, &LPRItem);
			rep.AddMember(ndLPR, LPRItem, &objDefault);
		#endif
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
        {
            rep.AddMember(ndVTAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
        {
            rep.AddMember(ndIntrusionAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
        {
            rep.AddMember(ndRegionEntranceAlarm, 1, &objDefault);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
        {
            rep.AddMember(ndRegionExitingAlarm, 1, &objDefault);
        }
#endif
#if defined(_SUPPORT_THERMAL_)
        rep.AddMember(ndFireDetection, 1, &objDefault);
        rep.AddMember(ndTempMeas, 1, &objDefault);
#endif
        rep.AddMember(ndDefault, objDefault);

        if (d.IsObject())
        {
            BOOST_AUTO(iter_data, d.FindMember("data"));
            if (iter_data != d.MemberEnd() && iter_data->value.IsObject())
            {
                doc.SetObject();
                doc.CopyFrom(iter_data->value, doc.GetAllocator());
                BOOST_AUTO(iter_token, doc.FindMember("Token"));
                if (iter_token != doc.MemberEnd() && iter_token->value.IsString())
                {
                    std::string aaa = iter_token->value.GetString();
                    verifyString = dev_auth_service::verifyAccessToken(iter_token->value.GetString());
                }
                else
                {
                    return rep.SetRespond(1);
                }
            }
        }

        documentVerify.Parse(verifyString);
        if (documentVerify.IsObject())
        {
            BOOST_AUTO(iter_verifyToken, documentVerify.FindMember("Token"));
            if (iter_verifyToken != documentVerify.MemberEnd() && iter_verifyToken->value.IsString())
            {
                tokenFormMobile = iter_verifyToken->value.GetString();
            }
            else
            {
                return rep.SetRespond(1);
            }

            BOOST_AUTO(iter_verifyuuid, documentVerify.FindMember("UUID"));
            if (iter_verifyuuid != documentVerify.MemberEnd() && iter_verifyuuid->value.IsString())
            {
                uuidFormMobile = iter_verifyuuid->value.GetString();
            }
            else
            {
                return rep.SetRespond(1);
            }
        }
        else
        {
            return rep.SetRespond(1);
        }

        if (!documentAll.IsNull() && documentAll.IsObject())
        {
            if (bSendAINotification)
            {
                BOOST_AUTO(iter_notification, documentAll.FindMember("Notification"));
                if (!iter_notification->value.IsNull() && iter_notification->value.IsObject())
                {

                    hl::json::document notificationValue;
                    notificationValue.SetObject();
                    notificationValue.CopyFrom(iter_notification->value, notificationValue.GetAllocator());
                    rep.AddMember(ndNotification, notificationValue);
                    printJson(iter_notification->value);
                }
            }

            BOOST_AUTO(iter_filter, documentAll.FindMember("Filter"));
            if (!iter_filter->value.IsNull() && iter_filter->value.IsObject())
            {
                hl::json::document filterValue;
                filterValue.SetObject();
                filterValue.CopyFrom(iter_filter->value, filterValue.GetAllocator());
                rep.AddMember(ndFilter, filterValue);
                printJson(iter_filter->value);
            }
        }
        return rep.SetRespond(1);
    }

    void action_Subscribe(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        ApiObjectNode ndMobile("Mobile");
        ApiRangeNode<string> ndToken("Token", 0, 512);
        bool bFind = false;
        rapidjson::Value dataobj;
        rapidjson::Value mobileinfoarr;
        rapidjson::Value notificationobj;
        rapidjson::Value filterobj;
        std::string verifyString;
        std::string tokenFormMobile;
        std::string uuidFormMobile;
        std::string tokenFormFlash;
        rapidjson::Document documentVerify;
        rapidjson::Document documentAll;
        documentAll.Parse(RsPushManage::Instance()->GetMobilePushInfoJson().c_str());
        hl::json::document::AllocatorType &allocator = documentAll.GetAllocator();
        hl::json::document mobileinfodoc;
        hl::json::document spcltmpDom;
        if (documentAll.IsObject())
        {
            BOOST_AUTO(iter_mobileinfo, documentAll.FindMember("MobileInfo"));
            if (iter_mobileinfo != documentAll.MemberEnd() && iter_mobileinfo->value.IsArray())
            {
                // boost::shared_ptr<hl::json::document> spcltmpDom(boost::make_shared<hl::json::document>());
                std::string mb_str;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_MOBILEINFO, mb_str);
                spcltmpDom.Parse(mb_str.c_str());
                if (d.IsObject())
                {
                    BOOST_AUTO(iter_data, d.FindMember("data"));
                    if (iter_data != d.MemberEnd() && iter_data->value.IsObject())
                    {
                        mobileinfodoc.SetObject();
                        mobileinfodoc.CopyFrom(iter_data->value, mobileinfodoc.GetAllocator());

                        BOOST_AUTO(iter_mobile, mobileinfodoc.FindMember("Mobile"));
                        if (iter_mobile != mobileinfodoc.MemberEnd() && iter_mobile->value.IsObject())
                        {
                            
                            BOOST_AUTO(iter_mobiletoken, iter_mobile->value.FindMember("Token"));
                            if (iter_mobiletoken != iter_mobile->value.MemberEnd() && iter_mobiletoken->value.IsString())
                            {
                                std::string tokenformphone = iter_mobiletoken->value.GetString();
                                if (tokenformphone != "")
                                {
                                    verifyString = dev_auth_service::verifyAccessToken(iter_mobiletoken->value.GetString());
                                }

                                iter_mobile->value.RemoveMember("Token");
                            }
                            else
                            {
                                return rep.SetRespond(0);
                            }

                            
                            documentVerify.Parse(verifyString);
                            if (documentVerify.IsObject())
                            {
                                BOOST_AUTO(iter_verifyToken, documentVerify.FindMember("Token"));
                                if (iter_verifyToken != documentVerify.MemberEnd() && iter_verifyToken->value.IsString())
                                {
                                    tokenFormMobile = iter_verifyToken->value.GetString();
                                }
                                else
                                {
                                    return rep.SetRespond(0);
                                }

                                BOOST_AUTO(iter_verifyuuid, documentVerify.FindMember("UUID"));
                                if (iter_verifyuuid != documentVerify.MemberEnd() && iter_verifyuuid->value.IsString())
                                {
                                    uuidFormMobile = iter_verifyuuid->value.GetString();
                                }
                                else
                                {
                                    return rep.SetRespond(0);
                                }
                            }
                            else
                            {
                                return rep.SetRespond(0);
                            }
                        }
                        else
                        {
                            return rep.SetRespond(0);
                        }

                        BOOST_AUTO(iter_notification, mobileinfodoc.FindMember("Notification"));
                        if (bSendAINotification)
                        {
                            if (iter_notification != mobileinfodoc.MemberEnd() && iter_notification->value.IsObject())
                            {
                            #if 0
                                 
                                hl::json::document notificationdoc;
                                notificationdoc.SetObject();
                                notificationdoc.CopyFrom(iter_notification->value, notificationdoc.GetAllocator());
                                BOOST_AUTO(iter_notification_interval_switch, notificationdoc.FindMember("notification_interval_switch"));
                                if (iter_notification_interval_switch == notificationdoc.MemberEnd())
                                {
                                    const IpcSysJsonPara::PushMsgParam_t *pstPushMsgParam = NULL;
                                    GetStructPtrM(pstPushMsgParam, IpcSysJsonPara::PushMsgParam_t, IpcSysJsonPara::TYPE_PUSHMSGPARAM);
                                    iter_notification->value.AddMember("notification_interval_switch", pstPushMsgParam->pushNotificationSwitch, allocator);
                                }
							#endif
                            }
                            else
                            {
                                return rep.SetRespond(0);
                            }
                        }

                        BOOST_AUTO(iter_filter, mobileinfodoc.FindMember("Filter"));
                        if (iter_filter != mobileinfodoc.MemberEnd() && iter_filter->value.IsObject())
                        {
                            // do nothing
                        }
                        else
                        {
                            return rep.SetRespond(0);
                        }

                        BOOST_AUTO(iter_array_begin, iter_mobileinfo->value.Begin());
                        for (; iter_array_begin != iter_mobileinfo->value.End();)
                        {
                            if (iter_array_begin->IsObject())
                            {
                                BOOST_AUTO(iter_flashmobile, iter_array_begin->FindMember("Mobile"));
                                if (iter_flashmobile != iter_array_begin->MemberEnd() && iter_flashmobile->value.IsObject())
                                {
                                    BOOST_AUTO(iter_flashtoken, iter_flashmobile->value.FindMember("Token"));
                                    if (iter_flashtoken != iter_flashmobile->value.MemberEnd() && iter_flashtoken->value.IsString())
                                    {
                                        tokenFormFlash = iter_flashtoken->value.GetString();
                                    }
                                    else
                                    {
                                    }

                                    if (tokenFormFlash == tokenFormMobile)
                                    {
                                        iter_array_begin = iter_mobileinfo->value.Erase(iter_array_begin);
                                    }
                                    else
                                    {
                                        ++iter_array_begin;
                                    }
                                }
                                else
                                {
                                    return rep.SetRespond(0);
                                }
                            }
                        }
                        dataobj.SetObject();
                        mobileinfoarr.SetArray();
                        iter_mobile->value.AddMember("Token", tokenFormMobile, mobileinfodoc.GetAllocator());
                        iter_mobile->value.AddMember("UUID", uuidFormMobile, mobileinfodoc.GetAllocator());
                        dataobj.AddMember("Mobile", iter_mobile->value, allocator);
                        iter_mobileinfo->value.PushBack(dataobj, allocator);
                        mobileinfoarr.CopyFrom(iter_mobileinfo->value, spcltmpDom.GetAllocator());

                        if (bSendAINotification)
                        {
                            if (documentAll.HasMember("Notification"))
                            {
                                documentAll.RemoveMember("Notification");
                            }
                            documentAll.AddMember("Notification", iter_notification->value, allocator);
                        }

                        if (documentAll.HasMember("Filter"))
                        {
                            documentAll.RemoveMember("Filter");
                        }
                        documentAll.AddMember("Filter", iter_filter->value, allocator);

                        if (spcltmpDom.IsObject())
                        {
                            BOOST_AUTO(iter_flashmobileinfo, spcltmpDom.FindMember("MobileInfo"));
                            if (iter_flashmobileinfo != spcltmpDom.MemberEnd() && iter_flashmobileinfo->value.IsArray())
                            {
                                spcltmpDom.RemoveMember("MobileInfo");
                                spcltmpDom.AddMember("MobileInfo", mobileinfoarr, spcltmpDom.GetAllocator());
                            }
                            else
                            {
                                spcltmpDom.AddMember("MobileInfo", mobileinfoarr, spcltmpDom.GetAllocator());
                            }

                            hl::json::Value notificationval(hl::json::kObjectType);
                            notificationval.CopyFrom(documentAll["Notification"], spcltmpDom.GetAllocator());
                            BOOST_AUTO(iter_flashnotification, spcltmpDom.FindMember("Notification"));

                            if (iter_flashnotification != spcltmpDom.MemberEnd() && iter_flashnotification->value.IsObject())
                            {
                                spcltmpDom.RemoveMember("Notification");
                                if (notificationval.IsObject())
                                {
                                    spcltmpDom.AddMember("Notification", notificationval, spcltmpDom.GetAllocator());
                                }
                            }
                            else
                            {
                                if (notificationval.IsObject())
                                {
                                    spcltmpDom.AddMember("Notification", notificationval, spcltmpDom.GetAllocator());
                                }
                            }

                            hl::json::Value filterval(hl::json::kObjectType);
                            filterval.CopyFrom(documentAll["Filter"], spcltmpDom.GetAllocator());
                            BOOST_AUTO(iter_flashfilter, spcltmpDom.FindMember("Filter"));
                            if (iter_flashfilter != spcltmpDom.MemberEnd() && iter_flashfilter->value.IsObject())
                            {

                                spcltmpDom.RemoveMember("Filter");
                                if (filterval.IsObject())
                                {
                                    spcltmpDom.AddMember("Filter", filterval, spcltmpDom.GetAllocator());
                                }
                            }
                            else
                            {
                                spcltmpDom.AddMember("Filter", filterval, spcltmpDom.GetAllocator());
                            }
                        }

                        rapidjson::StringBuffer buffer;
                        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
                        documentAll.Accept(writer);
						RsPushManage::Instance()->SetMobilePushInfoJson(buffer.GetString());
                        dev_push_service::update(RsPushManage::Instance()->GetMobilePushInfoJson(), true);
                        printJson(spcltmpDom);

                        rapidjson::StringBuffer Mb_buffer;
                        rapidjson::Writer<rapidjson::StringBuffer> Mb_writer(Mb_buffer);
                        spcltmpDom.Accept(Mb_writer);
                        mb_str = Mb_buffer.GetString();
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_MOBILEINFO, mb_str, true);
                        return rep.SetRespond(1);
                    }
                }
            }
        }
        return rep.SetRespond(0);
    }

    void action_Unsubscribe(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
        rapidjson::Value mobileinfoarr;
        std::string verifyString;
        std::string tokenFormMobile;
        std::string uuidFormMobile;
        std::string tokenFormFlash;
        std::string uuidFormFlash;

        rapidjson::Document documentVerify;
        rapidjson::Document documentAll;
        hl::json::document doc;
        hl::json::document spcltmpDom; // transfer mb_str
        mobileinfoarr.SetArray();
        documentAll.Parse(RsPushManage::Instance()->GetMobilePushInfoJson().c_str());
        if (d.IsObject())
        {
            BOOST_AUTO(iter_data, d.FindMember("data"));
            if (iter_data != d.MemberEnd() && iter_data->value.IsObject())
            {
                doc.SetObject();
                doc.CopyFrom(iter_data->value, doc.GetAllocator());
                BOOST_AUTO(iter_token, doc.FindMember("Token"));
                if (iter_token != doc.MemberEnd() && iter_token->value.IsString())
                {
                    verifyString = dev_auth_service::verifyAccessToken(iter_token->value.GetString());
                }
                else
                {
                    return rep.SetRespond(0);
                }
            }
            else
            {
                return rep.SetRespond(0);
            }
        }

        documentVerify.Parse(verifyString);
        if (documentVerify.IsObject())
        {
            BOOST_AUTO(iter_verifyToken, documentVerify.FindMember("Token"));
            if (iter_verifyToken != documentVerify.MemberEnd() && iter_verifyToken->value.IsString())
            {
                tokenFormMobile = iter_verifyToken->value.GetString();
            }
            else
            {
                return rep.SetRespond(0);
            }

            BOOST_AUTO(iter_verifyuuid, documentVerify.FindMember("UUID"));
            if (iter_verifyuuid != documentVerify.MemberEnd() && iter_verifyuuid->value.IsString())
            {
                uuidFormMobile = iter_verifyuuid->value.GetString();
            }
            else
            {
                return rep.SetRespond(0);
            }
        }
        else
        {
            return rep.SetRespond(0);
        }

        if (documentAll.IsObject())
        {
            BOOST_AUTO(iter_mobileinfo, documentAll.FindMember("MobileInfo"));
            if (iter_mobileinfo != documentAll.MemberEnd() && iter_mobileinfo->value.IsArray())
            {
                BOOST_AUTO(iter_array_begin, iter_mobileinfo->value.Begin());
                for (; iter_array_begin != iter_mobileinfo->value.End(); iter_array_begin++)
                {
                    if (iter_array_begin->IsObject())
                    {
                        BOOST_AUTO(iter_mobile, iter_array_begin->FindMember("Mobile"));
                        if (iter_mobile != iter_array_begin->MemberEnd() && iter_mobile->value.IsObject())
                        {
                            BOOST_AUTO(iter_flashtoken, iter_mobile->value.FindMember("Token"));
                            if (iter_flashtoken != iter_mobile->value.MemberEnd() && iter_flashtoken->value.IsString())
                            {
                                tokenFormFlash = iter_flashtoken->value.GetString();
                            }
                            else
                            {
                                return rep.SetRespond(0);
                            }

                            BOOST_AUTO(iter_flashuuid, iter_mobile->value.FindMember("UUID"));
                            if (iter_flashuuid != iter_mobile->value.MemberEnd() && iter_flashuuid->value.IsString())
                            {
                                uuidFormFlash = iter_flashuuid->value.GetString();
                            }
                            else
                            {
                                return rep.SetRespond(0);
                            }

                            if (tokenFormFlash == tokenFormMobile && uuidFormFlash == uuidFormMobile)
                            {
                                iter_array_begin = iter_mobileinfo->value.Erase(iter_array_begin);
                                break;
                            }

                            if (iter_array_begin + 1 == iter_mobileinfo->value.End())
                            {
                                return rep.SetRespond(0);
                            }
                        }
                        else
                        {
                            return rep.SetRespond(0);
                        }
                    }
                }
            }
            else
            {
                return rep.SetRespond(0);
            }
        }
        else
        {
            return rep.SetRespond(0);
        }

        std::string mb_str;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_MOBILEINFO, mb_str);
        spcltmpDom.Parse(mb_str.c_str());
        BOOST_AUTO(iter_mobileinfotmp, documentAll.FindMember("MobileInfo"));
        if (iter_mobileinfotmp != documentAll.MemberEnd())
        {
            mobileinfoarr.CopyFrom(iter_mobileinfotmp->value, spcltmpDom.GetAllocator());
        }

        BOOST_AUTO(iter_flashmobileinfo, spcltmpDom.FindMember("MobileInfo"));
        if (iter_flashmobileinfo != spcltmpDom.MemberEnd() && iter_flashmobileinfo->value.IsArray())
        {
            spcltmpDom.RemoveMember("MobileInfo");
            spcltmpDom.AddMember("MobileInfo", mobileinfoarr, spcltmpDom.GetAllocator());
        }
        else
        {
            spcltmpDom.AddMember("MobileInfo", mobileinfoarr, spcltmpDom.GetAllocator());
        }

        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        documentAll.Accept(writer);
        RsPushManage::Instance()->SetMobilePushInfoJson(buffer.GetString());
        dev_push_service::update(RsPushManage::Instance()->GetMobilePushInfoJson(), true);

        rapidjson::StringBuffer Mb_buffer;
        rapidjson::Writer<rapidjson::StringBuffer> Mb_writer(Mb_buffer);
        spcltmpDom.Accept(Mb_writer);
        mb_str = Mb_buffer.GetString();
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_MOBILEINFO, mb_str, true);

        return rep.SetRespond(1);
    }

    void action_QueryDefault(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        ApiObjectNode ndTypes("Types");
        ApiFixedNode<string, 2> ndStorageError("StorageError", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndStorageFull("StorageFull", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndStorageUnformatted("StorageUnformatted", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndStorageNull("StorageNull", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndStorageReadOnly("StorageReadOnly", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndMotion("Motion", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndIOAlarm("IOAlarm", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndPIRAlarm("PIRAlarm", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndSDAlarm("SD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndAiHuman("AiHuman", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndAiVehicle("AiVehicle", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndFDAlarm("FD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndADAlarm("AD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndPDAlarm("PD&VD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndPIDAlarm("PID", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndLCDAlarm("LCD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndSODAlarm("SOD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndCCAlarm("CC", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndCDAlarm("CD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndQDAlarm("QD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndRSDAlarm("RSD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndLPDAlarm("LPD", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndVTAlarm("VT", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndIntrusionAlarm("Intrusion", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndRegionEntranceAlarm("RegionEntrance", list_of("False")("True"), false, 0);
        ApiFixedNode<string, 2> ndRegionExitingAlarm("RegionExiting", list_of("False")("True"), false, 0);

        hl::json::Value objTypes(hl::json::kObjectType);

        rep.AddMember(ndStorageNull, 1, &objTypes);
        rep.AddMember(ndMotion, 1, &objTypes);
        if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
            rep.AddMember(ndIOAlarm, 1, &objTypes);
        }
        else
        {
            rep.AddMember(ndIOAlarm, 0, &objTypes);
        }

        if (pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            rep.AddMember(ndPIRAlarm, 1, &objTypes);
        }
        else
        {
            rep.AddMember(ndPIRAlarm, 0, &objTypes);
        }

        if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
            rep.AddMember(ndSDAlarm, 1, &objTypes);
        }
        else
        {
            rep.AddMember(ndSDAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            rep.AddMember(ndFDAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndFDAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            rep.AddMember(ndPDAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndPDAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            rep.AddMember(ndPIDAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndPIDAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            rep.AddMember(ndLCDAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndLCDAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            rep.AddMember(ndSODAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndSODAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            rep.AddMember(ndCCAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndCCAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            rep.AddMember(ndCDAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndCDAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            rep.AddMember(ndQDAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndQDAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
            rep.AddMember(ndRSDAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndRSDAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            rep.AddMember(ndLPDAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndLPDAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
        {
            rep.AddMember(ndVTAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndVTAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
        {
            rep.AddMember(ndIntrusionAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndIntrusionAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
        {
            rep.AddMember(ndRegionEntranceAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndRegionEntranceAlarm, 0, &objTypes);
        }

#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
        {
            rep.AddMember(ndRegionExitingAlarm, 1, &objTypes);
        }
        else
#endif
        {
            rep.AddMember(ndRegionExitingAlarm, 0, &objTypes);
        }

        rep.AddMember(ndTypes, objTypes);
        rep.SetRespond(1);
    }
#endif

#ifdef _SUPPORT_INT_V3_
    void action_getAIMutexRelation(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        ApiObjectNode ndChannelInfo("channel_info");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiArrayNode ndCategory("category", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiFixedNode<string, 14> ndType("intelligent_type");
        ApiArrayNode ndBetweenChannel("mutex_type_between_channel", 0, MAX_CHN_NUM);
        ApiObjectNode ndBetweenChannelItem("");
        ApiArrayNode ndMutexType("mutex_type", 0, E_INT_CONTROL_MAX);
        ApiFixedNode<string, E_INT_CONTROL_MAX> ndMutexTypeItem("", list_of("fd")("pvd")("pid")("lcd")("sod")("cc")("cd")("qd")("lpd")("hm")("intrusion")("region_entrance")("region_exiting")("smd"),
                                                                list_of(E_INT_CONTROL_DLFD)(E_INT_CONTROL_DLPD)(E_INT_CONTROL_PID)(E_INT_CONTROL_LCD)(E_INT_CONTROL_SOD)(E_INT_CONTROL_CC)(E_INT_CONTROL_CD)(E_INT_CONTROL_QD)(E_INT_CONTROL_LPD)(E_INT_CONTROL_HEATMAP)(E_INT_CONTROL_INTRUSION)(E_INT_CONTROL_REGIONENTRANCE)(E_INT_CONTROL_REGIONEXITING)(E_INT_CONTROL_SMD));

#if defined(_SDK_SC338Q_64M_)
        ApiFixedNode<string, 2> ndEncType("encode_type", list_of("h264+")("h265+"), list_of(0)(1));
        ApiFixedNode<string, 2> ndEncTypeItem("", list_of("h264+")("h265+"), list_of(0)(1));
#endif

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

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            ndType.Clear();
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLFD))
            {
                ndType.AddValue("fd", E_INT_CONTROL_DLFD);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLPD))
            {
                ndType.AddValue("pvd", E_INT_CONTROL_DLPD);
            }

            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_MULTITYPE))
            {
                ndType.AddValue("multitype", E_INT_CONTROL_MULTITYPE);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_PID))
            {
                ndType.AddValue("pid", E_INT_CONTROL_PID);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LCD))
            {
                ndType.AddValue("lcd", E_INT_CONTROL_LCD);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_SOD))
            {
                ndType.AddValue("sod", E_INT_CONTROL_SOD);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CC))
            {
                ndType.AddValue("cc", E_INT_CONTROL_CC);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CD))
            {
                ndType.AddValue("cd", E_INT_CONTROL_CD);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_QD))
            {
                ndType.AddValue("qd", E_INT_CONTROL_QD);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD))
            {
                ndType.AddValue("lpd", E_INT_CONTROL_LPD);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_HEATMAP))
            {
                ndType.AddValue("hm", E_INT_CONTROL_HEATMAP);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_INTRUSION))
            {
                ndType.AddValue("intrusion", E_INT_CONTROL_INTRUSION);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONENTRANCE))
            {
                ndType.AddValue("region_entrance", E_INT_CONTROL_REGIONENTRANCE);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONEXITING))
            {
                ndType.AddValue("region_exiting", E_INT_CONTROL_REGIONEXITING);
            }
            if (CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_SMD))
            {
                ndType.AddValue("smd", E_INT_CONTROL_SMD);
            }

            hl::json::Value arrMode(hl::json::kArrayType);

            for (int n = 0; n != ndType.GetUseCount(); n++)
            {
                int s32IntType = 0;
                if (ndType.GetSrcValueByIndex(n, s32IntType))
                {
                    hl::json::Value objMode(hl::json::kObjectType);
                    rep.AddMember(ndType, s32IntType, &objMode);

                    hl::json::Value jvBetweenChannelArr(hl::json::kArrayType);
                    std::map<int, int> mapMutualValue = CIntelligent::Instance()->GetMutualValue(s32Chn, (INT_CONTROL_TYPE_E)s32IntType);
                    for (auto iter = mapMutualValue.begin(); iter != mapMutualValue.end(); iter++)
                    {
                        if (iter->first == s32Chn)
                        {
                            hl::json::Value jvMutexTypeArr(hl::json::kArrayType);
                            for (int s32Type = 0; s32Type < E_INT_CONTROL_MAX; s32Type++)
                            {
                                if (CHK_BIT_UNINT(&iter->second, s32Type))
                                {
                                    rep.AddMember(ndMutexTypeItem, s32Type, &jvMutexTypeArr);
                                }
                            }

#ifdef _SDK_SC338Q_64M_
                            if (pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable && (s32IntType != E_INT_CONTROL_HEATMAP))
                            {
                                rep.AddMember(ndEncTypeItem, 0, &jvMutexTypeArr);
                                rep.AddMember(ndEncTypeItem, 1, &jvMutexTypeArr);
                            }
#endif

                            rep.AddMember(ndMutexType, jvMutexTypeArr, &objMode);
                        }
                        else
                        {
                            hl::json::Value jvBetweenChannelItemObj(hl::json::kObjectType);
                            rep.AddMember(ndChannel, iter->first, &jvBetweenChannelItemObj);
                            hl::json::Value jvMutexTypeArr(hl::json::kArrayType);
                            for (int s32Type = 0; s32Type < E_INT_CONTROL_MAX; s32Type++)
                            {
                                if (CHK_BIT_UNINT(&iter->second, s32Type))
                                {
                                    rep.AddMember(ndMutexTypeItem, s32Type, &jvMutexTypeArr);
                                }
                            }
                            rep.AddMember(ndMutexType, jvMutexTypeArr, &jvBetweenChannelItemObj);
                            rep.AddMember(ndBetweenChannelItem, jvBetweenChannelItemObj, &jvBetweenChannelArr);
                        }
                    }

                    
                    if (jvBetweenChannelArr.Size() > 0)
                    {
                        rep.AddMember(ndBetweenChannel, jvBetweenChannelArr, &objMode);
                    }

                    rep.AddMember(ndCategoryItem, objMode, &arrMode);
                }
            }

#ifdef _SDK_SC338Q_64M_
            if (pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
            {
                for (int n = 0; n != ndEncType.GetUseCount(); n++)
                {
                    int s32IntType = 0;
                    if (ndEncType.GetSrcValueByIndex(n, s32IntType))
                    {
                        hl::json::Value objMode(hl::json::kObjectType);
                        rep.AddMember(ndEncType, s32IntType, &objMode);

                        hl::json::Value arrType(hl::json::kArrayType);
                        for (int t = 0; t != ndType.GetUseCount(); t++)
                        {
                            if (ndType.GetSrcValueByIndex(n, s32IntType) && (s32IntType != E_INT_CONTROL_HEATMAP))
                            {
                                rep.AddMember(ndMutexTypeItem, s32IntType, &arrType);
                            }
                        }

                        rep.AddMember(ndMutexType, arrType, &objMode);
                        rep.AddMember(ndCategoryItem, objMode, &arrMode);
                    }
                }
            }
#endif

            hl::json::Value objChannel(hl::json::kObjectType);
            rep.AddMember(ndCategory, arrMode, &objChannel);
            rep.AddMember(vcNdChannel[s32Chn], objChannel, pChannelInfo);
        }

        return rep.SetRespond(1);
    }
#endif

    void action_getMutexRelation(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        ApiObjectNode ndChannelInfo("channel_info");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiArrayNode ndCategory("category", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiFixedNode<string, 11> ndMutexType("mutex_type");
        ApiArrayNode ndMutexRelation("mutex_relation", 0, 10);
        ApiFixedNode<string, 10> ndMutexRelationItem("", list_of("h264+")("h265+")("roi")("exposure_compensation")("shutter_manual")("time_exposure")("lpd_enhance")("320x240")("corridor_mode")("image_mode"), list_of(0)(1)(2)(3)(4)(5)(6)(7)(8)(9));

        ndMutexType.AddValue("roi", 0);
        ndMutexType.AddValue("h264+", 1);
        ndMutexType.AddValue("h265+", 2);
        ndMutexType.AddValue("lpd_enhance", 3);
        ndMutexType.AddValue("exposure_compensation", 4);
        ndMutexType.AddValue("shutter_manual", 5);
        ndMutexType.AddValue("time_exposure", 6);
        ndMutexType.AddValue("corridor_mode", 7);
        ndMutexType.AddValue("320x240", 8);

        bool bFind = false;
        bool isSupportRoi = false;

#if !defined(_SDK_SC327DE_128M_) && !defined(_SDK_SC335X_128M_) && \
    !defined(_SDK_SC335X_16M_) && !defined(__PLATFORM_NT9852X__)
        isSupportRoi = true;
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

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            hl::json::Value objChannel(hl::json::kObjectType);
            hl::json::Value arrMode(hl::json::kArrayType);

            if (isSupportRoi && pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable && pIpcJParmManage().getFuncSwitch()->SupportRoi)
            {
                {
                    hl::json::Value objMode(hl::json::kObjectType);
                    rep.AddMember(ndMutexType, 0, &objMode);

                    hl::json::Value arrType(hl::json::kArrayType);
                    rep.AddMember(ndMutexRelationItem, 0, &arrType);
                    rep.AddMember(ndMutexRelationItem, 1, &arrType);

                    rep.AddMember(ndMutexRelation, arrType, &objMode);
                    rep.AddMember(ndCategoryItem, objMode, &arrMode);
                }

                for (int i = 1; i <= 2; i++)
                {
                    hl::json::Value objMode(hl::json::kObjectType);
                    rep.AddMember(ndMutexType, i, &objMode);

                    hl::json::Value arrType(hl::json::kArrayType);
                    rep.AddMember(ndMutexRelationItem, 2, &arrType);

                    rep.AddMember(ndMutexRelation, arrType, &objMode);
                    rep.AddMember(ndCategoryItem, objMode, &arrMode);
                }
            }

#ifndef NOT_SUPPORT_LPD_ENHANCE
            {
                hl::json::Value objMode(hl::json::kObjectType);
                rep.AddMember(ndMutexType, 3, &objMode);

                hl::json::Value arrType(hl::json::kArrayType);
                for (int i = 3; i <= 5; i++)
                {
                    rep.AddMember(ndMutexRelationItem, i, &arrType);
                }
				rep.AddMember(ndMutexRelationItem, 9, &arrType); // "image_mode"

                rep.AddMember(ndMutexRelation, arrType, &objMode);
                rep.AddMember(ndCategoryItem, objMode, &arrMode);
            }

            for (int i = 4; i <= 6; i++)
            {
                hl::json::Value objMode(hl::json::kObjectType);
                rep.AddMember(ndMutexType, i, &objMode);

                hl::json::Value arrType(hl::json::kArrayType);
                rep.AddMember(ndMutexRelationItem, 6, &arrType);

                rep.AddMember(ndMutexRelation, arrType, &objMode);
                rep.AddMember(ndCategoryItem, objMode, &arrMode);
            }
#endif

            if (IsSupportCorridorMode(s32Chn))
            {
                {
                    hl::json::Value objMode(hl::json::kObjectType);
                    rep.AddMember(ndMutexType, 7, &objMode);

                    hl::json::Value arrType(hl::json::kArrayType);
                    rep.AddMember(ndMutexRelationItem, 7, &arrType);

                    rep.AddMember(ndMutexRelation, arrType, &objMode);
                    rep.AddMember(ndCategoryItem, objMode, &arrMode);
                }

                {
                    hl::json::Value objMode(hl::json::kObjectType);
                    rep.AddMember(ndMutexType, 8, &objMode);

                    hl::json::Value arrType(hl::json::kArrayType);
                    rep.AddMember(ndMutexRelationItem, 8, &arrType);

                    rep.AddMember(ndMutexRelation, arrType, &objMode);
                    rep.AddMember(ndCategoryItem, objMode, &arrMode);
                }
            }

            rep.AddMember(ndCategory, arrMode, &objChannel);
            rep.AddMember(vcNdChannel[s32Chn], objChannel, pChannelInfo);
        }

        return rep.SetRespond(1);
    }

    void apiGetPushSubscribeHandle(AutoReply &rep, hl::json::document &in)
    {
    	HTTP_API_CALL_DBG
        bSendAINotification = false;
         
        int pushNotificationMax, pushNotificationMin;
        pushNotificationMax = 30;
        pushNotificationMin = 1;

        hl::json::Value &d = rep.GetData();

        if (in.IsObject())
        {
            if (in.HasMember("data"))
            {
                hl::json::Value &MobileData = in["data"];
                if (MobileData.HasMember("app_support_ai_notification_subscribe"))
                {
                    hl::json::Value &SupportAINotificationValue = MobileData["app_support_ai_notification_subscribe"];
                    bSendAINotification = SupportAINotificationValue.GetBool();
                }
            }
        }

        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
        const IpcSysJsonPara::PushMsgParam_t *pstPushMsgParam = NULL;
        GetStructPtrM(pstPushMsgParam, IpcSysJsonPara::PushMsgParam_t, IpcSysJsonPara::TYPE_PUSHMSGPARAM);

        rapidjson::Value hddAlarm(rapidjson::kObjectType);
        hddAlarm.AddMember("Enabled", pstPushMsgParam->hddPush, cltmpAltor);
        hddAlarm.AddMember("Type", pstPushMsgParam->hddPushSub, cltmpAltor);
        spcltmpDom->AddMember("HddAlarm", hddAlarm, cltmpAltor);

        if (bSendAINotification)
        {
            rapidjson::Value notification(rapidjson::kObjectType);
            notification.AddMember("notification_interval_switch", pstPushMsgParam->pushNotificationSwitch, cltmpAltor);
            notification.AddMember("notification_interval", pstPushMsgParam->pushNotification, cltmpAltor);
            notification.AddMember("notification_interval_max", pushNotificationMax, cltmpAltor);
            notification.AddMember("notification_interval_min", pushNotificationMin, cltmpAltor);
            spcltmpDom->AddMember("Notification", notification, cltmpAltor);
        }

        rapidjson::Value ioChns(rapidjson::kArrayType);
        rapidjson::Value moChns(rapidjson::kArrayType);
        rapidjson::Value pirChns(rapidjson::kArrayType);
        rapidjson::Value smartChns(rapidjson::kArrayType);

        ioChns.PushBack(pstPushMsgParam->ioAlarm, cltmpAltor);
        moChns.PushBack(pstPushMsgParam->motionAlarm, cltmpAltor);
        pirChns.PushBack(pstPushMsgParam->pirAlarm, cltmpAltor);
        smartChns.PushBack(pstPushMsgParam->smartAlarm, cltmpAltor);

        rapidjson::Value vioAlarm(rapidjson::kObjectType);
        rapidjson::Value vmoAlarm(rapidjson::kObjectType);
        rapidjson::Value vpirAlarm(rapidjson::kObjectType);
        rapidjson::Value vsmartAlarm(rapidjson::kObjectType);

        vioAlarm.AddMember("ChnFlags", ioChns, cltmpAltor);
        vmoAlarm.AddMember("ChnFlags", moChns, cltmpAltor);
        vpirAlarm.AddMember("ChnFlags", pirChns, cltmpAltor);
        vsmartAlarm.AddMember("ChnFlags", smartChns, cltmpAltor);

        if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
            spcltmpDom->AddMember("IOAlarm", vioAlarm, cltmpAltor);
        }

        if (bSendAINotification)
        {
            spcltmpDom->AddMember("MotionAlarm", vmoAlarm, cltmpAltor);
        }

        if (pIpcJParmManage().getFuncSwitch()->PirEnable == RS_TRUE)
        {
            spcltmpDom->AddMember("PIRAlarm", vpirAlarm, cltmpAltor);
        }
#if defined(_SUPPORT_INT_V3_)
		if(CIntelligent::Instance()->HasChnSupportAiInt())
        	spcltmpDom->AddMember("SmartAlarm", vsmartAlarm, cltmpAltor);
#endif

        d.CopyFrom(*spcltmpDom, spcltmpDom->GetAllocator());
    }

    void apiSetPushSubscribeHandle(AutoReply &rep, hl::json::document &in)
    {
    	HTTP_API_CALL_DBG
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        if (!in.IsObject())
        {
            return rep.SetRespond(0, "The request data error!", "param_error", 400);
        }

        IpcSysJsonPara::PushMsgParam_t stPushMsgParam[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PUSHMSGPARAM, stPushMsgParam);

        if (!in.HasMember("data"))
            return rep.SetRespond(0, "The request data error!", "param_error", 400);

        hl::json::Value &removedata = in["data"];
        if (removedata.HasMember("HddAlarm"))
        {
            const rapidjson::Value &hddAlarm = removedata["HddAlarm"];
            if (hddAlarm.IsObject())
            {
                stPushMsgParam->hddPush = AiTools::toUInt(hddAlarm, "Enabled", 0);
                stPushMsgParam->hddPushSub = AiTools::toUInt(hddAlarm, "Type", 0);
            }
        }

        if (removedata.HasMember("Notification"))
        {
            const rapidjson::Value &Notification = removedata["Notification"];
            if (Notification.IsObject())
            {
                if (Notification.HasMember("notification_interval"))
                    stPushMsgParam->pushNotification = AiTools::toUInt(Notification, "notification_interval", 5);
                if (Notification.HasMember("notification_interval_switch"))
                    stPushMsgParam->pushNotificationSwitch = Notification["notification_interval_switch"].GetBool();
            }
        }

        if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
            if (removedata.HasMember("IOAlarm"))
            {
                const rapidjson::Value &vioAlarm = removedata["IOAlarm"];
                if (vioAlarm.IsObject())
                {
                    if (vioAlarm.HasMember("ChnFlags"))
                    {
                        const rapidjson::Value &chns = vioAlarm["ChnFlags"];
                        if (chns.IsArray())
                        {
                            for (rapidjson::SizeType i = 0; i < chns.Size(); i++)
                                stPushMsgParam->ioAlarm = chns[i].GetUint();
                        }
                    }
                }
            }
        }

        if (removedata.HasMember("MotionAlarm"))
        {
            const rapidjson::Value &vmoAlarm = removedata["MotionAlarm"];
            if (vmoAlarm.IsObject())
            {
                if (vmoAlarm.HasMember("ChnFlags"))
                {
                    const rapidjson::Value &chns = vmoAlarm["ChnFlags"];
                    if (chns.IsArray())
                    {
                        for (rapidjson::SizeType i = 0; i < chns.Size(); i++)
                            stPushMsgParam->motionAlarm = chns[i].GetUint();
                    }
                }
            }
        }

        if (pIpcJParmManage().getFuncSwitch()->PirEnable == RS_TRUE)
        {
            if (removedata.HasMember("PIRAlarm"))
            {
                const rapidjson::Value &vpirAlarm = removedata["PIRAlarm"];
                if (vpirAlarm.IsObject())
                {
                    if (vpirAlarm.HasMember("ChnFlags"))
                    {
                        const rapidjson::Value &chns = vpirAlarm["ChnFlags"];
                        if (chns.IsArray())
                        {
                            for (rapidjson::SizeType i = 0; i < chns.Size(); i++)
                                stPushMsgParam->pirAlarm = chns[i].GetUint();
                        }
                    }
                }
            }
        }

#if defined(_SUPPORT_INT_V3_)
        if (removedata.HasMember("SmartAlarm"))
        {
            const rapidjson::Value &vsmartAlarm = removedata["SmartAlarm"];
            if (vsmartAlarm.IsObject())
            {
                if (vsmartAlarm.HasMember("ChnFlags"))
                {
                    const rapidjson::Value &chns = vsmartAlarm["ChnFlags"];
                    if (chns.IsArray())
                    {
                        for (rapidjson::SizeType i = 0; i < chns.Size(); i++)
                            stPushMsgParam->smartAlarm = chns[i].GetUint();
                    }
                }
            }
        }
#endif

        RS_S8 port[8] = "";
        RS_S8 host[32] = "";
        RS_S8 P2pUid[32] = "";
        int tNotification = stPushMsgParam->pushNotification * 60;

        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PUSHMSGPARAM, stPushMsgParam, true);
    }

    void action_getPushSubscribe(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        string user_name = info->user;
        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
            return;

        apiGetPushSubscribeHandle(rep, d);
    }

    void action_setPushSubscribe(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        string user_name = info->user;
        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
            return;

        apiSetPushSubscribeHandle(rep, d);
    }

    void action_getTransmissionKey(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_TRANSKEY);
    }

#ifdef SUPPORT_AUXILIARY_WINDOW_ENCODE
    struct process_auxiliary_window_data
    {
        process_auxiliary_window_data()
        {
            std::map<unsigned int, const boost::shared_ptr<rs_buffer::asyn_read>>::iterator iter = g_syncReaderId[0].find(MENC_TYPE_AUXILIARY_WINDOW);
            if (iter != g_syncReaderId[0].end())
            {
                g_syncReaderId[0][MENC_TYPE_AUXILIARY_WINDOW]->read(std::bind(&process_auxiliary_window_data::auxilirayWindowDataCb, this, std::placeholders::_1));
            }
        }

    private:
        void auxilirayWindowDataCb(const rs_buffer::weak_buffer &wb)
        {
            rs_buffer::shared_buffer sb = wb;
            ho::lock_guard lock(m_muAuxWin);
            RSFrameHead *rh = (RSFrameHead *)sb.data();
            if (rh->FrameType == RSIFrame && rh->FrameSize > 100)
            {
                m_wbAuxWin.push_back(wb);
            }
            g_syncReaderId[0][MENC_TYPE_AUXILIARY_WINDOW]->read(std::bind(&process_auxiliary_window_data::auxilirayWindowDataCb, this, std::placeholders::_1));
        }

    public:
        ho::mutex m_muAuxWin;
        std::list<rs_buffer::weak_buffer> m_wbAuxWin;
    };
#endif

    static bool CheckResolution(const char *SnapResolution, RS_S32 *imgWidth, RS_S32 *imgHeight, std::list<string> &res_list)
    {
        if (sscanf(SnapResolution, "%d x %d", imgWidth, imgHeight) != 2)
        {
            return RS_FALSE;
        }

        std::list<string>::iterator it;
        for (it = res_list.begin(); it != res_list.end(); it++)
        {
            if (strcmp(SnapResolution, (*it).c_str()) == 0)
            {
                return RS_TRUE;
            }
        }

        int width, height;
        int pixel = 0;
        int imgPixel = (*imgWidth) * (*imgHeight);
        std::vector<int> veResDValue;
        for (it = res_list.begin(); it != res_list.end(); it++)
        {
            sscanf_s((*it).c_str(), "%d x %d", &width, &height);
            pixel = width * height;
            veResDValue.push_back(abs(imgPixel - pixel));
        }

        std::vector<int>::iterator first_value = veResDValue.begin();
        std::vector<int>::iterator min_value = std::min_element(veResDValue.begin(), veResDValue.end());
        int dis_value = std::distance(first_value, min_value);
        it = res_list.begin();
        std::advance(it, dis_value);
        sscanf_s((*it).c_str(), "%d x %d", imgWidth, imgHeight);

        return RS_TRUE;
    }

    void Handle_SnapResolution(int s32Chn, std::list<string> &res_list)
    {
#ifdef _SUPPORT_THERMAL_
        if (s32Chn == 1) 
        {
            res_list.push_back("640x480");
            res_list.push_back("1280x720");
            res_list.push_back("320x240");
        }
        else
#endif
        {
#if defined(_SDK_NT98528_) || defined(_SDK_NT98529_) || (defined(__PLATFORM_MTK_SSC379G__) && defined(__RS_DOME__))
            if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC8238_4K ||
                ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX415 ||
                ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC850SL ||
                ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_OS08C10)
            {
                res_list.push_back("640x480");
                res_list.push_back("3840x2160");
                res_list.push_back("3072x1728");
                res_list.push_back("2592x1944");
                res_list.push_back("2592x1520");
                res_list.push_back("2304x1296");
                res_list.push_back("1920x1080");
                res_list.push_back("1280x960");
                res_list.push_back("1280x720");
                res_list.push_back("320x240");
            }
            else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC4210)
            {
                res_list.push_back("640x480");
                res_list.push_back("2560x1440");
                res_list.push_back("2304x1296");
                res_list.push_back("1920x1080");
                res_list.push_back("1280x720");
                res_list.push_back("320x240");
            }
            else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_OV12895_12M)
            {
                res_list.push_back("640x480");
                res_list.push_back("3840x2160");
                res_list.push_back("3072x1728");
                res_list.push_back("2592x1944");
                res_list.push_back("2592x1520");
                res_list.push_back("2304x1296");
                res_list.push_back("1920x1080");
                res_list.push_back("1280x720");
                res_list.push_back("320x240");
            }
            else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX307_2M ||
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC200AI)
            {
                res_list.push_back("640x480");
                res_list.push_back("1920x1080");
                res_list.push_back("1280x960");
                res_list.push_back("1280x720");
                res_list.push_back("320x240");
            }
            else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC500AI_SLAVE)
            {
                res_list.push_back("1024x288");
                res_list.push_back("1536x432");
                res_list.push_back("2048x576");
            }
            else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_OS05A20)
            {
                res_list.push_back("640x480");
                res_list.push_back("1920x1080");
                res_list.push_back("1280x960");
                res_list.push_back("1280x720");
                res_list.push_back("320x240");
            }
            else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SP8235)
            {
                res_list.push_back("640x480");
                res_list.push_back("4512x2512");
                res_list.push_back("3840x2160");
                res_list.push_back("3072x1728");
                res_list.push_back("2592x1944");
                res_list.push_back("2592x1520");
                res_list.push_back("2304x1296");
                res_list.push_back("1920x1080");
                res_list.push_back("1280x720");
                res_list.push_back("320x240");
            }
#elif defined(_SDK_NT98525_)
            if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC500AI)
            {
                res_list.push_back("640x480");
                res_list.push_back("2880x1620");
                res_list.push_back("2592x1520");
                res_list.push_back("2304x1296");
                res_list.push_back("1920x1080");
                res_list.push_back("1280x960");
                res_list.push_back("1280x720");
                res_list.push_back("320x240");
            }
#elif defined(__PLATFORM_MTK_SSC335X__)
            res_list.push_back("640x480");
            res_list.push_back("1280x720");
#elif defined(__PLATFORM_MTK_SSC327DE__)
            res_list.push_back("640x480");
            res_list.push_back("1280x720");
            res_list.push_back("320x240");
#elif defined(_SDK_SC339G_128M_) || defined(__PLATFORM_MTK_SSC369G__) || defined(_SDK_SC30KQ_128M_) || defined(__PLATFORM_MTK_SSC379G__) || defined(_SDK_NT98539_)
            res_list.push_back("640x480");
            res_list.push_back("1920x1080");
            res_list.push_back("1280x960");
            res_list.push_back("1280x720");
            res_list.push_back("320x240");
#elif defined(_SDK_SC338Q_64M_)
            res_list.push_back("640x480");
            res_list.push_back("1280x720");
            res_list.push_back("320x240");
#elif defined(__PLATFORM_NT9856X__)
            res_list.push_back("640x480");
#else
            res_list.push_back("640x480");
            res_list.push_back("320x240");
#endif
        }

        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
    #ifdef __PLATFORM_MTK_SSC339G__
        if (pCamera[s32Chn].Rotate % 2 != 0)
    #elif _SDK_NT98529_  
        if ((pCamera[s32Chn].Rotate % 2 != 0) && pIpcJParmManage().getFuncSwitch()->CGJFlag)
    #endif 
        {
            for(auto it = res_list.begin(); it != res_list.end(); it++)
            {
                if(*it == "320x240")
                {
                    res_list.erase(it);
                    break;
                }
            }
        }
    }

    void action_Snapshot(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!UserManage::canPreview(atoi(user_name.c_str()), -1))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiRangeNode<int> ndImageTime("img_time", 0, 0x7fffffff);
        ApiRangeNode<string> ndImageEncode("img_encode", 0, 128);
        ApiRangeNode<string> ndImageFormat("img_format", 0, 128);
        ApiRangeNode<string> ndImageData("img_data");
        ApiRangeNode<string> ndSnapshotResolution("snapshot_resolution", 0, 128);
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);

        if (type == ACTION_RANGE)
        {
            ApiArrayNode ndChannelInfo("channel_info", 0, MAX_CHN_NUM);
            hl::json::Value &jChninfo = rep.AddMemberRange(ndChannelInfo);

            ApiRangeNode<string> ndResolution("snapshot_resolution");

            rep.AddMemberRange(ndImageEncode);
            rep.AddMemberRange(ndImageFormat);

            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                std::list<string> res_list;
                Handle_SnapResolution(i, res_list);
                ApiFixedNode<string, 16> ndInfo("", res_list, false, 0);
                std::string describe_info = "The resolution of the image is no more than " + res_list.front();

                hl::json::Value objInfo(rapidjson::kObjectType);
                hl::json::Value objChn(rapidjson::kObjectType);

                rep.AddMember(ndChannel, i, &objChn);
                rep.AddMemberRange(ndInfo, &objInfo, describe_info);
                rep.AddMember(ndResolution, objInfo, &objChn);
                rep.AddItemsMemberRange(objChn, &jChninfo);
            }
        }
        else if (type == ACTION_GET)
        {
#ifdef SUPPORT_AUXILIARY_WINDOW_ENCODE
            static struct process_auxiliary_window_data *pstAuxWinDataHandle = NULL;
            if (NULL == pstAuxWinDataHandle)
            {
                pstAuxWinDataHandle = new process_auxiliary_window_data;
            }

            if (pstAuxWinDataHandle->m_wbAuxWin.size() > 0)
            {
                ho::lock_guard lock(pstAuxWinDataHandle->m_muAuxWin);
                rs_buffer::shared_buffer sb = pstAuxWinDataHandle->m_wbAuxWin.front();
                pstAuxWinDataHandle->m_wbAuxWin.pop_front();

                if (NULL != sb.data())
                {
                    boost::shared_ptr<char> encodeData((char *)malloc(3 * sb.size()), &free);
                    rs_memset_s(encodeData.get(), 3 * sb.size(), 0, 3 * sb.size());
                    base64_bits_to_64((unsigned char *)encodeData.get(), (unsigned char *)sb.data() + sizeof(RSFrameHead), sb.size());

                    RSFrameHead *pstFrameHead = (RSFrameHead *)sb.data();
                    rep.AddMember(ndImageTime, (int)pstFrameHead->Time);
                    std::string image_encode = "base64";
                    rep.AddMember(ndImageEncode, image_encode);
                    std::string image_format = "image/jpeg";
                    rep.AddMember(ndImageFormat, image_format);

                    hl::json::Value strImgData(rapidjson::kStringType);
                    strImgData.SetString(encodeData.get(), strlen(encodeData.get()), rep.GetDoc().GetAllocator());
                    rep.AddMember(ndImageData, strImgData);
                }

                pstAuxWinDataHandle->m_wbAuxWin.clear();
            }
#else
            int s32Chn = 0;
            if (!rep.FindMember(ndChannel, s32Chn))
            {
                s32Chn = 0;
            }

            string tResolution;
            RS_S32 imgWidth = 0;
            RS_S32 imgHeight = 0;
            RS_S32 CheckRes = 0;
            std::list<string> res_list;
            Handle_SnapResolution(s32Chn, res_list);

            if (rep.FindMember(ndSnapshotResolution, tResolution))
            {
                if (!CheckResolution(tResolution.c_str(), &imgWidth, &imgHeight, res_list))
                {
                    imgWidth = 640;
                    imgHeight = 480;
                }
            }

            SnapManager::Image img;
            if (!SnapManager::GetImage(img, s32Chn, imgWidth, imgHeight))
            {
                DEBUG("get image failed, retry one time...");
                mSleep(500);

                if (!SnapManager::GetImage(img, s32Chn, imgWidth, imgHeight))
                {
                    DEBUG("get image failed ...");
                    return rep.SetRespond(0, "get image error!", "server error", 502);
                }
            }

            SnapBuffer buff;
            buff.resize((img.Data.size() / 3 + 3) * 4);
            base64_bits_to_64((unsigned char *)buff.data(), (unsigned char *)img.Data.data(), img.Data.size());

            rep.AddMember(ndImageTime, (int)img.FrameHead.Time);
            std::string image_encode = "base64";
            rep.AddMember(ndImageEncode, image_encode);
            std::string image_format = "image/jpeg";
            rep.AddMember(ndImageFormat, image_format);
            char res_buf[12] = {0};
            rs_sprintf_s(res_buf, sizeof(res_buf), "%dx%d", imgWidth, imgHeight);
            std::string image_res = res_buf;
            rep.AddMember(ndSnapshotResolution, image_res);

            hl::json::Value strImgData(rapidjson::kStringType);
            strImgData.SetString(buff.data(), strlen(buff.data()), rep.GetDoc().GetAllocator());
            rep.AddMember(ndImageData, strImgData);
#endif
        }

        return rep.SetRespond(1);
    }

    void action_getSnapshot(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

		if(sid == PASSTHOUGH_SID)
		{
			postWebEvent(info, handle, ACTION_GET, AST_Snapshot);
		}
		else
		{
	        pSessionManage()->pushSnapList(*v, handle, user_name, remoteip, sid, ACTION_GET, AST_Snapshot);
		}
    }

    void action_rangeSnapshot(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

		if(sid == PASSTHOUGH_SID)
		{
			postWebEvent(info, handle, ACTION_RANGE, AST_Snapshot);
		}
		else
		{
        	pSessionManage()->pushSnapList(*v, handle, user_name, remoteip, sid, ACTION_RANGE, AST_Snapshot);
		}
    }

    void action_getOnvifSnapshot(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        int chno = 0;
        string query = info->req.get_header_value("query");
        if (strstr(query.c_str(), "Profile_101") != NULL || strstr(query.c_str(), "Profile_102") != NULL || strstr(query.c_str(), "Profile_103") != NULL)
        {
            chno = 0;
        }
        else if (strstr(query.c_str(), "Profile_201") != NULL || strstr(query.c_str(), "Profile_202") != NULL || strstr(query.c_str(), "Profile_203") != NULL)
        {
            chno = 1;
        }
        else if (strstr(query.c_str(), "Profile_301") != NULL || strstr(query.c_str(), "Profile_302") != NULL)
        {
            chno = 2;
        }
        else if (strstr(query.c_str(), "Profile_401") != NULL || strstr(query.c_str(), "Profile_402") != NULL)
        {
            chno = 3;
        }

        SnapManager::Image img;

#ifndef _SUPPORT_URMETHTTP_
#if defined(_SDK_SC30KD_64M_) || defined(__PLATFORM_NT9856X__)
        if (!SnapManager::GetImage(img, chno, 640, 480))
#else
        if (!SnapManager::GetImage(img, chno, 320, 240))
#endif
#else
        if (!SnapManager::GetImage(img, chno, 1280, 720))
#endif
        {
            AutoReply rep(*v, handle, info->user, info->remote_ip);
            return rep.SetRespond(0, "get image error!", "server error", 502);
        }

        boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
        rep->set_code((hl::http::reply::status_code_enum)200);
        rep->set_content_type("image/jpeg");
        rep->set_content((void *)img.Data.data(), (size_t)img.Data.size());
        handle(rep);
    }

    void action_getScreenSnapshot(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        AutoReply rep(*v, handle, info->user, info->remote_ip);
        ApiRangeNode<int> ndImageTime("img_time", 0, 0x7fffffff);
        ApiRangeNode<string> ndImageEncode("img_encode", 0, 128);
        ApiRangeNode<string> ndImageFormat("img_format", 0, 128);
        ApiRangeNode<string> ndImageData("img_data");

        string tResolution;
        RS_S32 imgWidth = 0;
        RS_S32 imgHeight = 0;
        int s32Chn = 0;
        Resolution_E enDstRes = MediaManage::MediaSnapResolutuonConfig(s32Chn);
        Size_t stSize = GetImageSize(enDstRes);

        SnapManager::Image img;
        if (!SnapManager::GetImage(img, s32Chn, stSize.w, stSize.h))
        {
            DEBUG("get image failed ...");
            return rep.SetRespond(0, "get image error!", "server error", 502);
        }

        SnapBuffer buff;
        buff.resize((img.Data.size() / 3 + 3) * 4);
        base64_bits_to_64((unsigned char *)buff.data(), (unsigned char *)img.Data.data(), img.Data.size());

        rep.AddMember(ndImageTime, (int)img.FrameHead.Time);
        std::string image_encode = "base64";
        rep.AddMember(ndImageEncode, image_encode);
        std::string image_format = "image/jpeg";
        rep.AddMember(ndImageFormat, image_format);

        hl::json::Value strImgData(rapidjson::kStringType);
        strImgData.SetString(buff.data(), strlen(buff.data()), rep.GetDoc().GetAllocator());
        rep.AddMember(ndImageData, strImgData);
        return rep.SetRespond(1);
    }

    void action_LightSirenConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);

        ApiNode<bool> ndLightEnable("floodlight_switch");
        ApiRangeNode<int> ndLightMode("floodlight_mode", 0, 1);
        ApiRangeNode<int> ndLightValue("floodlight_value", 1, 100);
        ApiRangeNode<int> ndLightValueRange("floodlight_value_range", 1, 100);
        ApiRangeNode<int> ndStrobeFrequency("floodlight_strobe_frequency", 0, 2);
        ApiNode<bool> ndSirenAlarmEnable("audioAlarm_switch");
        ApiRangeNode<int> ndSirenValue("audioAlarm_value", 1, 10);
        ApiRangeNode<int> ndSirenValueRange("audioAlarm_value_range", 1, 10);
        ApiNode<bool> ndintelligentEnable("intelligent_switch");
        ApiNode<bool> ndEnforcerLightSwitch("redBlueLight_switch");

        bool bFind = false;
        int s32Chn = 0, s32Index = 0;

        if ((!rep.FindMember(ndChannel, s32Chn)) ||
            (s32Chn < 0) || (s32Chn >= MAX_CHN_NUM))
        {
            return rep.SetRespond(0, "The requested channel number error!");
        }

        if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
        {
            s32Index = s32Chn;
        }
        else
        {
            s32Index = 0;
        }

        if (type == ACTION_GET)
        {
            const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
            GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);
            const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
            GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
            const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
            GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
            unsigned int u32ChnParamBit = 0;
            int ParamErrorflag = 0;
            IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);

            rep.AddMember(ndChannel, s32Chn);
            if (pCamera[s32Index].ImageSetting != 3) 
            {
                rep.AddMember(ndLightMode, pstFloodLightParam[s32Index].FloodLightMode);
            }

            if (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode == RS_FALSE)
            {
                rep.AddMember(ndLightValue, pstPreviewCtrl[s32Index].FloodLightValue);
                rep.AddMemberRange(ndLightValueRange);
            }

            if(pstPreviewCtrl[s32Index].FloodLightMode > 1)
            {
                ParamErrorflag = 1;
                stPreviewCtrl[s32Index].FloodLightMode = 0;
                rep.AddMember(ndLightEnable, stPreviewCtrl[s32Index].FloodLightMode);
            }
            else
            {
                rep.AddMember(ndLightEnable, pstPreviewCtrl[s32Index].FloodLightMode);
            }
            if(pstPreviewCtrl[0].AudioAlarmSwitch > 1)
            {
                ParamErrorflag = 1;
                stPreviewCtrl[0].AudioAlarmSwitch = 0;
                rep.AddMember(ndSirenAlarmEnable, stPreviewCtrl[0].AudioAlarmSwitch);
            }
            else
            {
                rep.AddMember(ndSirenAlarmEnable, pstPreviewCtrl[0].AudioAlarmSwitch);
            }
            if(pstPreviewCtrl[0].EnforcerLightSwitch > 1)
            {
                ParamErrorflag = 1;
                stPreviewCtrl[0].EnforcerLightSwitch = 0;
                rep.AddMember(ndEnforcerLightSwitch, stPreviewCtrl[0].EnforcerLightSwitch);
            }
            else
            {
                rep.AddMember(ndEnforcerLightSwitch, pstPreviewCtrl[0].EnforcerLightSwitch);
            }

            rep.AddMember(ndStrobeFrequency, pstFloodLightParam[s32Index].StrobeFrequency);
            rep.AddMember(ndSirenValue, pstVolumeParam->SirenVolume);
            rep.AddMemberRange(ndSirenValueRange);

            if(ParamErrorflag)
            {
                 SET_BIT_UNINT(&u32ChnParamBit, 0); 
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, u32ChnParamBit, true);
            }

#ifdef _SUPPORT_INT_V3_
            if (pIpcJParmManage().getFuncSwitch()->IntCrossEnable)
            {
                rep.AddMember(ndintelligentEnable, pstPreviewCtrl[0].IntCrossSwitch ? 0 : 1);
            }
#endif
        }
        else if (type == ACTION_SET)
        {
            int nValue = 0;
            unsigned int u32ChnParamBit = 0;

            IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
            IpcSysJsonPara::FloodLightParam_t stFloodLightParam[MAX_CHN_NUM];
            IpcSysJsonPara::VolumeParam_t stVolumeParam,stVolumeParamBP;

            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParamBP);

            rep.FindMember(ndChannel, s32Chn);

            if (rep.FindMember(ndLightEnable, nValue))
            {
                stPreviewCtrl[s32Index].FloodLightMode = nValue;
            }

            if (rep.FindMember(ndSirenAlarmEnable, nValue))
            {
                stPreviewCtrl[0].AudioAlarmSwitch = nValue;
                if (stPreviewCtrl[0].AudioAlarmSwitch &&
                    (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser())) 
                {
                    return rep.SetRespond(0, "siren & dualtalk conflict", "talkbacking_cannot_siren");
                }
            }

            if (rep.FindMember(ndSirenValue, nValue))
            {
                stVolumeParam.SirenVolume = nValue;
            }

            if (rep.FindMember(ndLightMode, nValue))
            {
                stFloodLightParam[s32Index].FloodLightMode = nValue;
            }

            if (rep.FindMember(ndLightValue, nValue))
            {
                stPreviewCtrl[s32Index].FloodLightValue = nValue;
            }

            if (rep.FindMember(ndStrobeFrequency, nValue))
            {
                stFloodLightParam[s32Index].StrobeFrequency = nValue;
            }

            if (rep.FindMember(ndEnforcerLightSwitch, nValue))
            {
                stPreviewCtrl[0].EnforcerLightSwitch = nValue;
            }

#ifdef _SUPPORT_INT_V3_
            if (pIpcJParmManage().getFuncSwitch()->IntCrossEnable)
            {
                if (rep.FindMember(ndintelligentEnable, nValue))
                {
                    stPreviewCtrl[0].IntCrossSwitch = nValue ? 0 : 1;
                }
            }
#endif

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (stPreviewCtrl[s32Index].FloodLightMode != stPreviewCtrlBp[s32Index].FloodLightMode)
            {
                LightSiren_Manager::Instance()->remote_config_floodlight(s32Index, stPreviewCtrl[s32Index].FloodLightMode, false);
                httpoptlog::WebEventOptLog optlog(NET_CLT_OSDSET, atoi(user_name.c_str()), remoteip, "WhiteLight");
                auto it = ApiSessionManage::instanc()->m_ManualFlag.find("floodlight");
				it->second = stPreviewCtrl[s32Index].FloodLightMode;
            }

            if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
            {
                if (stPreviewCtrl[0].AudioAlarmSwitch != stPreviewCtrlBp[0].AudioAlarmSwitch)
                {
					if(stPreviewCtrl[0].AudioAlarmSwitch)
                    {
                        for(int i = LightSiren_Manager::LSM_MOTION_E; i < LightSiren_Manager::LSM_MAX; i++)
                        {
                            if (CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, i))
                            {
                                CLR_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, i);
                            }
                        }
                    }
                    LightSiren_Manager::Instance()->remote_config_siren(stPreviewCtrl[0].AudioAlarmSwitch, false);
                    httpoptlog::WebEventOptLog optlog(NET_CLT_OSDSET, atoi(user_name.c_str()), remoteip, "Siren");
                    auto it = ApiSessionManage::instanc()->m_ManualFlag.find("siren");
					it->second = stPreviewCtrl[0].AudioAlarmSwitch;
                }
            }

            if (stPreviewCtrl[0].EnforcerLightSwitch != stPreviewCtrlBp[0].EnforcerLightSwitch)
            {
                LightSiren_Manager::Instance()->remote_config_enforcerlight(stPreviewCtrl[0].EnforcerLightSwitch, false);
                httpoptlog::WebEventOptLog optlog(NET_CLT_OSDSET, atoi(user_name.c_str()), remoteip, "RedBlueLight");
                auto it = ApiSessionManage::instanc()->m_ManualFlag.find("enforcerlight");
				it->second = stPreviewCtrl[0].EnforcerLightSwitch;
            }

            
            if (IrCutManage::Instance()->GetCurImgMode(s32Index) == 0 && pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
            {
                stPreviewCtrl[s32Index].FloodLightMode = SWITCH_OFF;
            }

            if(memcmp(&stVolumeParam, &stVolumeParamBP, sizeof(stVolumeParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVolumeParamBP, &stVolumeParam);
            }  
            SET_BIT_UNINT(&u32ChnParamBit, s32Index); 
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, u32ChnParamBit, false);
            SET_BIT_UNINT(&u32ChnParamBit, 0); 
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, u32ChnParamBit, false);
        }

        return rep.SetRespond(1);
    }

    void action_getLightSirenInfo(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_LightSirenControl);
    }

    void action_ControlLightSiren(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_LightSirenControl);
    }

    void action_ManulAlarmControl(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);
	
		if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
		{
			rep.SetRespond(0, "No permission!", "no_permission");
			return;
		}

        char buf[32] = {0};
        string Transfer;
        for (int i = 0; i < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; ++i) // Local IO
        {
            rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
            rs_sprintf_s(buf, sizeof(buf), "Local->%d", i + 1);
            Transfer = buf;
            ApiNode<bool> Local(Transfer);
            int nValue = 0;
            if (type == ACTION_GET)
            {
                rep.AddMember(Local, AlarmIO::Instance()->GetCurOutputState(i));
            }
            else if (type == ACTION_SET)
            {
                if (rep.FindMember(Local, nValue))
                {
                    AlarmIO::Instance()->RemoteCtrlOutput(i, nValue ? true : false);
                    auto it = ApiSessionManage::instanc()->m_ManualFlag.find("IO");
					it->second = nValue;
                }
            }
        }
        return rep.SetRespond(1);
    }

    void action_getManulAlarmControl(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_ManulalarmControl);
    }

    void action_setManulAlarmControl(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_ManulalarmControl);
    }

    void action_ftpUpgradeHandle(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type, bool isFtp)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type || ACTION_TEST == type) && !UserManage::checkAdminUser(user_name.c_str()))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        if (pIpcJParmManage().getFuncSwitch()->FtpUpgradeEnable == RS_FALSE)
        {
            return rep.SetRespond(0, "not support");
        }

        ApiRangeNode<string> ftpIpNode("ftp_addr", 0, 64);
        ApiRangeNode<int> ftpPortNode("ftp_port", 1, 65535);
        ApiRangeNode<string> usernameNode("username", 0, 64);
        ApiRangeNode<string> upwdNode("user_pwd", 0, 32);
        ApiNode<bool> emptyPwdNode("user_pwd_empty");
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<string> ftpPathNode("ftp_path", 0, 128);
        ApiRangeNode<string> curVerNode("cur_version", 0, 64);
        ApiRangeNode<string> newVerNode("new_version", 0, 64);
        ApiFixedNode<string, 4> buttonsNode("ftp_buttons", list_of("Save")("Refresh")("Check")("Upgrade"), false, 0);
        ApiNode<bool> ndCheckUpdatesEnable("check_for_updates");
        ApiNode<bool> ndonlineUpgradeEnable("online_upgrade"); 
        ApiNode<bool> ipcOnlineUpgradeTip("ipc_online_upgrade_tip");
        ApiNode<bool> ndUpgradeButton("Upgrade_button");
        ApiNode<bool> ndOperationTestUpgrade("operation_test_upgrade");
        ApiNode<bool> ndTestUpgrade("test_upgrade");
        ApiNode<bool> ndFtpUpdateVisible("ftp_upgrade_visible");
        ApiRangeNode<string> ndKey("key", 0, 1024); 

         
        ApiObjectNode ndUrlKey("url_key");
        ApiObjectNode ndInfoFileUrl("info_file_url"); 

        string Transfer;
        bool bFind = false;
        int nValue = 0;

        ApiFixedNode<string, 4> ndOnlineUpgradeTips("online_upgrade_tips", list_of("Server Address example:")("protocol://hostname[:port]/path")("(s)ftp://192.168.1.100:23/device/upgradePackage")("http(s)://192.168.1.100:80/device/upgradePackage"), false, 0);

        if (ACTION_RANGE == type)
        {
            #ifndef _SUPPOR_CERTIFICATIONS_
            rep.AddMemberRange(usernameNode);
            rep.AddMemberRange(upwdNode);
            rep.AddMemberRange(emptyPwdNode);
            rep.AddMemberRange(ftpPathNode);
            rep.AddMemberRange(curVerNode);
            rep.AddMemberRange(newVerNode);
            rep.AddMemberRange(ndCheckUpdatesEnable);
            rep.AddMemberRange(ndonlineUpgradeEnable);
            rep.AddMember(ipcOnlineUpgradeTip, true);
            #endif
            rep.AddMemberRange(ndUpgradeButton);
            rep.AddMember(ndFtpUpdateVisible, false);
            #ifndef _SUPPOR_CERTIFICATIONS_
            std::string tdesc = "Used to control whether the button is displayed!";
            rep.AddMemberRange(buttonsNode, NULL, tdesc);

            rep.AddMemberRange(ndOnlineUpgradeTips);
            #endif
        }
        else if (ACTION_GET == type)
        {
            int nvalue = 0;
            if (rep.FindMember(ndOperationTestUpgrade, nvalue))
            {
                if (nvalue)
                    rep.AddMember(ndTestUpgrade, MainThread::Instance()->m_isTestPath);
            }
            else
            {
                const IpcSysJsonPara::FtpUpgradeParam_t *pstFtpUpgradeParam = NULL;
                GetStructPtrM(pstFtpUpgradeParam, IpcSysJsonPara::FtpUpgradeParam_t, IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);

                Transfer.clear();
                Transfer = pstFtpUpgradeParam->UserName;
                rep.AddMember(usernameNode, Transfer);
                bool f_pwdempty = (strlen(pstFtpUpgradeParam->UserPwd) > 0) ? false : true;
                rep.AddMember(emptyPwdNode, f_pwdempty);

                Transfer = "";
                rep.AddMember(upwdNode, Transfer);

                Transfer.clear();
                Transfer = pstFtpUpgradeParam->FtpPath;
                rep.AddMember(ftpPathNode, Transfer);
                rep.AddMember(ndCheckUpdatesEnable, pstFtpUpgradeParam->FtpAutoTestSwitch);
                rep.AddMember(ndonlineUpgradeEnable, true);

                const hl::json::Value &objInfo = rep.FindMember(ndUrlKey, bFind);
                if (bFind && objInfo.IsObject())
                {
                    string peer_key;
                    if (rep.FindMember(ndseq, nValue, &objInfo) && rep.FindMember(ndPeerKey, peer_key, &objInfo))
                    {
                        int seq = -1;
                        string key, cipher;
                        Transfer.clear();
                        Transfer = GetOnlineUpgradeURL(FW_VER_FILE, true);
                        if (RSKeyAgreenment::instance()->encrypt(peer_key, key, Transfer, cipher) && Transfer.size())
                        {
                            hl::json::Value urlInfo(hl::json::kObjectType);
                            rep.AddMember(ndcipher, cipher, &urlInfo);
                            rep.AddMember(ndseq, nValue, &urlInfo);
                            rep.AddMember(ndKey, key, &urlInfo);
                            rep.AddMember(ndInfoFileUrl, urlInfo);
                        }
                    }
                }
            }
        }
        else if (ACTION_SET == type)
        {
            httpoptlog::WebEventOptLog optlog(NET_CLT_MAINTAIN, atoi(user_name.c_str()), remoteip, "Online Upgrade Save");
            int nvalue = 0;
            if (rep.FindMember(ndOperationTestUpgrade, nvalue))
            {
                if (nvalue)
                {
                    if (rep.FindMember(ndTestUpgrade, nvalue))
                    {
                        MainThread::Instance()->m_isTestPath = (nvalue != 0 ? RS_TRUE : RS_FALSE);
                    }
                }
            }
            else
            {
                IpcSysJsonPara::FtpUpgradeParam_t stFtpUpgradeParam, stFtpUpgradeParamBp;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE, stFtpUpgradeParam);
                rs_memcpy_s(&stFtpUpgradeParamBp, sizeof(IpcSysJsonPara::FtpUpgradeParam_t), &stFtpUpgradeParam, sizeof(IpcSysJsonPara::FtpUpgradeParam_t));

                int nvalue = 0;

                if (rep.FindMember(ndCheckUpdatesEnable, nvalue))
                {
                    stFtpUpgradeParam.FtpAutoTestSwitch = nvalue;
                }

                if (rep.FindMember(usernameNode, Transfer))
                {
                    rs_strncpy_s(stFtpUpgradeParam.UserName, sizeof(stFtpUpgradeParam.UserName), Transfer.c_str(), sizeof(stFtpUpgradeParam.UserName) - 1);
                }

                if (rep.FindMember(ftpPathNode, Transfer))
                {
                    rs_strncpy_s(stFtpUpgradeParam.FtpPath, sizeof(stFtpUpgradeParam.FtpPath), Transfer.c_str(), sizeof(stFtpUpgradeParam.FtpPath) - 1);
                }

                const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
                if (bFind && objInfo.IsObject())
                {
                    string peer_key;
                    if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                        rep.FindMember(ndPeerKey, peer_key, &objInfo))
                    {
                        string out;
                        if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                        {
                            rs_strncpy_s(stFtpUpgradeParam.UserPwd, sizeof(stFtpUpgradeParam.UserPwd), out.c_str(), sizeof(stFtpUpgradeParam.UserPwd) - 1);
                        }
                        else
                        {
                            Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                            rep.AddInValidMember(Transfer);
                        }
                    }
                }

                if (rep.FindMember(upwdNode, Transfer) && Transfer.empty())
                {
                    rs_memset_s(stFtpUpgradeParam.UserPwd, sizeof(stFtpUpgradeParam.UserPwd), 0, sizeof(stFtpUpgradeParam.UserPwd));
                }
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE, stFtpUpgradeParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE, &stFtpUpgradeParamBp, &stFtpUpgradeParam);
            }
        }
        else if (ACTION_TEST == type)
        {
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
            bool bret = false;
            int NewGrade = 1;
            dlupgrade::ChkVerResult chkRes = dlupgrade::CHK_VER_RES_NO_NEWVER;
            std::string curVer, newVer, packName, tReason, tErrorcode;
            std::map<std::string, std::string> mapLangTips;
            ApiNode<bool> resNode("has_new_firmware");
            ApiObjectNode ndLangStrs("lang_strs");
            httpoptlog::WebEventOptLog optlog(NET_CLT_MAINTAIN, atoi(user_name.c_str()), remoteip, "Online Upgrade Detect");

            if (isFtp)
            {
                bret = Upgrade::Instance()->OnlineCheckFirewareVersion(chkRes, curVer, newVer, packName, NewGrade, mapLangTips);
                 
            #ifdef _SUPPORT_RS_CLOUD_
            if(ProductCategoryManage::Instance()->IsSupportCloud())
            {
                RsCloud::Instance()->PushDevStatus();
            }
            #endif
            }

            if (true == bret)
            {
                rep.AddMember(resNode, true);
                rep.AddMember(curVerNode, curVer);
                rep.AddMember(newVerNode, newVer);
                if (0 == NewGrade)
                {
                    rep.AddMember(ndUpgradeButton, false);
                }
                else
                {
                    rep.AddMember(ndUpgradeButton, true);
                }

                if (mapLangTips.size() > 0)
                {
                    hl::json::Value objLangStr(hl::json::kObjectType);
                    for (auto it = mapLangTips.begin(); it != mapLangTips.end(); it++)
                    {
                        ApiRangeNode<string> ndLang(it->first, 0, 256);
                        rep.AddMember(ndLang, it->second, &objLangStr);
                    }
                    rep.AddMember(ndLangStrs, objLangStr);
                }

				
				ALARM_INFO_S stAlarmInfo;
				rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
				stAlarmInfo.AlarmType = FTP_CHECK_UPDATE_E;
				newEventManage::instance().WriteAlarmIntoList(stAlarmInfo); 
            }
            else
            {
                dlupgrade::ChkverRes2string(chkRes, tReason, tErrorcode);
                return rep.SetRespond(0, tReason, tErrorcode, 405);
            }
#endif
        }

        return rep.SetRespond(1);
    }

    void action_ftpUpgradeRange(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_FtpUpgrade);
    }
    void action_httpUpgradeRange(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_HttpUpgrade);
    }

    void action_ftpUpgradeGet(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_FtpUpgrade);
    }
    void action_httpUpgradeGet(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_HttpUpgrade);
    }

    void action_ftpUpgradeSet(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_FtpUpgrade);
    }
    void action_httpUpgradeSet(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_HttpUpgrade);
    }
#ifndef _SUPPOR_CERTIFICATIONS_
    void action_ftpUpgradeCheck(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        truepostWebEvent(info, handle, ACTION_TEST, AST_FtpUpgrade);
    }
    void action_httpUpgradeCheck(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        truepostWebEvent(info, handle, ACTION_TEST, AST_HttpUpgrade);
    }
#endif

    static void UpgradeUpgrade(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle, bool isFtp)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;
        AutoReply rep(*v, handle, user_name, remoteip);

        if (!UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        ApiObjectNode ndAuthEncPwd("base_secondary_authentication");
        ApiRangeNode<string> ndAuthCipher("cipher", 0, 1024);
        ApiRangeNode<int> ndAuthSeq("seq", 0, 1000000);

        bool bFind = false, bFindSecondary = false;
        const hl::json::Value &objAuthInfo = rep.FindMember(ndAuthEncPwd, bFind);
        if (bFind && objAuthInfo.IsObject())
        {
            string Transfer;
            RS_S32 nValue = -1;
            bFindSecondary = true;
            if (rep.FindMember(ndAuthCipher, Transfer, &objAuthInfo) && rep.FindMember(ndAuthSeq, nValue, &objAuthInfo))
            {
                if (!authentication(rep, nValue, Transfer.c_str(), atoi(user_name.c_str()), info->remote_ip))
                {
                    return rep.SetRespond(0, "authentication failure!", "current_pwd_error");
                }
            }
            else
            {
                return rep.SetRespond(0, "The request data auth error!");
            }
        }
        else
        {
            return rep.SetRespond(0, "The request data auth error!");
        }

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        bool res = false;
        if (isFtp)
        {
            res = Upgrade::Instance()->StartOnlineUpgrade();
        }

        if (!res)
        {
            rep.SetRespond(0, "ipc is updating", "updating", 406);
            return;
        }
#endif

        rep.SetRespond(1);
    }

    void action_ftpUpgradeUpgrade(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        UpgradeUpgrade(info, handle, true);
    }

    void action_httpUpgradeUpgrade(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        UpgradeUpgrade(info, handle, false);
    }

    static void ftpUpgradeProgress(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle, bool isFtp)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;

        AutoReply rep(*v, handle, user_name, remoteip);

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        bool bret = false;
        int t_precent = 0;
        dlupgrade::DownloadState t_st;
        dlupgrade::DlUpgradeResult t_res;
        string upgr_result = "ok", upgr_state;

        ApiRangeNode<int> precentNode("upgrade_percent", 0, 100);
        ApiRangeNode<string> upgrStNode("upgrade_state", 0, 32);
        ApiRangeNode<string> upgrResNode("upgrade_result", 0, 32);
        bret = Upgrade::Instance()->GetUpgradeStateInfo(t_precent, t_st, t_res);
        if (bret)
        {
            if (dlupgrade::DL_ST_DL_FINISH == t_st || dlupgrade::DL_ST_UPGRADING == t_st)
            {
                upgr_result = "finish";
            }

            dlupgrade::DLState2string(t_st, upgr_state);
            rep.AddMember(precentNode, t_precent);
            rep.AddMember(upgrResNode, upgr_result);
            rep.AddMember(upgrStNode, upgr_state);
        }
        else
        {
            std::string tReason, tErrorcode;

            dlupgrade::DlUpgrRes2string(t_res, tReason, tErrorcode);
            rep.SetRespond(0, tReason, tErrorcode, 406);
        }
#endif
    }

    void action_ftpUpgradeProgress(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        ftpUpgradeProgress(info, handle, true);
    }

    void action_httpUpgradeProgress(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        ftpUpgradeProgress(info, handle, false);
    }

    void action_VersionCheck(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        ApiRangeNode<string> ndFirewareVersion("FirmwareVersion", 0, 64);
        ApiRangeNode<string> ndFirewarePack("FirmwarePack", 0, 128);
        ApiArrayNode ndCurFirewareVersion("CurrentFirmwareVersion", 0, 64);
        ApiArrayNode ndP2P("P2P", 0, 64);
        ApiRangeNode<int> ndGrade("Grade", 0, 64);
        ApiArrayNode ndAllowList("AllowList", 0, 64);
#ifdef _SUPPORT_COMPONENT_UPGRADE_
        ApiObjectNode ndModeUpgrade("ModeUpgrade");
        ApiRangeNode<string> ndRecvComponentDetect(MODE_UPGRADE_DETECT, 0, 64);
        ApiRangeNode<string> ndRecvComponentDir(MODE_UPGRADE_DIR, 0, 64);
        ApiObjectNode ndComponentDetectObj(MODE_UPGRADE_DETECT); 
#endif
        ApiObjectNode ndFirewarePackObj("FirmwarePack");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<string> ndKey("key", 0, 1024); 
        ApiObjectNode ndUrlKey("url_key");

        bool bFind = false, fgallow = false, isComptUpgrade = false;
        string Transfer, tNewVer, tNewPack, tNewCurr, tNewP2P, plocalP2P, tComptDetectFile;
        Transfer.clear();
        int tNewGrade = 1, nValue = 1;

        dlupgrade::ChkVerResult tempchkRes = dlupgrade::CHK_VER_RES_OK_UPGRADE;

        const char *plocalVer = dlupgrade::GetLocalAppVerison();
        if (plocalVer)
        {
            DEBUG("App loacl current version: %s\r\n", plocalVer);
        }

        plocalP2P = dlupgrade::GetLocalP2P();
        DEBUG("App loacl current p2p: %s\r\n", plocalP2P.c_str());

        const hl::json::Value &AllowListArray = rep.FindMember(ndAllowList, bFind);
        if (bFind && AllowListArray.IsArray())
        {
            for (int i = 0; i < AllowListArray.Size(); i++)
            {
                const hl::json::Value &AllowListValue = AllowListArray[i];
                bFind = false;
                const hl::json::Value &CurFirewareVerArray = rep.FindMember(ndCurFirewareVersion, bFind, &AllowListValue);
                if (bFind && CurFirewareVerArray.IsArray())
                {
                    unsigned int i;
                    for (i = 0; i < CurFirewareVerArray.Size(); i++)
                    {
                        tNewCurr = CurFirewareVerArray[i].GetString();
                        if (dlupgrade::IfAssignVersion(tempchkRes, plocalVer, tNewCurr.c_str()))
                        {
                            break;
                        }
                    }
                    if (i == CurFirewareVerArray.Size())
                    {
                        continue;
                    }
                }

                bFind = false;
                const hl::json::Value &P2PArray = rep.FindMember(ndP2P, bFind, &AllowListValue);
                if (bFind && P2PArray.IsArray())
                {
                    unsigned int i;
                    for (i = 0; i < P2PArray.Size(); i++)
                    {
                        tNewP2P = P2PArray[i].GetString();
                        if (dlupgrade::IfAssignP2P(tempchkRes, plocalP2P, tNewP2P))
                        {
                            break;
                        }
                    }
                    if (i == P2PArray.Size())
                    {
                        continue;
                    }
                }
#ifdef _SUPPORT_COMPONENT_UPGRADE_
                const hl::json::Value &recvModeUpgradeObj = rep.FindMember(ndModeUpgrade, bFind, &AllowListValue);
                if (bFind && recvModeUpgradeObj.IsObject())
                {
                    if (rep.FindMember(ndRecvComponentDetect, tComptDetectFile, &recvModeUpgradeObj))
                    {
                        isComptUpgrade = true;
                    }
                    if (rep.FindMember(ndRecvComponentDir, ComptDir, &recvModeUpgradeObj))
                    {
                    }

                    if (!isComptUpgrade)
                    {
                        continue;
                    }
                }
                else
#endif
                {
                    if (rep.FindMember(ndFirewareVersion, Transfer, &AllowListValue))
                    {
                        tNewVer = Transfer;
                        Transfer.clear();
                    }

                    if (rep.FindMember(ndFirewarePack, Transfer, &AllowListValue))
                    {
                        tNewPack = Transfer;
                        Transfer.clear();
                    }
                    if (tNewVer.empty() || tNewPack.empty())
                    {
                        continue;
                    }
                }

                if (rep.FindMember(ndGrade, nValue, &AllowListValue))
                {
                    tNewGrade = nValue;
                }

                fgallow = true;
                break;
            }
        }

        if (!fgallow)
        {
            Transfer.clear();
            tNewVer.clear();
            tNewPack.clear();
            tNewCurr.clear();
            tNewP2P.clear();
            tNewGrade = 1;
            bFind = false;
            const hl::json::Value &CurFirewareVerArray = rep.FindMember(ndCurFirewareVersion, bFind);
            if (bFind && CurFirewareVerArray.IsArray())
            {
                unsigned int i;
                for (i = 0; i < CurFirewareVerArray.Size(); i++)
                {
                    tNewCurr = CurFirewareVerArray[i].GetString();
                    if (dlupgrade::IfAssignVersion(tempchkRes, plocalVer, tNewCurr.c_str()))
                    {
                        break;
                    }
                }
                if (i == CurFirewareVerArray.Size())
                {
                    return rep.SetRespond(0, "no new version", "no_need_upgrade");
                }
            }

            bFind = false;
            const hl::json::Value &P2PArray = rep.FindMember(ndP2P, bFind);
            if (bFind && P2PArray.IsArray())
            {
                unsigned int i;
                for (i = 0; i < P2PArray.Size(); i++)
                {
                    tNewP2P = P2PArray[i].GetString();
                    if (dlupgrade::IfAssignP2P(tempchkRes, plocalP2P, tNewP2P))
                    {
                        break;
                    }
                }
                if (i == P2PArray.Size())
                {
                    return rep.SetRespond(0, "no new version", "no_need_upgrade");
                }
            }

            if (rep.FindMember(ndGrade, nValue))
            {
                tNewGrade = nValue;
            }
#ifdef _SUPPORT_COMPONENT_UPGRADE_
            const hl::json::Value &recvModeUpgradeObj = rep.FindMember(ndModeUpgrade, bFind);
            if (bFind && recvModeUpgradeObj.IsObject())
            {
                if (rep.FindMember(ndRecvComponentDetect, tComptDetectFile, &recvModeUpgradeObj))
                {
                    isComptUpgrade = true;
                }
                if (rep.FindMember(ndRecvComponentDir, ComptDir, &recvModeUpgradeObj))
                {
                }
            }
#endif

            if (!isComptUpgrade)
            {
                if (rep.FindMember(ndFirewareVersion, Transfer))
                {
                    tNewVer = Transfer;
                    Transfer.clear();
                }

                if (rep.FindMember(ndFirewarePack, Transfer))
                {
                    tNewPack = Transfer;
                    Transfer.clear();
                }
            }
        }
        DEBUG("tempchkRes=%d tNewPack=%s, tNewVer=%s, Grade=%d\r\n",
              tempchkRes, tNewPack.c_str(), tNewVer.c_str(), tNewGrade);

        if (!isComptUpgrade && (tNewVer.empty() || tNewPack.empty()))
        {
            DEBUG("--------------------------------------");
            return rep.SetRespond(0, "no new version", "no_need_upgrade");
        }
        else
        {
            if (tempchkRes == dlupgrade::CHK_VER_RES_NO_NEWVER)
            {
                DEBUG("--------------------------------------");
                return rep.SetRespond(0, "no new version", "no_need_upgrade");
            }

            std::string filename;
#ifdef _SUPPORT_COMPONENT_UPGRADE_
            if (isComptUpgrade) 
            {
                if (!ComptDir.empty())
                {
                    filename += ComptDir;
                    filename += "/";
                }
                filename += tComptDetectFile;
            }
            else
#endif
            {
                filename += tNewPack;
            }

            Transfer = GetOnlineUpgradeURL(filename, true);
            if (Transfer.empty())
            {
                return rep.SetRespond(0, "Url is null!", "no_need_upgrade");
            }

            const hl::json::Value &objInfo = rep.FindMember(ndUrlKey, bFind);
            if (bFind && objInfo.IsObject())
            {
                std::string peer_key;
                if (rep.FindMember(ndseq, nValue, &objInfo) && rep.FindMember(ndPeerKey, peer_key, &objInfo))
                {
                    std::string key, cipher;
                    if (RSKeyAgreenment::instance()->encrypt(peer_key, key, Transfer, cipher) && cipher.size())
                    {
                        hl::json::Value urlInfo(hl::json::kObjectType);
                        rep.AddMember(ndcipher, cipher, &urlInfo);
                        rep.AddMember(ndseq, nValue, &urlInfo);
                        rep.AddMember(ndKey, key, &urlInfo);
#ifdef _SUPPORT_COMPONENT_UPGRADE_
                        if (isComptUpgrade)
                        {
                            rep.AddMember(ndComponentDetectObj, urlInfo);
                        }
                        else
#endif
                        {
                            if (tNewPack.find(tNewVer) != std::string::npos)
                            {
                                dlupgrade::ChkVerResult chkRes;
                                const char *plocalVer = dlupgrade::GetLocalAppVerison();
                                const char *pNewVer = tNewVer.c_str();
                                if (!dlupgrade::CompareFirewareVersion(chkRes, plocalVer, pNewVer))
                                {
                                    return rep.SetRespond(0, "no new version", "no_need_upgrade");
                                }
                            }
                            else
                            {
                                return rep.SetRespond(0, "no new version", "no_need_upgrade");
                            }
                            rep.AddMember(ndFirewarePackObj, urlInfo);
                        }
                    }
                }
            }
			else
			{
				if (tNewPack.find(tNewVer) != std::string::npos)
	            {
	                dlupgrade::ChkVerResult chkRes;
	                const char *plocalVer = dlupgrade::GetLocalAppVerison();
	                const char *pNewVer = tNewVer.c_str();
	                if (!dlupgrade::CompareFirewareVersion(chkRes, plocalVer, pNewVer))
	                {
	                    return rep.SetRespond(0, "no new version", "no_need_upgrade");
	                }
	            }
	            else
	            {
	                return rep.SetRespond(0, "no new version", "no_need_upgrade");
	            }
			}
            rep.AddMember(ndGrade, tNewGrade);
            DEBUG("------------------ndFirewarePack =%s--------------------", tNewPack.c_str());
            return rep.SetRespond(1);
        }
    }

#ifdef _SUPPORT_COMPONENT_UPGRADE_
    void action_SystemUpgradeComponentToken(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        AutoReply rep(*v, handle, user_name, remoteip);

        bool bReqToOld = false;
        unsigned int fileSize;
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (!UserManage::checkAdminUser(user_name.c_str()))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        if (CHK_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, SB_UPGRADE_DOING) != 0)
        {
            return rep.SetRespond(0, "Ipc device is upgrading!", "updating", 500);
        }

        string Transfer, fileName;
        ApiRangeNode<int> ndFileSize("file_size", 0, UPGRADE_PHYADDR_PREFIX);
        ApiRangeNode<string> ndUpgradeToken("upgrade_token", 0, 32);

        if (!rep.FindMember(ndFileSize, fileSize))
        {
            return rep.SetRespond(0, "The request data error!");
        }

        fileName = "ComponentFile";
        bReqToOld = true;
        HttpUpgrade *pHttpUpgrade = &HttpUpgrade::instance();

        
        if (!pHttpUpgrade->isTokenValid())
        {
            unsigned char tbuf[16] = {0};

            if (RAND_bytes(tbuf, 16) == 1)
            {
                DEBUG("token generation success!\n");
                boost::container::vector<unsigned char> token;
                token.insert(token.end(), tbuf, tbuf + sizeof(tbuf));
                Transfer = web::base64::byte_to_hexstr(token);

                pHttpUpgrade->setToken(Transfer.c_str(), (int)Transfer.size());
                pHttpUpgrade->setTokenValid(true);
                pHttpUpgrade->setUpgradeParam(fileSize, bReqToOld, 0);
                pHttpUpgrade->setUpgrpackName(fileName.c_str());
                pHttpUpgrade->m_desTokenTid = TimerPool::singleShot(60 * 1000, std::bind(&HttpUpgrade::destroyTokenCb, pHttpUpgrade)); 

                rep.AddMember(ndUpgradeToken, Transfer);
                rep.AddHeadRespond("X-Upgrade-Token", Transfer);
            }
            else
            {
                
                DEBUG("token generation failed!\n");
                return rep.SetRespond(0, "generation upgrade token invalid!", "token_generation_failed", 500);
            }
        }
        else
        {
            DEBUG("upgrade token already exist!\r\n");
            Transfer = "";
            rep.AddMember(ndUpgradeToken, Transfer);
        }

        SET_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, SB_UPGRADE_DOING);
        return rep.SetRespond(1);
    }

     
    void action_ComponentVersionCheck(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        unsigned int fileSize = 0;
        ApiRangeNode<int> ndFileSize("file_size", 0, 3 * 1024);
        ApiArrayNode ndFileData("file_data", 0, 3 * 1024);
        ApiRangeNode<int> ndFileDataItem("", 0, 0xFF);
        list<int> lstFileData;

        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<string> ndKey("key", 0, 1024); 
        ApiObjectNode ndUrlKey("url_key");

        bool bFind = false;
        int nValue = 1;
        std::string Transfer;
        std::map<std::string, std::string> modeUpgrade;
        std::map<std::string, std::string> newVerComponent;
        if (!rep.FindMember(ndFileSize, fileSize))
        {
            return rep.SetRespond(0, "The request data error!");
        }

        char FileData[fileSize] = {0};
        if (rep.FindMember(ndFileData, ndFileDataItem, lstFileData))
        {
            int i = 0;
            for (BOOST_AUTO(ptr, lstFileData.begin()); ptr != lstFileData.end() && i < fileSize; ptr++)
            {
                FileData[i++] = *ptr;
            }
        }
        else
        {
            return rep.SetRespond(0, "read file data error!");
        }

        char jsonInfo[2048] = {0};
        componentDetectFilehHeader_t *fileHead = (componentDetectFilehHeader_t *)FileData;
         
        if (!CCipherManange::Instance()->SignVerify((unsigned char *)(FileData + sizeof(componentDetectFilehHeader_t)), fileHead->sign, fileSize - sizeof(componentDetectFilehHeader_t)))
        {
            DEBUG("RsaVerify failed!!!\r\n");
            return rep.SetRespond(0, "RsaVerify failed!");
        }

         
        if (!CCipherManange::Instance()->RsaPublicDecryptData(FileData + sizeof(componentDetectFilehHeader_t), jsonInfo, fileSize - sizeof(componentDetectFilehHeader_t), fileHead->randkey))
        {
            DEBUG("sign_rsa_public_decrypt failed!!!\r\n");
            return rep.SetRespond(0, "sign_rsa_public_decrypt failed!");
        }
        DEBUG("\033[1m\033[36;40m<%s>(%d)  jsonInfo:%s\033[0m\n", __func__, __LINE__, jsonInfo);

        rapidjson::Document document;
        if (document.Parse(jsonInfo).HasParseError())
        {
            return rep.SetRespond(0, "read file data error!");
        }

        if (document.HasMember("ModeUpgrade") && document["ModeUpgrade"].IsObject())
        {
            rapidjson::Value objModeUpgrade(rapidjson::kObjectType);
            objModeUpgrade.CopyFrom(document["ModeUpgrade"], document.GetAllocator());
            if (objModeUpgrade.HasMember(MODE_UPGRADE_APP) && objModeUpgrade[MODE_UPGRADE_APP].IsString())
            {
                modeUpgrade[MODE_UPGRADE_APP] = objModeUpgrade[MODE_UPGRADE_APP].GetString();
            }
            if (objModeUpgrade.HasMember(MODE_UPGRADE_UBOOT) && objModeUpgrade[MODE_UPGRADE_UBOOT].IsString())
            {
                modeUpgrade[MODE_UPGRADE_UBOOT] = objModeUpgrade[MODE_UPGRADE_UBOOT].GetString();
            }
            if (objModeUpgrade.HasMember(MODE_UPGRADE_KERNERL) && objModeUpgrade[MODE_UPGRADE_KERNERL].IsString())
            {
                modeUpgrade[MODE_UPGRADE_KERNERL] = objModeUpgrade[MODE_UPGRADE_KERNERL].GetString();
            }
            if (objModeUpgrade.HasMember(MODE_UPGRADE_ROOTFS) && objModeUpgrade[MODE_UPGRADE_ROOTFS].IsString())
            {
                modeUpgrade[MODE_UPGRADE_ROOTFS] = objModeUpgrade[MODE_UPGRADE_ROOTFS].GetString();
            }
            if (objModeUpgrade.HasMember(MODE_UPGRADE_WWW) && objModeUpgrade[MODE_UPGRADE_WWW].IsString())
            {
                modeUpgrade[MODE_UPGRADE_WWW] = objModeUpgrade[MODE_UPGRADE_WWW].GetString();
            }
#if defined(_SDK_NT98525_)
            if (Upgrade::Instance()->m_isCHIP98528)
            {
                if (objModeUpgrade.HasMember(MODE_UPGRADE_LOADER_528) && objModeUpgrade[MODE_UPGRADE_LOADER_528].IsString())
                {
                    modeUpgrade[MODE_UPGRADE_LOADER] = objModeUpgrade[MODE_UPGRADE_LOADER_528].GetString();
                }
                if (objModeUpgrade.HasMember(MODE_UPGRADE_FDT_528) && objModeUpgrade[MODE_UPGRADE_FDT_528].IsString())
                {
                    modeUpgrade[MODE_UPGRADE_FDT] = objModeUpgrade[MODE_UPGRADE_FDT_528].GetString();
                }
            }
            else
#endif
            {
                if (objModeUpgrade.HasMember(MODE_UPGRADE_LOADER) && objModeUpgrade[MODE_UPGRADE_LOADER].IsString())
                {
                    modeUpgrade[MODE_UPGRADE_LOADER] = objModeUpgrade[MODE_UPGRADE_LOADER].GetString();
                }
                if (objModeUpgrade.HasMember(MODE_UPGRADE_FDT) && objModeUpgrade[MODE_UPGRADE_FDT].IsString())
                {
                    modeUpgrade[MODE_UPGRADE_FDT] = objModeUpgrade[MODE_UPGRADE_FDT].GetString();
                }
            }
            if (objModeUpgrade.HasMember(MODE_UPGRADE_RANDOMKEY) && objModeUpgrade[MODE_UPGRADE_RANDOMKEY].IsString())
            {
                modeUpgrade[MODE_UPGRADE_RANDOMKEY] = objModeUpgrade[MODE_UPGRADE_RANDOMKEY].GetString();
            }
        }

        if (dlupgrade::CompareComponentVersion(modeUpgrade, newVerComponent))
        {
            ApiArrayNode ndNewVerCompt("new_version_component", 0, 10);
            ApiObjectNode ndCategoryItem("");
            hl::json::Value arrCompt(hl::json::kArrayType);

            unsigned char saltKey[16] = {0};
            auto it_randkey = modeUpgrade.find(MODE_UPGRADE_RANDOMKEY);
            if (it_randkey != modeUpgrade.end())
            {
                 
                if (0 == base64_64_to_bits((char *)saltKey, it_randkey->second.c_str()))
                    return rep.SetRespond(0, "no randkey", "no_need_upgrade");

                HttpUpgrade::instance().setSaltKey(saltKey, sizeof(saltKey));
            }

            for (auto iter = newVerComponent.begin(); iter != newVerComponent.end(); iter++)
            {
                std::string filename;
                Transfer.clear();
                if (!ComptDir.empty())
                {
                    filename += ComptDir;
                    filename += "/";
                }

                filename += iter->second;
                Transfer = GetOnlineUpgradeURL(filename, true);
                if (Transfer.empty())
                {
                    return rep.SetRespond(0, "Url is null!", "no_need_upgrade");
                }

                const hl::json::Value &objInfo = rep.FindMember(ndUrlKey, bFind);
                if (bFind && objInfo.IsObject())
                {
                    std::string peer_key;
                    if (rep.FindMember(ndseq, nValue, &objInfo) && rep.FindMember(ndPeerKey, peer_key, &objInfo))
                    {
                        std::string key, cipher;
                        DEBUG("\033[1m\033[36;40m<%s>(%d) component Transfer:%s   \033[0m\n", __func__, __LINE__, Transfer.c_str());
                        if (RSKeyAgreenment::instance()->encrypt(peer_key, key, Transfer, cipher) && cipher.size())
                        {
                            hl::json::Value urlInfo(hl::json::kObjectType);
                            rep.AddMember(ndcipher, cipher, &urlInfo);
                            rep.AddMember(ndseq, nValue, &urlInfo);
                            rep.AddMember(ndKey, key, &urlInfo);
                            rep.AddMember(ndCategoryItem, urlInfo, &arrCompt);
                        }
                    }
                }
            }
            rep.AddMember(ndNewVerCompt, arrCompt);
        }
        else
        {
            return rep.SetRespond(0, "no new version", "no_need_upgrade");
        }
        return rep.SetRespond(1);
    }
#endif

    void action_DualtalkConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Audio))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        int nValue = 0;
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, 1);

        ApiNode<bool> ndAction("action");

        if (type == ACTION_GET)
        {
            rep.AddMember(ndChannel, 0);
            rep.AddMember(ndAction, (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser()) ? true : false);
        }
        else if (type == ACTION_SET)
        {
            rep.FindMember(ndChannel, nValue);

            if (rep.FindMember(ndAction, nValue))
            {
                if (nValue == 1)
                {
                    MediaManage::Instance()->StartDualTalk();
                }
                else
                {
                    MediaManage::Instance()->StopDualTalk();
                }
            }
            else
            {
                return rep.SetRespond(0, "The request data error!");
            }
        }

        return rep.SetRespond(1);
    }

    void action_getDualtalkInfo(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_DualtalkControl);
    }

    void action_ControlDualtalk(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DualtalkControl);
    }

    void ui_addUrlInfo(SETTINGS_PAGE_TYPE pgType, vector<ApiInfo> &vec, hl::json::Value *parent, hl::json::document::AllocatorType &allocator, bool bDel = true)
    {
        hl::json::Value objUrl(rapidjson::kArrayType);
        {
            for (vector<ApiInfo>::iterator it = vec.begin(); it != vec.end();)
            {
                if (it->page == pgType)
                {
                    hl::json::Value strValue(rapidjson::kStringType);
                    strValue.SetString(it->url.c_str(), it->url.length(), allocator);
                    objUrl.PushBack(strValue, allocator);
                    if (bDel)
                        it = vec.erase(it);
                    else
                        ++it;
                }
                else
                {
                    ++it;
                }
            }
        }
        parent->AddMember("url", objUrl, allocator);
    }

    void action_getSetupUIConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        AutoReply rep(v, handle);
        if (!rep.IsValid(user_name))
            return;

        std::vector<ApiInfo> vcUrls;
        initApiBindInfo(vcUrls);

        map<int, string> mapPages;

        mapPages.insert(pair<int, string>(SPT_DigitalChnConfig, "Channel/Channel/IP Channels"));
        mapPages.insert(pair<int, string>(SPT_LiveConfig, "Channel/Live/Live"));
        mapPages.insert(pair<int, string>(SPT_ImageCtrl, "Channel/Image Control/Image Control"));
        mapPages.insert(pair<int, string>(SPT_PTZConfig, "Channel/PTZ/PTZ"));
        mapPages.insert(pair<int, string>(SPT_VideoCover, "Channel/Video Cover/Video Cover"));
        mapPages.insert(pair<int, string>(SPT_Motion, "Channel/Motion/Motion"));

        mapPages.insert(pair<int, string>(SPT_MainStreamConfig, "Record/Encode/Mainstream"));
        mapPages.insert(pair<int, string>(SPT_SubStreamConfig, "Record/Encode/Substream"));
        mapPages.insert(pair<int, string>(SPT_MobileStreamConfig, "Record/Encode/Mobilestream"));
        mapPages.insert(pair<int, string>(SPT_RecordConfig, "Record/Record/Record"));
        mapPages.insert(pair<int, string>(SPT_RecordSchedule, "Record/Record/Record Schedule"));
        mapPages.insert(pair<int, string>(SPT_Capture, "Record/Capture/Capture"));
        mapPages.insert(pair<int, string>(SPT_CaptureSchedule, "Record/Capture/Capture Schedule"));

        mapPages.insert(pair<int, string>(SPT_MotionAlarm, "Alarm/Motion/Motion"));
        mapPages.insert(pair<int, string>(SPT_IOAlarm, "Alarm/IO/IO"));
        mapPages.insert(pair<int, string>(SPT_AlarmLinkPtz, "Alarm/PTZ Linkage/PTZ Linkage"));
        mapPages.insert(pair<int, string>(SPT_ExceptionAlarm, "Alarm/Exception/Exception"));

        mapPages.insert(pair<int, string>(SPT_NetGeneralConfig, "Network/General/General"));
        mapPages.insert(pair<int, string>(SPT_PPPOE, "Network/General/PPPoE"));
        mapPages.insert(pair<int, string>(SPT_Wifi, "Network/General/Wireless"));
        mapPages.insert(pair<int, string>(SPT_PortConfig, "Network/General/Port Configuration"));
        mapPages.insert(pair<int, string>(SPT_DDNS, "Network/DDNS/DDNS"));
        mapPages.insert(pair<int, string>(SPT_Email, "Network/Email/Email Configuration"));
        mapPages.insert(pair<int, string>(SPT_EmailSchedule, "Network/Email/Email Schedule"));
        mapPages.insert(pair<int, string>(SPT_FTP, "Network/FTP/FTP"));
        mapPages.insert(pair<int, string>(SPT_FTPSchedule, "Network/FTP/FTP Schedule"));
        mapPages.insert(pair<int, string>(SPT_IPFilter, "Network/IP FILTER/IP FILTER"));

        mapPages.insert(pair<int, string>(SPT_DiskManage, "Device/Disk/Disk"));
        mapPages.insert(pair<int, string>(SPT_DiskGroupConfig, "Device/Disk/Disk Group"));
        mapPages.insert(pair<int, string>(SPT_CloudStorage, "Device/Cloud/Cloud"));

        mapPages.insert(pair<int, string>(SPT_SysGeneralConfig, "System/General/General"));
        mapPages.insert(pair<int, string>(SPT_DateAndTime, "System/General/Date and Time"));
        mapPages.insert(pair<int, string>(SPT_OutputConfig, "System/General/Output Configuration"));
        mapPages.insert(pair<int, string>(SPT_UserManagement, "System/Multi-User/Multi-User"));
        mapPages.insert(pair<int, string>(SPT_SystemInfo, "System/Information/Information"));
        mapPages.insert(pair<int, string>(SPT_ChannelInfo, "System/Information/Channel Information"));
        mapPages.insert(pair<int, string>(SPT_RecordState, "System/Information/Record Info"));
        mapPages.insert(pair<int, string>(SPT_NetworkState, "System/Information/Network State"));

        hl::json::document::AllocatorType &allocator = rep.GetDoc().GetAllocator();

        hl::json::Value objPage(hl::json::kObjectType);
        hl::json::Value objPageItems(rapidjson::kArrayType);
        std::vector<string> vcTitles;
        vcTitles.resize(3);

        for (map<int, string>::iterator iter = mapPages.begin(); iter != mapPages.end(); ++iter)
        {
            hl::json::Value *pObjParent = &objPageItems;
            vcTitles.clear();
            RS_U32 page = iter->first;
            int pos = -1;
            do
            {
                size_t pos1 = iter->second.find('/', pos + 1);
                string str = iter->second.substr(pos + 1, pos1 - pos - 1);
                if (!str.empty())
                    vcTitles.push_back(str);
                pos = pos1;
            } while (pos != -1);

            int nFind = 0;
            for (RS_U32 j = 0; j != vcTitles.size(); ++j)
            {
                nFind = 0;
                if (pObjParent != NULL && pObjParent->IsArray())
                {
                    int len = pObjParent->Size();
                    for (int l = 0; l != len; ++l)
                    {
                        hl::json::Value &obj = (*pObjParent)[l];
                        BOOST_AUTO(objTitle, obj.FindMember("title"));
                        if (objTitle != obj.MemberEnd() && objTitle->value.IsString() && objTitle->value.GetString() == vcTitles[j])
                        {
                            BOOST_AUTO(objItem, obj.FindMember("items"));
                            if (objItem != obj.MemberEnd() && objItem->value.IsArray())
                            {
                                pObjParent = &(obj["items"]);
                                nFind = 1;
                            }
                            break;
                        }
                    }
                }

                hl::json::Value obj(hl::json::kObjectType);
                obj.AddMember("title", vcTitles[j], allocator);
                if (j == vcTitles.size() - 1)
                {
                    bool bDel = true;

                    if (page == SPT_NetGeneralConfig || page == SPT_PPPOE || page == SPT_Wifi || page == SPT_PortConfig)
                    {
                        if (page != SPT_PortConfig)
                            bDel = false;
                        page = SPT_NetGeneralConfig;
                    }

                    if (page == SPT_Motion || page == SPT_MotionAlarm)
                    {
                        if (page == SPT_Motion)
                            bDel = false;
                        page = SPT_MotionAlarm;
                    }

                    ui_addUrlInfo((SETTINGS_PAGE_TYPE)page, vcUrls, &obj, allocator, bDel);
                    if (pObjParent != NULL && pObjParent->IsArray())
                        pObjParent->PushBack(obj, allocator);
                }
                else
                {
                    if (nFind == 0)
                    {
                        hl::json::Value objItems(rapidjson::kArrayType);
                        obj.AddMember("items", objItems, allocator);
                        if (pObjParent != NULL && pObjParent->IsArray())
                        {
                            pObjParent->PushBack(obj, allocator);
                            hl::json::Value &objAdd = (*pObjParent)[pObjParent->Size() - 1];
                            pObjParent = &(objAdd["items"]);
                        }
                    }
                }
            }
        }

        objPage.AddMember("items", objPageItems, allocator);
        rep.GetDoc().AddMember("page", objPage, allocator);
    }

    int generateCertificate(char *data, int data_size, unsigned char *salt, int salt_size)
    {
        const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
        GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
        char macAddr[32] = {0};
        rs_sprintf_s(macAddr, sizeof(macAddr), "%02X%02X%02X%02X%02X%02X",
                     (pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF),
                     (pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF),
                     (pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));

		unsigned char key[256] = {0};
		int ret = PKCS5_PBKDF2_HMAC(
			macAddr, strlen(macAddr),
			salt, salt_size,
			100015, EVP_sha256(),
			256, key
		);
		if (ret != 1)
		{
			CDEBUG(DBG_COLOR_RED, "PKCS5_PBKDF2_HMAC err!");
			return -1;
		}

		SharedCArray info = AiTools::base64Encode(key, sizeof(key));
		rs_strncpy_s(data, data_size, info.data(), info.size());
		
        return 0;
    }

	int generateEmailCode(char *data, int size)
    {
        const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
        GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
        char macAddr[32] = {0};
        rs_sprintf_s(macAddr, sizeof(macAddr), "%02X%02X%02X%02X%02X%02X",
                     (pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF),
                     (pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF),
                     (pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));

        SharedCArray mac(sizeof(macAddr));

        rs_memcpy_s(mac.data(), mac.size(), macAddr, sizeof(macAddr));

        rs_strncpy_s(data, size, AiTools::md5Of(mac).data(), size - 1);

        DEBUG("data=%s", data);

        return 0;
    }

    void action_recoverPasswordConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;

        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        AutoReply rep(*v, handle);

		const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
		GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
		if(pUserParam[0].RecoverPasswordFlag)
		{
			
			return rep.SetRespond(0, "not support!!!", "no_support");
		}
		
		string Transfer;

        ApiNode<bool> ndAnswerFlag("answer_flag");           
        ApiNode<bool> ndEmailFlag("email_flag");             
        ApiNode<bool> ndCertificateFlag("certificate_flag"); 
        ApiNode<bool> ndSuperPwdFlag("super_pwd_flag");      

        ApiArrayNode ndQuestions("questions", 3, 3);
        ApiFixedNode<int, 15> ndQuestionItem("", list_of(1)(2)(3)(4)(5)(6)(7)(8)(9)(10)(11)(12)(13)(14)(15), false, 1);
        // ApiArrayNode ndAnswers("answers", 3, 3);
        ApiObjectNode ndAnswers("enc_answers");
        ApiRangeNode<string> ndAnswerItem("", 1, 256);
        ApiRangeNode<string> ndEmail("email", 1, 64);
        ApiArrayNode ndcipher("cipher", 3, 3);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);

        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        RS_U8 u8UseAnswer = 0;
        RS_U8 u8UseEmail = 0;
        RS_U8 u8UseCertificate = 0;
        RS_U8 u8UseSuperPwd = 0;
        RS_U8 u8Question[3] = {0};

        std::map<unsigned int, string> mapAnswer;
        mapAnswer.clear();
        string strEmail;

        IpcSysJsonPara::RecoverPwd_Param_t stRecoverPwdParam;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwdParam);

        u8UseAnswer = stRecoverPwdParam._useAnswer;
        u8UseEmail = stRecoverPwdParam._useEmail;
        u8UseCertificate = stRecoverPwdParam._useCertificate;
        u8UseSuperPwd = stRecoverPwdParam._useSuperPwd;

        rs_memcpy_s(u8Question, sizeof(u8Question), stRecoverPwdParam._question, sizeof(u8Question));

        for (unsigned int i = 0; i < 3; ++i)
        {
        	if(dataHaveEndl(stRecoverPwdParam._answer[i],sizeof(stRecoverPwdParam._answer[i])))
        	{
	        	std::string tmp = stRecoverPwdParam._answer[i];
	            mapAnswer[i] = tmp;
        	}
        }

        strEmail = stRecoverPwdParam._email;

        if (type == ACTION_RANGE)
        {
            if (cpstFuncSwitch->SupportAnswer)
            {
                rep.AddMemberRange(ndAnswerFlag);
            }

            if (cpstFuncSwitch->SupportEmail)
            {
                rep.AddMemberRange(ndEmailFlag);
            }

            if (cpstFuncSwitch->SupportCertificate)
            {
                rep.AddMemberRange(ndCertificateFlag);
            }

            if (cpstFuncSwitch->SupportSpuerPwd)
            {
                rep.AddMemberRange(ndSuperPwdFlag);
            }

            hl::json::Value &questionItem = rep.AddMemberRange(ndQuestions);
            rep.AddItemsMemberRange(ndQuestionItem, &questionItem);
            hl::json::Value &answerItem = rep.AddMemberRange(ndcipher);
            rep.AddItemsMemberRange(ndAnswerItem, &answerItem);
            rep.AddMemberRange(ndEmail);
        }
        else if (type == ACTION_GET)
        {
            if (u8UseAnswer)
            {
                hl::json::Value arrQuestion(hl::json::kArrayType);

                for (int i = 0; i < 3; ++i)
                {
                    rep.AddMember(ndQuestionItem, u8Question[i], &arrQuestion);
                }

                rep.AddMember(ndQuestions, ndQuestionItem, arrQuestion);
            }
        }
        else if (type == ACTION_SET)
        {
            int useAnswer = 0;
            int useEmail = 0;
            int useCertificate = 0;
            int useSuperPwd = 0;
            IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);

            if (!rep.FindMember(ndAnswerFlag, useAnswer) ||
                !rep.FindMember(ndEmailFlag, useEmail) ||
                !rep.FindMember(ndCertificateFlag, useCertificate) ||
                !rep.FindMember(ndSuperPwdFlag, useSuperPwd))
            {
                
                return rep.SetRespond(0, "The request data error!");
            }

            u8UseAnswer = useAnswer;
            u8UseEmail = useEmail;
            u8UseCertificate = useCertificate;
            u8UseSuperPwd = useSuperPwd;

            list<int> question;
            list<string> answer;

            bool bFind = false;
            string out;
            string peer_key;
            RS_S32 nValue;

            if (useAnswer)
            {
                const hl::json::Value &objInfo = rep.FindMember(ndAnswers, bFind);
                if (bFind && objInfo.IsObject())
                {
                    if ((!rep.FindMember(ndQuestions, ndQuestionItem, question)) || (!rep.FindMember(ndcipher, ndAnswerItem, answer, &objInfo)))
                    {
                        return rep.SetRespond(0, "The request data error!");
                    }

                    if (question.empty() || answer.empty())
                    {
                        return rep.SetRespond(0, "The request data error!");
                    }

                    for (int i = 0; i < 3; ++i)
                    {
                        u8Question[i] = question.front();
                        question.pop_front();
                    }
                    if (rep.FindMember(ndseq, nValue, &objInfo) && rep.FindMember(ndPeerKey, peer_key, &objInfo))
                    {
                        int size = answer.size();
                        for (int i = 0; i < size; ++i)
                        {
                            out.clear();
                            
                            if (RSKeyAgreenment::instance()->translate(peer_key, nValue, answer.front(), out) && out.size())
                            {
								mapAnswer[i] = out;
                                answer.pop_front();
                            }
                        }
                    }
                    else
                    {
                        return rep.SetRespond(0, "The request data error!");
                    }
                }
            }

            if (useEmail)
            {
                if (!rep.FindMember(ndEmail, Transfer))
                {
                    return rep.SetRespond(0, "The request data error!");
                }

                strEmail = Transfer;
            }

			if (!useAnswer && !useEmail && !useCertificate && !useSuperPwd)
			{
				stUserParam[0].RecoverPasswordFlag = 2;
			}
			else
			{
				stUserParam[0].RecoverPasswordFlag = 1;
			}
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam, false);
            stRecoverPwdParam._useAnswer = u8UseAnswer;
            stRecoverPwdParam._useEmail = u8UseEmail;
            stRecoverPwdParam._useCertificate = u8UseCertificate;
            stRecoverPwdParam._useSuperPwd = u8UseSuperPwd;

            for (unsigned int i = 0; i < 3; ++i)
            {
                stRecoverPwdParam._question[i] = u8Question[i];
                rs_memcpy_s(stRecoverPwdParam._answer[i], sizeof(stRecoverPwdParam._answer[i]), mapAnswer[i].c_str(), sizeof(stRecoverPwdParam._answer[i]));
            }
            rs_memcpy_s(stRecoverPwdParam._email, sizeof(stRecoverPwdParam._email), strEmail.c_str(), strEmail.length());

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwdParam, true);
        }

        rep.SetRespond(1);
    }

    void action_rangeRecoverPasswordConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        action_recoverPasswordConfig(info, handle, ACTION_RANGE);
    }

    void action_getRecoverPasswordConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        action_recoverPasswordConfig(info, handle, ACTION_GET);
    }

    void action_setRecoverPasswordConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        action_recoverPasswordConfig(info, handle, ACTION_SET);
    }

    void action_authorization(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }
            v = &d;
        }

        AutoReply rep(*v, handle);

        string Transfer;
        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string sid = info->session_id;

        ApiFixedNode<string, 4> ndMode("mode");
        ApiArrayNode ndQuestions("questions", 3, 3);
        ApiFixedNode<int, 15> ndQuestionItem("", list_of(1)(2)(3)(4)(5)(6)(7)(8)(9)(10)(11)(12)(13)(14)(15), false, 1);
        ApiObjectNode ndAnswers("enc_answers");
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndAnswerItem("", 1, 64);
        ApiRangeNode<string> ndEmailCode("email_code", 1, 64);
        ApiRangeNode<string> ndCertificate("certificate", 1, 344);
        ApiRangeNode<string> ndSuperPwd("super_pwd", 1, 16);

        ApiRangeNode<string> ndSysDateTime("system_time", 1, 64);
        ApiRangeNode<string> ndMACAddress("mac_address", 1, 32);

        ApiArrayNode ndcipher("cipher", 3, 3);
        ApiRangeNode<string> ndPasscipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);

        RS_U8 u8UseAnswer = 0;
        RS_U8 u8UseEmail = 0;
        RS_U8 u8UseCertificate = 0;
        RS_U8 u8UseSuperPwd = 0;
        RS_U8 u8Question[3] = {0};
        std::map<unsigned int, string> mapAnswer;
        mapAnswer.clear();
        string strEmail;

        IpcSysJsonPara::RecoverPwd_Param_t stRecoverPwdParam;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwdParam);

        u8UseAnswer = stRecoverPwdParam._useAnswer;
        u8UseEmail = stRecoverPwdParam._useEmail;
        u8UseCertificate = stRecoverPwdParam._useCertificate;
        u8UseSuperPwd = stRecoverPwdParam._useSuperPwd;

		if(u8UseAnswer == 0 && u8UseEmail == 0 && u8UseCertificate == 0 && u8UseSuperPwd == 0)
		{
			return rep.SetRespond(0, "not support!!!", "no_support");
		}

        rs_memcpy_s(u8Question, sizeof(u8Question), stRecoverPwdParam._question, sizeof(u8Question));

        for (unsigned int i = 0; i < 3; ++i)
        {
        	std::string tmp = stRecoverPwdParam._answer[i];
            mapAnswer[i] = tmp;
        }

        strEmail = stRecoverPwdParam._email;

        if (u8UseAnswer)
        {
            ndMode.AddValue("Answer", 0);
        }

        if (u8UseEmail)
        {
            ndMode.AddValue("Email", 1);
        }

        if (u8UseCertificate)
        {
            ndMode.AddValue("Certificate", 2);
        }

        if (u8UseSuperPwd)
        {
            ndMode.AddValue("SuperPwd", 3);
        }

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndMode);
            hl::json::Value &questionItem = rep.AddMemberRange(ndQuestions);
            rep.AddItemsMemberRange(ndQuestionItem, &questionItem);
            hl::json::Value &answerItem = rep.AddMemberRange(ndAnswers);
            rep.AddItemsMemberRange(ndAnswerItem, &answerItem);
            rep.AddMemberRange(ndEmailCode);
            rep.AddMemberRange(ndCertificate);
            rep.AddMemberRange(ndSuperPwd);
        }
        if (type == ACTION_GET)
        {
            if (u8UseAnswer)
            {
                rep.AddMember(ndMode, 0);
            }
            else if (u8UseEmail)
            {
                rep.AddMember(ndMode, 1);
            }
            else if (u8UseCertificate)
            {
                rep.AddMember(ndMode, 2);
            }
            else if (u8UseSuperPwd)
            {
                rep.AddMember(ndMode, 3);
            }

            if (u8UseSuperPwd)
            {
                const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
                GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
                const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
                GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

                string strDate, strTime;
                DateTime_t stDateTime = SysTimeManage::GetSysTime();
                dateToString(strDate, stDateTime.year - 2000, stDateTime.month, stDateTime.day, pstSysGenParam->DateMode);
                timeToString(strTime, stDateTime.hour, stDateTime.minute, stDateTime.second);
                Transfer = strDate + " " + strTime;

                rep.AddMember(ndSysDateTime, Transfer);

                // mac
                std::string sMacAddr;
#ifdef _SUPPORT_NETWORK_WIFI_
                sMacAddr = GetDevMacAddr();
                if (sMacAddr.empty())
                {
                    sMacAddr = GetDevMacAddr(NULL, "wlan0");
                }
                else
#endif
                {
                    char buf[64]{};
                    rs_sprintf_s(buf, sizeof(buf), "%02X-%02X-%02X-%02X-%02X-%02X", pstKeyParam->MacAddr[0],
                                 pstKeyParam->MacAddr[1], pstKeyParam->MacAddr[2], pstKeyParam->MacAddr[3],
                                 pstKeyParam->MacAddr[4], pstKeyParam->MacAddr[5]);
                    sMacAddr = buf;
                }
                rep.AddMember(ndMACAddress, sMacAddr);
            }

            if (u8UseAnswer)
            {
                hl::json::Value arrQuestion(hl::json::kArrayType);

                for (int i = 0; i < 3; ++i)
                {
                    rep.AddMember(ndQuestionItem, u8Question[i], &arrQuestion);
                }

                rep.AddMember(ndQuestions, ndQuestionItem, arrQuestion);
            }
        }
        else if (type == ACTION_SET) // verify
        {
            bool bFind = false;
            int nValue;
            const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

            int s32Mode = 0;

            if (!rep.FindMember(ndMode, s32Mode))
            {
                return rep.SetRespond(0, "The request data error!");
            }

            switch (s32Mode)
            {
	            case 0: // Answer
	            {
	                if (0 == cpstFuncSwitch->SupportAnswer)
	                {
	                    rep.SetRespond(0, "Not support!");
	                }

	                const hl::json::Value &objInfo = rep.FindMember(ndAnswers, bFind);
	                list<string> answer;

	                if (bFind)
	                {
	                    if (rep.FindMember(ndcipher, ndAnswerItem, answer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo))
	                    {
	                        if (answer.empty())
	                        {
	                            return rep.SetRespond(0, "The request data error!");
	                        }
	                        else
	                        {
	                            for (int i = 0; i < 3; ++i)
	                            {
	                                if (u8Question[i] == 0)
	                                {
	                                    
	                                    DEBUG("No authentication!\n");
	                                }
	                                else if (RSKeyAgreenment::instance()->recoverauth(nValue, answer.front(), atoi(user_name.c_str()), i))
	                                {
	                                    // return rep.SetRespond(0, "Authentication failed!", "data_error");
	                                }
	                                else
	                                {
	                                    return rep.SetRespond(0, "Authentication failed!", "data_error");
	                                }

	                                answer.pop_front();
	                            }
	                        }
	                    }
	                }
	                else
	                {
	                    return rep.SetRespond(0, "The request data error!");
	                }

	                break;
	            }

	            case 1: // Email
	            {
	                if (0 == cpstFuncSwitch->SupportEmail)
	                {
	                    rep.SetRespond(0, "Not support!");
	                }

	                if (!rep.FindMember(ndEmailCode, Transfer))
	                {
	                    return rep.SetRespond(0, "The request data error!");
	                }

	                if (Transfer != strEmail)
	                {
	                    return rep.SetRespond(0, "Authentication failed!");
	                }

	                break;
	            }
	            case 2: // Certificate
	            {
	                if (0 == cpstFuncSwitch->SupportCertificate)
	                {
	                    rep.SetRespond(0, "Not support!");
	                }

	                if (!rep.FindMember(ndCertificate, Transfer))
	                {
	                    return rep.SetRespond(0, "The request data error!");
	                }
					
					char compsalt[32] = {0};
					if(memcmp(stRecoverPwdParam._salt, compsalt, sizeof(stRecoverPwdParam._salt)) != 0)
					{
						char certificate[345] = {0};
						if(generateCertificate(certificate, sizeof(certificate), stRecoverPwdParam._salt, sizeof(stRecoverPwdParam._salt)) == -1)
						{
							return rep.SetRespond(0, "The request data error!");
						}

						if (Transfer != std::string(certificate))
						{
							return rep.SetRespond(0, "Authentication failed!");
						}
					}
					else
					{
						return rep.SetRespond(0, "Authentication failed!");
					}
			

	                break;
	            }
	            case 3: // SuperPwd
	            {
	                if (0 == cpstFuncSwitch->SupportSpuerPwd)
	                {
	                    rep.SetRespond(0, "Not support!");
	                }

	                if (!rep.FindMember(ndSuperPwd, Transfer))
	                {
	                    return rep.SetRespond(0, "The request data error!");
	                }

	                char pwd[32] = {0};
	                char macAddr[32] = {0};
	                char devtime[64] = {0};
	                struct tm local_tm;
	                time_t realtime;
	                time(&realtime);
	                localtime_r(&realtime,&local_tm);
	                rs_sprintf_s(devtime, sizeof(devtime), "%04d-%02d-%02d", local_tm.tm_year + 1900, local_tm.tm_mon + 1, local_tm.tm_mday);

	                const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
	                GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

	                rs_sprintf_s(macAddr, sizeof(macAddr), "%02X-%02X-%02X-%02X-%02X-%02X",
	                             (pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF),
	                             (pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF),
	                             (pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));

	                GeneratePassword((char *)"DEFAULT", devtime, macAddr, pwd);

	                if (strcmp(Transfer.c_str(), pwd) != 0)
	                {
	                    return rep.SetRespond(0, "Authentication failed!");
	                }

	                break;
	            }
	            default:
	                return rep.SetRespond(0, "The request data error!");
	                break;
            }

            char password[32] = {0};
            int index = 0;

            const IpcSysJsonPara::UserParam_t *pstUserParam = NULL;
            GetStructPtrM(pstUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);

            const hl::json::Value &PwdObjInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && PwdObjInfo.IsObject())
            {
                string peer_key;

                if (rep.FindMember(ndPasscipher, Transfer, &PwdObjInfo) &&
                    rep.FindMember(ndseq, nValue, &PwdObjInfo) &&
                    rep.FindMember(ndPeerKey, peer_key, &PwdObjInfo))
                {
                    // bFindEncPwd = true;
                    string out;
                    
                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                    {
                        rs_strncpy_s(password, sizeof(password), out.c_str(), out.length());
                    }
                    else
                    {
                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                        rep.AddInValidMember(Transfer);
                    }

                    int result = UserManage::validatePassword(index, pstUserParam[index].UserName, password);
                    if (UserManage::PVR_OK != result)
                    {

                        if (UserManage::PVR_Empty == result)
                        {
                            return rep.SetRespond(0, "The password is empty!", "pwd_empty");
                        }
                        else if (UserManage::PVR_TooShort == result || UserManage::PVR_TooLong == result)
                        {
                            return rep.SetRespond(0, "The password length error!", "pwd_length_err");
                        }
                        else if (UserManage::PVR_UnEqual == result)
                        {
                            return rep.SetRespond(0, "The password cannot be the same as the user name or the user name written backwards!", "pwd_equal_name");
                        }
                        else if (UserManage::PVR_PwEqual == result)
                        {
                            return rep.SetRespond(0, "The new password cannot be the same as the previous two!", "pwd_equal_old");
                        }
                        else if (UserManage::PVR_Repeated == result)
                        {
                            return rep.SetRespond(0, "The new and old passwords must be two characters different!", "pwd_repeated");
                        }
                        else if (UserManage::PVR_TooWeak == result)
                        {
                            return rep.SetRespond(0, "The password is not conform to rules!", "pwd_weak_rule");
                        }
                        else if (UserManage::PVR_NoContinuity == result)
                        {
                            return rep.SetRespond(0, "8~9 characters:Combination of alphabet,number and special character.10~15 characters:Combination of two or more of alphabets,numbers and special characters.Contiguous or repeated characters or key arrangement are prohibited.", "c23_pwd_check_failed");
                        }
                        else
                        {
                            return rep.SetRespond(0, "The password is invalid!", "pwd_invalid");
                        }
                    }
                    else
                    {
                        IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM], stUserParamBp[MAX_USER_NUM];
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);

                        rs_memcpy_s(stUserParamBp, sizeof(stUserParam), stUserParam, sizeof(stUserParam));
                        rs_memcpy_s(stUserParam[index].Password, sizeof(stUserParam[index].Password), password, sizeof(stUserParam[index].Password));
                        stUserParam[0].FirstLoginFlag = 0;
                        stUserParam[index].stLastModifyPasswd = SysTimeManage::GetSysTime();
                        stUserParam[index].stLastModifyPasswd.year -= 2000;
						
						if(s32Mode == 2)
						{
							IpcSysJsonPara::RecoverPwd_Param_t stRecoverPwd;
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwd);
							
							rs_memset_s(stRecoverPwd._salt, sizeof(stRecoverPwd._salt), 0, sizeof(stRecoverPwd._salt));
							rs_memset_s(stRecoverPwd._certificate, sizeof(stRecoverPwd._certificate), 0, sizeof(stRecoverPwd._certificate));
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwd, false);
						}

                        if (0 != memcmp(stUserParam[index].Password, stUserParamBp[index].Password, sizeof(stUserParam[index].Password)) ||
                            0 != memcmp(stUserParam[index].UserName, stUserParamBp[index].UserName, sizeof(stUserParam[index].UserName))) 
                        {
                            DEBUG("\033[1;31;40m<%s>(%d) admin user info changed! Please relogin!\033[0m\n", __func__, __LINE__);
                            ALARM_INFO_S stAlarmInfo;
                            rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
                            stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
                            stAlarmInfo.AlarmType = ADMINUSER_INFO_CHANGE_E;
                            stAlarmInfo.GeneralAlarm.s32Status = 1;
                            stAlarmInfo.GeneralAlarm.s32Channel = 0;
							newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
                        }

                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam, true);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &stUserParamBp, stUserParam);
                    }
                }
            }
        }

        rep.SetRespond(1);
    }

    void action_rangeAuthorization(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        action_authorization(info, handle, ACTION_RANGE);
    }

    void action_getAuthorization(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        action_authorization(info, handle, ACTION_GET);
    }

    void action_verifyAuthorization(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        action_authorization(info, handle, ACTION_SET);
    }

    void action_exportCertificate(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }
            v = &d;
        }

        AutoReply rep(*v, handle);

		int nValue = -1;
		string Transfer;
		ApiRangeNode<string> ndCertificate("certificate", 1, 344);
		ApiFixedNode<string, 1> ndoperate("operate", list_of("cancel"), false, 0);
		const IpcSysJsonPara::UserParam_t* pstUser = NULL;
		GetStructPtrM(pstUser, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
		if(pstUser[0].RecoverPasswordFlag == 2)
		{
			return rep.SetRespond(0, "not support!!!", "no_support");
		}
		
		IpcSysJsonPara::RecoverPwd_Param_t stRecoverPwd;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwd);
		if (rep.FindMember(ndoperate, nValue))
		{	
			if(nValue == 0)
			{
				stRecoverPwd._useCertificate = 0;
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwd, true);
				return;
			}
			
		}
				
		unsigned char saltbuf[32] = {0};
		char certificate[345] = {0};
		if (RAND_bytes(saltbuf, sizeof(saltbuf)) != 1 ||\
			generateCertificate(certificate, sizeof(certificate), saltbuf, sizeof(saltbuf)) != 0)
		{
			DEBUG("generateCertificate failed");
			return rep.SetRespond(0);
		}
		
		rs_memcpy_s(stRecoverPwd._salt, sizeof(stRecoverPwd._salt), saltbuf, sizeof(saltbuf));
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwd, true);
			
		Transfer = certificate;
        rep.AddMember(ndCertificate, Transfer);
    }

    void action_sendRecoverPasswordEmail(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }
            v = &d;
        }

        AutoReply rep(*v, handle);

		const IpcSysJsonPara::RecoverPwd_Param_t* pstRecoverPwd = NULL;
		GetStructPtrM(pstRecoverPwd, IpcSysJsonPara::RecoverPwd_Param_t, IpcSysJsonPara::TYPE_RECOVERPWD);
		if(pstRecoverPwd->_useEmail == 0)
		{
			return rep.SetRespond(0, "not support!!!", "no_support");
		}

#ifdef _SUPPORT_EMAIL_
        IpcSysJsonPara::NewEmailParam_t stEmailParam;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, stEmailParam);
        IpcSysJsonPara::RecoverPwd_Param_t stRecoverPwd;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwd);

        rs_memset_s(stEmailParam.To, sizeof(stEmailParam.To), 0, sizeof(stEmailParam.To));
        rs_strcpy_s(stEmailParam.To[0], sizeof(stEmailParam.To[0]), stRecoverPwd._email);
        generateEmailCode(stRecoverPwd._emailCode, sizeof(stRecoverPwd._emailCode));

        EmailManage::EmailData_S stEmailData(&stEmailParam);
        stEmailData.AddText(stRecoverPwd._emailCode);

        int s32Result = EmailManage::Instance()->SendEmail(stEmailData);
        if (s32Result != CURLE_OK)
        {
            rep.SetRespond(0, "Send email failed!");
        }

        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwd, true);
        rep.SetRespond(1);
#endif
    }

#define P2P_TAR_SIZE (1024 * 1024 * 2)
    void action_getRSP2PLogToken(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        AutoReply rep(*v, handle);
        ApiRangeNode<string> ndToken("token", 0, 32);

        strRSP2PLogToken.clear();

        unsigned char tmpBuf[32] = {0};
        char downloadRSLOGToken[32] = {0};

        if (RAND_bytes(tmpBuf, 32) == 1)
        {
            boost::container::vector<unsigned char> vcToken;
            vcToken.insert(vcToken.end(), tmpBuf, tmpBuf + sizeof(tmpBuf));
            rs_memcpy_s(downloadRSLOGToken, sizeof(downloadRSLOGToken), web::base64::byte_to_hexstr(vcToken).c_str(), sizeof(vcToken));
            strRSP2PLogToken = downloadRSLOGToken;
            rep.AddMember(ndToken, strRSP2PLogToken);
            desRSP2PLogTokenTid = TimerPool::singleShot(60 * 1000, [](int x) -> void
                                                        { strRSP2PLogToken.clear(); });
            rep.SetRespond(1);
        }
        else
        {
            rep.SetRespond(0, "", "token_generation_failed", 500);
        }

        return;
    }
#ifdef _SUPPORT_AUDITLOG_TO_TMP_
    long long int getCompleteTarData(boost::shared_ptr<char> sp, int type)
    {
        long long int size = -1;
        long long int filesize = 0;
        DateTime_t stru_st_time = {0}, stru_ed_time = {0};
        RS_S8 startTime[32] = {0};
        RS_S8 endTime[32] = {0};

        DateTime_t stDateTime = SysTimeManage::GetSysTime();
        stDateTime.year -= 2000;
        U64ToDateTime(DateTimeToU64(stDateTime) - 1000000LL * 60 * 60 * 24 * 5, &stru_st_time);
        U64ToDateTime(DateTimeToU64(stDateTime), &stru_ed_time);

        rs_sprintf_s(startTime, sizeof(startTime), "%04d-%02d-%02d %02d:%02d:%02d",
                     stru_st_time.year + 2000,
                     stru_st_time.month,
                     stru_st_time.day,
                     stru_st_time.hour,
                     stru_st_time.minute,
                     stru_st_time.second);

        rs_sprintf_s(endTime, sizeof(endTime), "%04d-%02d-%02d %02d:%02d:%02d",
                     stru_ed_time.year + 2000,
                     stru_ed_time.month,
                     stru_ed_time.day,
                     stru_ed_time.hour,
                     stru_ed_time.minute,
                     stru_ed_time.second);

        std::string path;
        switch (type)
        {
        case 0: // SYS_LOG_ENUM
            path = C_AuditLog::Instance()->collect_Log2Tar_Sync(C_AuditLog::SYS_LOG_ENUM, startTime, endTime, NULL);
            break;
        case 1: // DBG_LOG_ENUM
            path = C_AuditLog::Instance()->collect_Log2Tar_Sync(C_AuditLog::DBG_LOG_ENUM, startTime, endTime, NULL);
            break;
        case 2: // OPT_LOG_ENUM
            path = C_AuditLog::Instance()->collect_Log2Tar_Sync(C_AuditLog::OPT_LOG_ENUM, startTime, endTime, NULL);
            break;
        case 3: // P2P_LOG_ENUM
            path = C_AuditLog::Instance()->collect_Log2Tar_Sync(C_AuditLog::P2P_LOG_ENUM, startTime, endTime, NULL);
            break;
        default:
            break;
        }

        mSleep(50);

        {
            FILE *s32FileFd;
            if (((s32FileFd = fopen(path.c_str(), "r")) != NULL))
            {
                fseek(s32FileFd, 0L, SEEK_END);
                filesize = ftell(s32FileFd);
                fseek(s32FileFd, 0L, SEEK_SET);

                if (P2P_TAR_SIZE > filesize)
                {
                    size = 0;
                    size += fread(sp.get(), 1, filesize, s32FileFd);
                }
                fclose(s32FileFd);
            }
        }

        return size;
    }

    int getLogType(std::string &log_type)
    {
        if (strncmp(log_type.c_str(), "se_system_log_enable", strlen("se_system_log_enable")) == 0) // SYS_LOG_ENUM 0
        {
            return 0;
        }
        else if (strncmp(log_type.c_str(), "se_debug_log_enable", strlen("se_debug_log_enable")) == 0) // DBG_LOG_ENUM 1
        {
            return 1;
        }
        else if (strncmp(log_type.c_str(), "sep2p_log_enable", strlen("sep2p_log_enable")) == 0) // P2P_LOG_ENUM 3
        {
            return 3;
        }

        return -1;
    }

    long long int getCompleteTar(boost::shared_ptr<char> sp, std::string &logtype)
    {
        int log_type = -1;
        log_type = getLogType(logtype);
        switch (log_type)
        {
        case 0: // SYS_LOG_ENUM
            if (!C_AuditLog::Instance()->getQuickTartype(C_AuditLog::SYS_LOG_ENUM))
            {
                C_AuditLog::Instance()->setQuickTartype(C_AuditLog::SYS_LOG_ENUM);
            }
            break;
        case 1: // DBG_LOG_ENUM
            if (!C_AuditLog::Instance()->getQuickTartype(C_AuditLog::DBG_LOG_ENUM))
            {
                C_AuditLog::Instance()->setQuickTartype(C_AuditLog::DBG_LOG_ENUM);
            }
            break;
        case 2: // OPT_LOG_ENUM
            if (!C_AuditLog::Instance()->getQuickTartype(C_AuditLog::OPT_LOG_ENUM))
            {
                C_AuditLog::Instance()->setQuickTartype(C_AuditLog::OPT_LOG_ENUM);
            }
            break;
        case 3: // P2P_LOG_ENUM
            if (!C_AuditLog::Instance()->getQuickTartype(C_AuditLog::P2P_LOG_ENUM))
            {
                C_AuditLog::Instance()->setQuickTartype(C_AuditLog::P2P_LOG_ENUM);
            }
            break;
        default:
            break;
        }

        long long int getdataSize = getCompleteTarData(sp, log_type);
        return getdataSize;
    }
#endif

    void action_getRSP2PLog(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError() || info->body.size() < 6)
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        ApiRangeNode<string> ndlogData("logData", 0, P2P_TAR_SIZE);
        ApiRangeNode<string> ndtoken("token", 0, 32);
        ApiRangeNode<string> ndLogType("logtype", 0, 32);

        std::string user_name = info->user;
        std::string sid = info->session_id;
        std::string remoteip = info->remote_ip;

        ApiRangeNode<int> ndSearchLogPos("search_log_pos", 0, 16000);
        ApiRangeNode<int> ndSearchLogNum("search_log_num", 0, 1000);
        ApiObjectNode ndNextRequest("next_request");

        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (!UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }
        httpoptlog::WebEventOptLog optlog(NET_CLT_MAINTAIN, atoi(user_name.c_str()), remoteip, "Developer Mode ExportSearchlog");

        string Transfer;
        rep.FindMember(ndtoken, Transfer);

        if (Transfer == strRSP2PLogToken && !Transfer.empty())
        {
            Transfer.clear();
            rep.FindMember(ndLogType, Transfer);
            if (strncmp(Transfer.c_str(), "search_log_enable", strlen("search_log_enable")) == 0)
            {
                LogSearchPara_t logSearchParam;
                rs_memset_s(&logSearchParam, sizeof(LogSearchPara_t), 0, sizeof(LogSearchPara_t));

                int req_pos = 0, req_num = 0;
                int nValue = 0;
                bool bFind = false;
                const hl::json::Value &objReq = rep.FindMember(ndNextRequest, bFind);
                RS_BOOL ifFirstReq = RS_FALSE;
                if (bFind && objReq.IsObject())
                {
                    if (rep.FindMember(ndSearchLogPos, nValue, &objReq))
                    {
                        req_pos = nValue;
                    }
                    if (rep.FindMember(ndSearchLogNum, nValue, &objReq))
                    {
                        req_num = nValue;
                    }
                    ifFirstReq = RS_FALSE;
                }
                else
                {
                    req_pos = 0;
                    req_num = MAX_LOG_NUM;
                    ifFirstReq = RS_TRUE;
                    if (RS_FALSE == Log::Instance()->GetAllSearchLog())
                    {
                        return rep.SetRespond(0, "SearchLog error!", "search all log failed", 500);
                    }
                }

                if (RS_TRUE == Log::Instance()->ExportSearchLog(&logSearchParam, &req_pos, &req_num))
                {
                    Log::Instance()->LogStructToJson(rep, logSearchParam, req_pos, req_num, RS_TRUE, ifFirstReq);
                    Log::Instance()->ReleaseLog((RS_S8 *)&(logSearchParam.Output));
                }
                else
                {
                    Log::Instance()->ReleaseLog((RS_S8 *)&(logSearchParam.Output));
                    return rep.SetRespond(0, "SearchLog error!", "search flash all log failed", 500);
                }
            }
#ifdef _SUPPORT_AUDITLOG_TO_TMP_
            else
            {
                hl::json::Value strVal(rapidjson::kStringType);

                boost::shared_ptr<char> sp((char *)malloc(P2P_TAR_SIZE), &free);

                long long int filesize = getCompleteTar(sp, Transfer);
                if (filesize < 0)
                {
                    rep.SetRespond(0, "CompleteTar filesize less than 0");
                    return;
                }

                boost::shared_ptr<char> b64sp((char *)malloc(P2P_TAR_SIZE), &free);
                base64_bits_to_64((unsigned char *)b64sp.get(), (unsigned char *)sp.get(), filesize);

                strVal.SetString(b64sp.get(), strlen(b64sp.get()), rep.GetDoc().GetAllocator());
                rep.AddMember(ndlogData, strVal);
                strRSP2PLogToken.clear();
                TimerPool::killTimer(desRSP2PLogTokenTid);
            }
#endif
        }
        else
        {
            rep.SetRespond(0, "Token no matching");
        }

        rep.SetRespond(1);
        return;
    }

    void action_sysOutputConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

    void action_rangeSysOutputConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_getSysOutputConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_setSysOutputConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_sysUserConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        string Transfer;
        int nValue = 0;
        int tmp;
        int index = atoi(user_name.c_str());
        bool bAdminUser = (UserManage::checkAdminUser(user_name.c_str()) ? true : false);
        ApiFixedNode<string, 4> ndType("type", list_of("SavePassword")("SavePermission")("SaveTime")("GetPermission"), list_of(0)(1)(2)(3));
        ApiObjectNode ndUserInfo("user_info");
        const IpcSysJsonPara::UserParam_t *pUserParam = NULL;
        GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        for (int i = 0; i < MAX_USER_NUM; ++i)
        {
            if (pUserParam[i].UserSwitch)
            {
                Transfer = pUserParam[i].UserName;
            }
        }

        bool isSuperPwd = RS_FALSE;

#ifdef _SUPPORT_CUSTOM_CONFIG_
        isSuperPwd = CustomConfig::Instance()->getCustomDefParam()->UserParam_t_SuperPwd ? true : false;
#endif

        vector<ApiObjectNode> vcUserInfo;

        for (int i = 0; i < MAX_USER_NUM; ++i)
        {
            Transfer.clear();

            if (i == 0)
            {
                Transfer = "ADMIN";
            }
            else
            {
                char buf[6];
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                rs_sprintf_s(buf, sizeof(buf), "USER%d", i);
                Transfer = buf;
            }

            ApiObjectNode ndUser(Transfer);
            vcUserInfo.push_back(ndUser);
        }

        if (isSuperPwd && index == MAX_USER_NUM)
        {
            Transfer = "ROOT";
            ApiObjectNode ndUser(Transfer);
            vcUserInfo.push_back(ndUser);
        }

        ApiNode<bool> ndUserEnable("user_enable");
        ApiRangeNode<string> ndUserName("username", 1, 16);
        ApiRangeNode<string> ndPwd("password", SYS_MIN_PASSWORD_LENGTH, SYS_MAX_PASSWORD_LENGTH);
        ApiNode<bool> ndPasswordEmpty("password_empty");
        ApiRangeNode<string> ndConfirmPassword("confirm_password", 0, SYS_MAX_PASSWORD_LENGTH);
        ApiRangeNode<string> ndCurrentLoginuserPwd("secondary_authentication", 0, SYS_MAX_PASSWORD_LENGTH);

        ApiObjectNode ndPermission("permission");
        ApiNode<bool> ndParameter("parameter");
        ApiNode<bool> ndLiveEnable("live_enable");
        ApiNode<bool> ndPlaybackEnable("playback_enable");
        ApiNode<bool> ndPtzEnable("ptz_enable");
        ApiNode<bool> ndRtspEnable("rtsp_right");
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiObjectNode ndencCurrentLoginuserPwd("base_secondary_authentication");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        
        ApiNode<bool> ndUserNameEnable("username_enable");

        ApiFixedNode<string, MAX_CHN_NUM> ndChannelItem("");
        initChannelNode(ndChannelItem, 0, MAX_CHN_NUM);

        if (type == ACTION_RANGE)
        {
            hl::json::Value &userInfo = rep.AddMemberRange(ndUserInfo);

            if (isSuperPwd && index == MAX_USER_NUM)
            {
                ApiFixedNode<string, MAX_USER_NUM + 1> ndUserLevel("user_level");

                ndUserLevel.AddValue("ROOT", MAX_USER_NUM);

                hl::json::Value &admin = rep.AddItemsMemberRange(vcUserInfo[0], &userInfo);
                rep.AddItemsMemberRange(ndUserEnable, &admin);
                rep.AddItemsMemberRange(ndUserName, &admin);
                rep.AddItemsMemberRange(ndUserNameEnable, &admin);
                rep.AddItemsMemberRange(ndPasswordEmpty, &admin);
                rep.AddItemsMemberRange(ndUserLevel, &admin);

                ndPwd.SetSize(SYS_MIN_PASSWORD_LENGTH, SYS_MAX_PASSWORD_LENGTH);
                ndConfirmPassword.SetSize(SYS_MIN_PASSWORD_LENGTH, SYS_MAX_PASSWORD_LENGTH);
                
                rep.AddItemsMemberRange(ndPwd, &admin);
                rep.AddItemsMemberRange(ndConfirmPassword, &admin);
                rep.AddItemsMemberRange(ndCurrentLoginuserPwd, &admin);

                hl::json::Value &user = rep.AddItemsMemberRange(vcUserInfo[index], &userInfo);
                rep.AddItemsMemberRange(ndUserEnable, &user);
                rep.AddItemsMemberRange(ndUserName, &user);
                rep.AddItemsMemberRange(ndUserNameEnable, &user);
                rep.AddItemsMemberRange(ndPasswordEmpty, &user);

                ndPwd.SetSize(SYS_MIN_PASSWORD_LENGTH, SYS_MAX_PASSWORD_LENGTH);
                ndConfirmPassword.SetSize(SYS_MIN_PASSWORD_LENGTH, SYS_MAX_PASSWORD_LENGTH);
                
                rep.AddItemsMemberRange(ndPwd, &user);
                rep.AddItemsMemberRange(ndConfirmPassword, &user);
                rep.AddItemsMemberRange(ndCurrentLoginuserPwd, &user);
            }

            for (int i = 0; i < MAX_USER_NUM; ++i)
            {
                ApiFixedNode<string, MAX_USER_NUM + 1> ndUserLevel("user_level");
                if (!bAdminUser && i != index) 
                {
                    continue;
                }

                Transfer.clear();
                if (i == 0)
                {
                    Transfer = "ADMIN";
                }
                else
                {
                    char buf[6];
                    rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                    rs_sprintf_s(buf, sizeof(buf), "USER%d", i);
                    Transfer = buf;
                }
                ndUserLevel.AddValue(Transfer, i);

                hl::json::Value &user = rep.AddItemsMemberRange(vcUserInfo[i], &userInfo);
                rep.AddItemsMemberRange(ndUserEnable, &user);
                rep.AddItemsMemberRange(ndUserName, &user);
                rep.AddItemsMemberRange(ndUserNameEnable, &user);
                rep.AddItemsMemberRange(ndPasswordEmpty, &user);
                rep.AddItemsMemberRange(ndUserLevel, &user);
                
                ndPwd.SetSize(SYS_MIN_PASSWORD_LENGTH, SYS_MAX_PASSWORD_LENGTH);
                ndConfirmPassword.SetSize(SYS_MIN_PASSWORD_LENGTH, SYS_MAX_PASSWORD_LENGTH);
                
                rep.AddItemsMemberRange(ndPwd, &user);
                rep.AddItemsMemberRange(ndConfirmPassword, &user);
                rep.AddItemsMemberRange(ndCurrentLoginuserPwd, &user);
                // rep.AddItemsMemberRange(ndLoginNum, &user);

                if (bAdminUser && i != 0)
                {
                    hl::json::Value &retPermission = rep.AddItemsMemberRange(ndPermission, &user);

                    rep.AddItemsMemberRange(ndParameter, &retPermission);
                    rep.AddItemsMemberRange(ndLiveEnable, &retPermission);
                    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
                    {
                        rep.AddItemsMemberRange(ndPlaybackEnable, &retPermission);
                    }

                    if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable || pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct || pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
                    {
                        rep.AddItemsMemberRange(ndPtzEnable, &retPermission);
                    }
                    rep.AddItemsMemberRange(ndRtspEnable, &retPermission);
                }
            }
        }
        else if (type == ACTION_GET)
        {
            int type = -1;
            rep.FindMember(ndType, type);
            ApiFixedNode<string, MAX_USER_NUM + 1> ndUserLevel("user_level", list_of("ADMIN")("USER1")("USER2")("USER3")("USER4")("USER5")("USER6")("ROOT"), list_of(0)(1)(2)(3)(4)(5)(6)(7));

            const IpcSysJsonPara::UserParam_t *pUserParam = NULL;
            GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);

            if (type == 3 && bAdminUser)
            {
                int iUserNo = -1;

                if (!(rep.FindMember(ndUserLevel, iUserNo) && iUserNo >= 0 && iUserNo < MAX_USER_NUM))
                {
                    return rep.SetRespond(0, "The request user is error!");
                }

                hl::json::Value objUser(hl::json::kObjectType);
                Transfer = pUserParam[iUserNo].UserName;
                rep.AddMember(ndUserName, Transfer, &objUser);

                hl::json::Value permission(hl::json::kObjectType);

                tmp = CHK_BIT(&pUserParam[iUserNo].UserSetRight, 0) ? 1 : 0;
                rep.AddMember(ndParameter, tmp, &permission);

                tmp = CHK_BIT(&pUserParam[iUserNo].UserSetRight, 5) ? 1 : 0;
                rep.AddMember(ndPtzEnable, tmp, &permission);

                hl::json::Value PlayBackChn(hl::json::kArrayType);
                hl::json::Value BackupChn(hl::json::kArrayType);
                hl::json::Value PreviewChn(hl::json::kArrayType);
                hl::json::Value PtzControlChn(hl::json::kArrayType);

                for (int j = 0; j != MAX_CHN_NUM; ++j)
                {
                    if (CHK_BIT(&pUserParam[iUserNo].PlayBackChannel, j))
                    {
                        rep.AddMember(ndChannelItem, j, &PlayBackChn);
                    }

                    if (CHK_BIT(&pUserParam[iUserNo].BackupChannel, j))
                    {
                        rep.AddMember(ndChannelItem, j, &BackupChn);
                    }

                    if (CHK_BIT(&pUserParam[iUserNo].PreviewChannel, j))
                    {
                        rep.AddMember(ndChannelItem, j, &PreviewChn);
                    }
                }

                rep.AddMember(ndLiveEnable, pUserParam[iUserNo].UserPreview, &permission);
                rep.AddMember(ndPlaybackEnable, pUserParam[iUserNo].UserPlayBack, &permission);
                rep.AddMember(ndRtspEnable, pUserParam[iUserNo].RtspRight, &permission);
                rep.AddMember(ndPermission, permission, &objUser);
                rep.AddMember(vcUserInfo[iUserNo], objUser);
            }
            else
            {
                hl::json::Value objUserInfo(hl::json::kObjectType);

                if (isSuperPwd && index == MAX_USER_NUM)
                {
                    hl::json::Value objadmin(hl::json::kObjectType);
                    hl::json::Value objroot(hl::json::kObjectType);
                    rep.AddMember(ndUserEnable, pUserParam[0].UserSwitch, &objadmin);
                    Transfer = pUserParam[0].UserName;
                    rep.AddMember(ndUserName, Transfer, &objadmin);
                    rep.AddMember(ndUserNameEnable, true, &objadmin);
                    rep.AddMember(ndPasswordEmpty, strlen(pUserParam[0].Password) ? false : true, &objadmin);
                    rep.AddMember(vcUserInfo[0], objadmin, &objUserInfo);

                    rep.AddMember(ndUserEnable, UserManage::instance()->m_pRootParam.UserSwitch, &objroot);
                    Transfer = UserManage::instance()->m_pRootParam.UserName;
                    rep.AddMember(ndUserName, Transfer, &objroot);
                    rep.AddMember(ndUserNameEnable, true, &objroot);
                    rep.AddMember(ndPasswordEmpty, strlen(UserManage::instance()->m_pRootParam.Password) ? false : true, &objroot);
                    rep.AddMember(vcUserInfo[index], objroot, &objUserInfo);
                }

                for (int i = 0; i < MAX_USER_NUM; ++i)
                {
                    if (!bAdminUser && i != index) 
                    {
                        continue;
                    }

                    hl::json::Value obj(hl::json::kObjectType);
                    // rep.AddMember(ndLoginNum, pstUserInfo[i].LoginNum, &obj);
                    rep.AddMember(ndUserEnable, pUserParam[i].UserSwitch, &obj);
                    Transfer = pUserParam[i].UserName;
                    rep.AddMember(ndUserName, Transfer, &obj);
                    rep.AddMember(ndUserNameEnable, true, &obj);
                    rep.AddMember(ndPasswordEmpty, strlen(pUserParam[i].Password) ? false : true, &obj);
                    rep.AddMember(vcUserInfo[i], obj, &objUserInfo);
                }
                rep.AddMember(ndUserInfo, objUserInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            int type = -1;
            if (!rep.FindMember(ndType, type))
            {
                return rep.SetRespond(0, "Type error!");
            }

            IpcSysJsonPara::UserParam_t userParam[MAX_USER_NUM], userParamBp[MAX_USER_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam);
            rs_memcpy_s(userParamBp, sizeof(userParam), userParam, sizeof(userParam));

            bool bFind = false;
            bool bAuth = false;
            httpoptlog::WebEventOptLog optlog(NET_CLT_USERSET, atoi(user_name.c_str()), remoteip);
            const hl::json::Value &objUserInfo = rep.FindMember(ndUserInfo, bFind);
            if (bFind && objUserInfo.IsObject())
            {
                for (int id = 0; id < MAX_USER_NUM; ++id)
                {
                    const hl::json::Value &objUser = rep.FindMember(vcUserInfo[id], bFind, &objUserInfo);
                    const hl::json::Value &objInfo = rep.FindMember(ndencCurrentLoginuserPwd, bAuth);

                    if (bFind && objUser.IsObject())
                    {
                        if (!bAdminUser && index != id && !(isSuperPwd && index == MAX_USER_NUM))
                        {
                            
                            return rep.SetRespond(0, "User can only set own information!", "overreach");
                        }

                         
                        if (type == 0)
                        {
                            RS_S8 username[24] = {0};
                            RS_S8 password[24] = {0};
                            RS_S8 currentLoginuserPwd[24] = {0};
                            bool bUserEnabled = UserManage::isUserEnabled(id);
                            int userEnabled = 0;
                            int result = 0;

                            if ((!rep.FindMember(ndUserEnable, userEnabled, &objUser)) ||
                                (!rep.FindMember(ndUserName, username, sizeof(username), &objUser)))
                            {
                                
                                return rep.SetRespond(0, "The request data error!");
                            }

                            if (bFind && objUser.IsObject())
                            {
                                string Transfer;
                                RS_S32 nValue = -1;

                                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo))
                                {
                                    if (!authentication(rep, nValue, Transfer.c_str(), atoi(user_name.c_str()), remoteip))
                                    {
                                        return;
                                    }
                                }
                                else
                                {
                                    CDEBUG(DBG_COLOR_RED, "The request data auth error");
                                    return rep.SetRespond(0, "The request data auth error!");
                                }
                            }

                            rs_memset_s(password, sizeof(password), 0, sizeof(password));
                            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind, &objUser);
                            if (bFind && objInfo.IsObject())
                            {
                                string peer_key;
                                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                                    rep.FindMember(ndPeerKey, peer_key, &objInfo))
                                {
                                    string out;

                                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                                    {
                                        rs_strncpy_s(password, sizeof(password), out.c_str(), out.length());

                                        if (strlen(password) == 0 && strlen(userParam[id].Password) == 0)
                                        {
                                            
                                            return rep.SetRespond(0, "The password is empty!", "pwd_empty");
                                        }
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
                                if (((!bUserEnabled && userEnabled) || !bAdminUser) && strlen(userParam[id].Password) == 0)
                                {
                                    return rep.SetRespond(0, "The request data error![user is not enable]");
                                }
                            }

                            if (bAdminUser) 
                            {
                                bUserEnabled = userEnabled ? true : false;
                            }

                            if (bUserEnabled)
                            {
                                for (int i = 0; username[i] != 0; i++) 
                                {
                                    if (isspace(username[i]))
                                    {
                                        return rep.SetRespond(0, "The user name contains Spaces!", "username_error");
                                    }
                                }
                                result = UserManage::validateUserName(id, username);
                                if (UserManage::UVR_Empty == result)
                                {
                                    
                                    return rep.SetRespond(0, "The user name is empty!", "username_empty");
                                }
                                else if (UserManage::UVR_SameToOther == result)
                                {
                                    
                                    return rep.SetRespond(0, "The user name already exists!", "username_repeat");
                                }
                                else if (isSuperPwd && (strcmp(username, "root") == 0))
                                {
                                    return rep.SetRespond(0, "When the superpassword opened, cannot set root as username ", "username_error");
                                }
                            }

                            if (bUserEnabled)
                            {
                                if (strlen(password) != 0) 
                                {
                                    result = UserManage::validatePassword(id, username, password);
                                    if (UserManage::PVR_OK != result)
                                    {
                                        if (UserManage::PVR_Empty == result)
                                        {
                                            
                                            return rep.SetRespond(0, "The password is empty!", "pwd_empty");
                                        }
                                        else if (UserManage::PVR_TooShort == result || UserManage::PVR_TooLong == result)
                                        {
                                            
                                            return rep.SetRespond(0, "The password length error!", "pwd_length_err");
                                        }
                                        else if (UserManage::PVR_UnEqual == result)
                                        {
                                            
                                            return rep.SetRespond(0, "The password cannot be the same as the user name or the user name written backwards!", "pwd_equal_name");
                                        }
                                        else if (UserManage::PVR_Repeated == result)
                                        {
                                            
                                            return rep.SetRespond(0, "The new and old passwords must be two characters different!", "pwd_repeated");
                                        }
                                        else if (UserManage::PVR_TooWeak == result)
                                        {
                                            
                                            return rep.SetRespond(0, "The password is not conform to rules!", "pwd_weak_rule");
                                        }
                                        else if (UserManage::PVR_NoContinuity == result)
                                        {
                                            return rep.SetRespond(0, "8~9 characters:Combination of alphabet,number and special character.10~15 characters:Combination of two or more of alphabets,numbers and special characters.Contiguous or repeated characters or key arrangement are prohibited.", "c23_pwd_check_failed");
                                        }
                                        else
                                        {
                                            
                                            return rep.SetRespond(0, "The password is invalid!", "pwd_invalid");
                                        }
                                    }
                                }
                            }

                            userParam[id].UserSwitch = (RS_U8)bUserEnabled;

                            if (bUserEnabled)
                            {

                                size_t size = sizeof(userParam[id].UserName);
                                rs_memset_s(userParam[id].UserName, size, 0, size);
                                rs_strncpy_s(userParam[id].UserName, size, username, sizeof(username));

                                if (strlen(password) != 0)
                                {
                                    IpcSysJsonPara::UserParam_t *userinfo = &(userParam[id]);
                                    rs_memset_s(userinfo->Password, sizeof(userinfo->Password), 0, sizeof(userinfo->Password));
                                    rs_strncpy_s(userinfo->Password, sizeof(userinfo->Password), password, sizeof(password));

                                    if (0 != memcmp(userParam, userParamBp, sizeof(IpcSysJsonPara::UserParam_t))) 
                                    {
                                        IpcSysJsonPara::RtspParam_t Rtsp;
                                        IpcSysJsonPara::RtspParam_t RtspBp;
                                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, Rtsp);
                                        rs_memcpy_s(&RtspBp, sizeof(IpcSysJsonPara::RtspParam_t), &Rtsp, sizeof(IpcSysJsonPara::RtspParam_t));
                                        rs_memcpy_s(Rtsp.RtspUserName, sizeof(Rtsp.RtspUserName), userParam[0].UserName, sizeof(Rtsp.RtspUserName));
                                        rs_memcpy_s(Rtsp.RtspPassword, sizeof(Rtsp.RtspPassword), userParam[0].Password, sizeof(Rtsp.RtspPassword));
                                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, Rtsp, false);  
                                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP, &RtspBp, &Rtsp);
                                    }

                                    
                                    userinfo->stLastModifyPasswd = SysTimeManage::GetSysTime();
                                    userinfo->stLastModifyPasswd.year -= 2000;
                                }
                            }
                            userParam[id].PwdSwitch = 1;

                            if (id != 0)
                            {
                                userParam[id].FirstLoginFlag = 0;
                            }
                        }

                         
                        if (type == 1)
                        {
                            if (!(bAdminUser && id != 0))
                            {
                                return rep.SetRespond(0, "The request user is error!");
                            }

                            const hl::json::Value &permission = rep.FindMember(ndPermission, bFind, &objUser);

                            if (permission.IsObject())
                            {
                                if (rep.FindMember(ndLiveEnable, nValue, &permission))
                                {
                                    userParam[id].UserPreview = nValue;
                                    if(nValue)
									{
										userParam[id].PreviewChannel = 0xffffffff;	
									}
                                }

                                if (rep.FindMember(ndPlaybackEnable, nValue, &permission))
                                {
                                    userParam[id].UserBackup = nValue;
                                    userParam[id].UserPlayBack = nValue;
                                    if(nValue)
									{
	                                    userParam[id].PlayBackChannel = 0xffffffff;
	                                    userParam[id].BackupChannel = 0xffffffff;
									}
                                }

                                if (rep.FindMember(ndRtspEnable, nValue, &permission))
                                {
                                    userParam[id].RtspRight = nValue;
                                }

                                if (rep.FindMember(ndParameter, nValue, &permission))
                                {
                                    if (0 == nValue)
                                    {
                                        CLR_BIT(&userParam[id].UserSetRight, 0);
                                    }
                                    else
                                    {
                                        SET_BIT(&userParam[id].UserSetRight, 0);
                                    }
                                }

                                if (rep.FindMember(ndPtzEnable, nValue, &permission))
                                {
                                    if (0 == nValue)
                                    {
                                        CLR_BIT(&userParam[id].UserSetRight, 5);
                                    }
                                    else
                                    {
                                        SET_BIT(&userParam[id].UserSetRight, 5);
                                    }
                                }

                                if (userParam[id].UserPlayBack == 1)
                                {
                                    SET_BIT_UNINT(&userParam[id].UserSetRight, 7); 
                                }
                                else
                                {
                                    CLR_BIT_UNINT(&userParam[id].UserSetRight, 7);
                                }
                                if (userParam[id].UserPreview == 1)
                                {
                                    SET_BIT_UNINT(&userParam[id].UserSetRight, 9); 
                                    SET_BIT_UNINT(&userParam[id].UserSetRight, 8); 
                                }
                                else
                                {
                                    CLR_BIT_UNINT(&userParam[id].UserSetRight, 9); 
                                    CLR_BIT_UNINT(&userParam[id].UserSetRight, 8);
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
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &userParamBp, &userParam);
        }

        return rep.SetRespond(1);
    }

    void action_rangeSysUserConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_UserManagement);
    }

    void action_getSysUserConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_UserManagement);
    }

    void action_setSysUserConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_UserManagement);
    }

    void action_StatementConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        ApiRangeNode<string> ndFileName("statement_file_name", 1, 48);

        if (type == ACTION_RANGE)
            rep.AddMemberRange(ndFileName);
        else if (type == ACTION_GET)
        {
            string Transfer;
            Transfer = "privacy_statement";
            rep.AddMember(ndFileName, Transfer);
        }
    }

    void action_rangeStatementConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Statement);
    }

    void action_getStatementConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Statement);
    }

    void action_getSysBaseInfo(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document doc;

        if (info->body.size())
        {
            if (doc.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &doc;
        }

        std::string user_name = info->user;
        AutoReply rep(*v, handle);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        hl::json::document::AllocatorType &allocator = rep.GetDoc().GetAllocator();

        const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
        GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
#ifdef _SUPPORT_NETWORK_P2PPUSH_
        const IpcSysJsonPara::P2PParam_t *pst2pParam = NULL;
        GetStructPtrM(pst2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);

        const IpcSysJsonPara::SysGeneralParam_t *pstSysGenparam = NULL;
        GetStructPtrM(pstSysGenparam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
#endif
        const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
        GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);

        ReadOnlyparam_t stReadOnlyparam;
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);

        string Transfer;

		Transfer.clear();
		if (0 < strlen(stReadOnlyparam.CloudId) && 128 > strlen(stReadOnlyparam.CloudId))
		{
			Transfer = stReadOnlyparam.CloudId;
			rep.GetData().AddMember("cloud_id", Transfer, allocator);
		}

        Transfer.clear();
        char tdevtype[256] = {0};
        rs_strncpy_s(tdevtype, sizeof(tdevtype), pstKeyParam->ServiceID, sizeof(pstKeyParam->ServiceID));
        StripInvalidchar(tdevtype, sizeof(pstKeyParam->ServiceID));
        Transfer = strlen(tdevtype) == 0 ? "000000" : tdevtype;
        rep.GetData().AddMember("device_id", Transfer, allocator);

        Transfer.clear();
        Transfer = pstKeyParam->DeviceName;
        rep.GetData().AddMember("device_name", Transfer, allocator);

        if (isalpha(pstKeyParam->DeviceType[0]) || isdigit(pstKeyParam->DeviceType[0]))
        {
            Transfer.clear();
            Transfer = pstKeyParam->DeviceType;
            rep.GetData().AddMember("device_type", Transfer, allocator);
        }

        Transfer.clear();
        Transfer = pstKeyParam->MainBoard;
        if (strlen(pstKeyParam->MainBoard) != 0 && Transfer.find("RS-") != -1)
        {
            Transfer = Transfer.substr(3);
        }
        rep.GetData().AddMember("hardware_version", Transfer, allocator);

        Transfer.clear();
        Transfer = pIpcJParmManage().getFuncSwitch()->AppVersion;
        rep.GetData().AddMember("software_version", Transfer, allocator);

        Transfer.clear();
        Transfer = pIpcJParmManage().getFuncSwitch()->IEVersion;
        rep.GetData().AddMember("ie_client_version", Transfer, allocator);

        if (!pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
        {
            Transfer.clear();
            std::string str = CIntfDomeManage::Instance()->GetDomeMcuVesion();
            rep.GetData().AddMember("mcu_software_version", str, allocator);
        }

        std::string sMacAddr;
#ifdef _SUPPORT_NETWORK_WIFI_
        sMacAddr = GetDevMacAddr();
        if (sMacAddr.empty())
        {
            sMacAddr = GetDevMacAddr(NULL, "wlan0");
        }
        else
#endif
        {
            char buf[64]{};
            rs_sprintf_s(buf, sizeof(buf), "%02X-%02X-%02X-%02X-%02X-%02X", pstKeyParam->MacAddr[0],
                         pstKeyParam->MacAddr[1], pstKeyParam->MacAddr[2], pstKeyParam->MacAddr[3],
                         pstKeyParam->MacAddr[4], pstKeyParam->MacAddr[5]);
            sMacAddr = buf;
        }
        rep.GetData().AddMember("mac_address", sMacAddr, allocator);
        #ifdef _SUPPORT_RS_CLOUD_
        if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_PG)
        {
            Transfer.clear();
            Transfer = RsCloud::Instance()->GetDynamicCodeAndP2pidData();
            rep.GetData().AddMember("qrcode_str", Transfer, allocator);
        }
        #endif


#ifdef _SUPPORT_NETWORK_P2PPUSH_
        if (pstSysGenparam->P2PSwitch == 1 || pstSysGenparam->P2PSwitch == 0)
        {
            if (P2P_RST_TUTK == pCMainThread()->GetP2pType())
            {
                RS_S8 TempP2pUID[32] = {0};
                rs_memcpy_s(&TempP2pUID, sizeof(TempP2pUID), pst2pParam->Uid + 3, sizeof(pst2pParam->Uid) - 3);
                Transfer.clear();
                Transfer = TempP2pUID;
            }
            else
            {
                Transfer.clear();
                Transfer = pst2pParam->Uid;
            }

            if (Transfer.length() != 0 && !IsInvalidchar((char*)pst2pParam->Uid,sizeof(pst2pParam->Uid)))
            {
                rep.GetData().AddMember("p2p_id", Transfer, allocator);
            }
        }
#ifdef _SUPPORT_RSP2P_
        Transfer.clear();
        char iotidstr[128] = {0};
        rs_strncpy_s(iotidstr, sizeof(iotidstr), (char *)stReadOnlyparam.rsIotId, sizeof(stReadOnlyparam.rsIotId));
        Transfer = (IsInvalidchar(iotidstr, sizeof(iotidstr)) || strlen(iotidstr) < 10) ? "" : iotidstr;
        rep.GetData().AddMember("iot_id", Transfer, allocator);
        if (strlen(iotidstr) > 10 && !IsInvalidchar(iotidstr, sizeof(iotidstr)))
        {
            if (pstSysGenparam->P2PSwitch == 1 || pstSysGenparam->P2PSwitch == 0)
            {
                rep.GetData().AddMember("p2p_id", Transfer, allocator);
            }
        }
#endif
#endif
        rep.GetData().AddMember("flash_write_cnt", pstKeyParam->FlashWriteCount, allocator);

		vector<string> langStrList = {
        	"simplified Chinese", "traditional Chinese", "Czech", "Danish", "English", "Finnish", "French",
            "German", "Greek", "Hebrew", "Hungarian", "Italian", "Japanese", "Polish", "Portuguese", "Russian",
            "Spanish", "Thai", "Slovenian", "Romanian", "Bulgarian", "Arabic", "Indian", "Vietnamese", "Dutch",
            "Turkish", "Persian", "Swedish", "Korean", "Indonesian", "Portuguese (Brazil)", "Flemish", "Ukraine",
            "Slovensky"};
		if ((pIpcJParmManage().getFuncSwitch()->CurLanguage >= 0) &&
			(pIpcJParmManage().getFuncSwitch()->CurLanguage < LANGUAGE_MAX))
		{
			Transfer.clear();
			Transfer = langStrList[pIpcJParmManage().getFuncSwitch()->CurLanguage];
			rep.GetData().AddMember("language", Transfer, allocator);
		}


#if defined(_SUPPORT_DSENSOR_)
	Transfer.clear();
	char stitchingidstr[32] = {0};
	rs_memcpy_s(stitchingidstr, sizeof(stitchingidstr), DSENSOR::Instance()->m_pstHead->stitchingID, sizeof(DSENSOR::Instance()->m_pstHead->stitchingID));
	Transfer = IsInvalidchar(stitchingidstr,sizeof(stitchingidstr)) ? "" : stitchingidstr;
	if(Transfer.length() != 0)
	{
		rep.GetData().AddMember("stitchingID", Transfer, allocator);
	}
#endif


        return rep.SetRespond(1);
    }

    void action_getSysRecordInfo(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

    void action_getSysNetworkInfo(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

#ifdef _SUPPORT_SNMPD_
    void action_SnmpConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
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

        ApiNode<bool> snmp_enable("snmp_enable");
        ApiRangeNode<int> snmp_port("snmp_port", 1, 65535);
        ApiRangeNode<int> trap_port("trap_port", 1, 65535);
        ApiFixedNode<string, 3> snmp_versions("snmp_versions", list_of("V3"), list_of(2));
        ApiFixedNode<string, 3> security_level("security_level", list_of("NoAuth,NoPriv")("Auth,NoPriv")("Auth,Priv"), false, 0);
        ApiRangeNode<string> trap_ipaddr("trap_ipaddr", 0, 32);
        ApiRangeNode<string> read_community("read_community", 0, 16);
        ApiRangeNode<string> write_community("write_community", 0, 16);
        ApiObjectNode Authentication("authentication");
        ApiObjectNode readonly_user("readonly_user");
        ApiObjectNode readwrite_user("readwrite_user");
        ApiFixedNode<string, 2> authentication_type("authentication_type", list_of("MD5")("SHA"), list_of(0)(1));
        ApiFixedNode<string, 1> encrypted_type("encrypted_type", list_of("CBC-DES"), list_of(0));
        ApiRangeNode<string> username("username", 0, 16);
        ApiRangeNode<string> authentication_password("authentication_password", 0, 16);
        ApiRangeNode<string> encrypted_password("encrypted_password", 0, 16);
        ApiNode<bool> authentication_password_empty("authentication_password_empty");
        ApiNode<bool> encrypted_password_empty("encrypted_password_empty");
        ApiObjectNode ndencAuPwd("base_enc_authentication_password");
        ApiObjectNode ndencEnPwd("base_enc_encrypted_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);

        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            snmp_port.SetDefaultValue(161);
            rep.AddMemberRange(snmp_port, NULL, "", "", AutoReply::MODE_R, true, true);
            rep.AddMemberRange(snmp_enable);
            trap_port.SetDefaultValue(162);
            rep.AddMemberRange(trap_port, NULL, "", "", AutoReply::MODE_R, true, true);
            rep.AddMemberRange(snmp_versions);
            rep.AddMemberRange(security_level);
            rep.AddMemberRange(trap_ipaddr);
            rep.AddMemberRange(read_community);
            rep.AddMemberRange(write_community);

            hl::json::Value &objectitem = rep.AddMemberRange(Authentication);
            hl::json::Value &object = rep.AddItemsMemberRange(readonly_user, &objectitem);
            rep.AddItemsMemberRange(authentication_type, &object);
            rep.AddItemsMemberRange(encrypted_type, &object);

            hl::json::Value &retusername = rep.AddItemsMemberRange(username, &object, "Each range {min_len,max_len} corresponds to one snmp_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(username, 0, 16, &retusername);
            rep.AddMemberValueRange(username, 1, 16, &retusername);

            hl::json::Value &retauthentication_password = rep.AddItemsMemberRange(authentication_password, &object, "Each range {min_len,max_len} corresponds to one snmp_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(authentication_password, 0, 16, &retauthentication_password);
            rep.AddMemberValueRange(authentication_password, 8, 16, &retauthentication_password);

            hl::json::Value &retencrypted_password = rep.AddItemsMemberRange(encrypted_password, &object, "Each range {min_len,max_len} corresponds to one snmp_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(encrypted_password, 0, 16, &retencrypted_password);
            rep.AddMemberValueRange(encrypted_password, 8, 16, &retencrypted_password);
            rep.AddItemsMemberRange(authentication_password_empty, &object);
            rep.AddItemsMemberRange(encrypted_password_empty, &object);

            hl::json::Value &object1 = rep.AddItemsMemberRange(readwrite_user, &objectitem);
            rep.AddItemsMemberRange(authentication_type, &object1);
            rep.AddItemsMemberRange(encrypted_type, &object1);

            hl::json::Value &retusername1 = rep.AddItemsMemberRange(username, &object1, "Each range {min_len,max_len} corresponds to one snmp_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(username, 0, 16, &retusername1);
            rep.AddMemberValueRange(username, 1, 16, &retusername1);

            hl::json::Value &retauthentication_password1 = rep.AddItemsMemberRange(authentication_password, &object1, "Each range {min_len,max_len} corresponds to one snmp_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(authentication_password, 0, 16, &retauthentication_password1);
            rep.AddMemberValueRange(authentication_password, 8, 16, &retauthentication_password1);

            hl::json::Value &retencrypted_password1 = rep.AddItemsMemberRange(encrypted_password, &object1, "Each range {min_len,max_len} corresponds to one snmp_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(encrypted_password, 0, 16, &retencrypted_password1);
            rep.AddMemberValueRange(encrypted_password, 8, 16, &retencrypted_password1);
            rep.AddItemsMemberRange(authentication_password_empty, &object1);
            rep.AddItemsMemberRange(encrypted_password_empty, &object1);
        }
        else if (type == ACTION_GET)
        {
            hl::json::Value objChannel(hl::json::kObjectType);
            const IpcSysJsonPara::SnmpParam_t *pstSnmp = NULL;
            GetStructPtrM(pstSnmp, IpcSysJsonPara::SnmpParam_t, IpcSysJsonPara::TYPE_NETWORK_SNMP);

            rep.AddMember(snmp_enable, pstSnmp->SnmpEnable ? true : false);
            rep.AddMember(snmp_port, pstSnmp->SnmpPort);
            rep.AddMember(trap_port, pstSnmp->Trapport);
            DEBUG("come here  snmp_versions: %d\n", (unsigned int)pstSnmp->SnmpVersions);
            if(pstSnmp->SnmpVersions == 1 || pstSnmp->SnmpVersions == 2 )       
            {
                rep.AddMember(snmp_versions, pstSnmp->SnmpVersions - 1);
            }
            else if(pstSnmp->SnmpVersions == 3)                                
            {       

                rep.AddMember(snmp_versions, pstSnmp->SnmpVersions - 2);
        
                IpcSysJsonPara::SnmpParam_t stSnmpParam, stSnmpParamBp;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_SNMP, stSnmpParam);
                rs_memcpy_s(&stSnmpParamBp, sizeof(stSnmpParam), &stSnmpParam, sizeof(stSnmpParam));
                stSnmpParam.SnmpVersions = 2;

                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_SNMP, stSnmpParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_SNMP, &stSnmpParamBp, &stSnmpParam);
            }
            else if( pstSnmp->SnmpVersions == 4)                         
            {
                rep.AddMember(snmp_versions, pstSnmp->SnmpVersions - 2);
            }
            else
            {
                rep.AddMember(snmp_versions, 0);
            }         
            if(pstSnmp->SecurityLevel == 0 || pstSnmp->SecurityLevel == 1 || pstSnmp->SecurityLevel == 2)
            {
                rep.AddMember(security_level, pstSnmp->SecurityLevel);
            }
            else         
            {
                rep.AddMember(security_level, 0);        
            }
            Transfer.clear();
            Transfer = pstSnmp->TrapIPAddr;
            rep.AddMember(trap_ipaddr, Transfer);
            Transfer.clear();
            Transfer = pstSnmp->readcommunity;
            rep.AddMember(read_community, Transfer);
            Transfer.clear();
            Transfer = pstSnmp->writecommunity;
            rep.AddMember(write_community, Transfer);

            hl::json::Value objectinfoItem(hl::json::kObjectType);
            hl::json::Value objectinfo(hl::json::kObjectType);
            rep.AddMember(authentication_type, pstSnmp->Authentication[0].Authentication, &objectinfo);
            rep.AddMember(encrypted_type, pstSnmp->Authentication[0].EncryptedType, &objectinfo);
            Transfer.clear();
            Transfer = pstSnmp->Authentication[0].Username;
            rep.AddMember(username, Transfer, &objectinfo);
            Transfer = "";
            rep.AddMember(authentication_password, Transfer, &objectinfo);
            rep.AddMember(encrypted_password, Transfer, &objectinfo);
            rep.AddMember(authentication_password_empty, strlen(pstSnmp->Authentication[0].AuthenticationPassword) ? false : true, &objectinfo);
            rep.AddMember(encrypted_password_empty, strlen(pstSnmp->Authentication[0].EncryptedPassword) ? false : true, &objectinfo);
            rep.AddMember(readonly_user, objectinfo, &objectinfoItem);

            hl::json::Value objectinfo1(hl::json::kObjectType);
            rep.AddMember(authentication_type, pstSnmp->Authentication[1].Authentication, &objectinfo1);
            rep.AddMember(encrypted_type, pstSnmp->Authentication[1].EncryptedType, &objectinfo1);
            Transfer.clear();
            Transfer = pstSnmp->Authentication[1].Username;
            rep.AddMember(username, Transfer, &objectinfo1);
            Transfer = "";
            rep.AddMember(authentication_password, Transfer, &objectinfo1);
            rep.AddMember(encrypted_password, Transfer, &objectinfo1);
            rep.AddMember(authentication_password_empty, strlen(pstSnmp->Authentication[1].AuthenticationPassword) ? false : true, &objectinfo1);
            rep.AddMember(encrypted_password_empty, strlen(pstSnmp->Authentication[1].EncryptedPassword) ? false : true, &objectinfo1);
            rep.AddMember(readwrite_user, objectinfo1, &objectinfoItem);
            rep.AddMember(Authentication, objectinfoItem);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::SnmpParam_t stSnmpParam, stSnmpParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_SNMP, stSnmpParam);
            rs_memcpy_s(&stSnmpParamBp, sizeof(stSnmpParam), &stSnmpParam, sizeof(stSnmpParam));

            if (rep.FindMember(snmp_enable, nValue))
            {
                stSnmpParam.SnmpEnable = nValue;
            }

            if (rep.FindMember(snmp_port, nValue))
            {
                stSnmpParam.SnmpPort = nValue;
            }
            if (rep.FindMember(trap_port, nValue))
            {
                stSnmpParam.Trapport = nValue;
            }
            if (rep.FindMember(snmp_versions, nValue))
            {
                if(nValue == 0 || nValue == 1)
                {
                    stSnmpParam.SnmpVersions = nValue + 1;
                }
                if(nValue == 2)
                {
                    stSnmpParam.SnmpVersions = nValue + 2;
                }
                else
                {
                    CDEBUG(DBG_COLOR_BLUE,"ERROR: snmp_versions value is error!");
                }
            }
            if (rep.FindMember(security_level, nValue))
            {
                stSnmpParam.SecurityLevel = nValue;
            }
            if (rep.FindMember(trap_ipaddr, Transfer))
            {
                rs_memset_s(stSnmpParam.TrapIPAddr, sizeof(stSnmpParam.TrapIPAddr), 0, sizeof(stSnmpParam.TrapIPAddr));
                rs_sprintf_s(stSnmpParam.TrapIPAddr, sizeof(stSnmpParam.TrapIPAddr), "%s", Transfer.c_str());
            }
            if (rep.FindMember(read_community, Transfer))
            {
                rs_memset_s(stSnmpParam.readcommunity, sizeof(stSnmpParam.readcommunity), 0, sizeof(stSnmpParam.readcommunity));
                rs_sprintf_s(stSnmpParam.readcommunity, sizeof(stSnmpParam.readcommunity), "%s", Transfer.c_str());
            }
            if (rep.FindMember(write_community, Transfer))
            {
                rs_memset_s(stSnmpParam.writecommunity, sizeof(stSnmpParam.writecommunity), 0, sizeof(stSnmpParam.writecommunity));
                rs_sprintf_s(stSnmpParam.writecommunity, sizeof(stSnmpParam.writecommunity), "%s", Transfer.c_str());
            }
            httpoptlog::WebEventOptLog optlog(NET_CLT_NETSET, atoi(user_name.c_str()), remoteip, "SNMP");

            if (stSnmpParam.SnmpVersions == 4)
            {
                bool bFind = false;
                const hl::json::Value &objitem = rep.FindMember(Authentication, bFind);

                do
                {
                    const hl::json::Value &object = rep.FindMember(readonly_user, bFind, &objitem);
                    if (rep.FindMember(authentication_type, nValue, &object))
                    {
                        stSnmpParam.Authentication[0].Authentication = nValue;
                    }

                    if (rep.FindMember(encrypted_type, nValue, &object))
                    {
                        stSnmpParam.Authentication[0].EncryptedType = nValue;
                    }

                    if (rep.FindMember(username, Transfer, &object))
                    {
                        if ((stSnmpParam.SnmpEnable == 1) && (Transfer.length() > 0) && (Transfer.length() < 17))
                        {
                            rs_memset_s(stSnmpParam.Authentication[0].Username, sizeof(stSnmpParam.Authentication[0].Username), 0, sizeof(stSnmpParam.Authentication[0].Username));
                            rs_sprintf_s(stSnmpParam.Authentication[0].Username, sizeof(stSnmpParam.Authentication[0].Username), "%s", Transfer.c_str());
                        }
                        else
                        {
                            if ((stSnmpParam.SnmpEnable == 0) && (Transfer.length() < 17))
                            {
                                rs_memset_s(stSnmpParam.Authentication[0].Username, sizeof(stSnmpParam.Authentication[0].Username), 0, sizeof(stSnmpParam.Authentication[0].Username));
                                rs_sprintf_s(stSnmpParam.Authentication[0].Username, sizeof(stSnmpParam.Authentication[0].Username), "%s", Transfer.c_str());
                            }
                            else
                            {
                                return rep.SetRespond(0, "The readonly_user Username out of range !");
                            }
                        }
                    }

                    const hl::json::Value &objAuInfo = rep.FindMember(ndencAuPwd, bFind, &object);
                    if (bFind && objAuInfo.IsObject())
                    {
                        string peer_key;
                        if (rep.FindMember(ndcipher, Transfer, &objAuInfo) && rep.FindMember(ndseq, nValue, &objAuInfo) && rep.FindMember(ndPeerKey, peer_key, &objAuInfo))
                        {
                            string out;
                            if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                            {
                                rs_memset_s(stSnmpParam.Authentication[0].AuthenticationPassword, sizeof(stSnmpParam.Authentication[0].AuthenticationPassword), 0, sizeof(stSnmpParam.Authentication[0].AuthenticationPassword));
                                rs_strcpy_s(stSnmpParam.Authentication[0].AuthenticationPassword, sizeof(stSnmpParam.Authentication[0].AuthenticationPassword), out.c_str());
                            }
                            else
                            {
                                Transfer = "< " + (ndencAuPwd.ObjName() + " is invalid! >,");
                                rep.AddInValidMember(Transfer);
                            }
                        }
                    }

                    const hl::json::Value &objEnInfo = rep.FindMember(ndencEnPwd, bFind, &object);
                    if (bFind && objEnInfo.IsObject())
                    {
                        string peer_key;
                        if (rep.FindMember(ndcipher, Transfer, &objEnInfo) && rep.FindMember(ndseq, nValue, &objEnInfo) && rep.FindMember(ndPeerKey, peer_key, &objEnInfo))
                        {
                            string out;
                            if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                            {
                                rs_memset_s(stSnmpParam.Authentication[0].EncryptedPassword, sizeof(stSnmpParam.Authentication[0].EncryptedPassword), 0, sizeof(stSnmpParam.Authentication[0].EncryptedPassword));
                                rs_strcpy_s(stSnmpParam.Authentication[0].EncryptedPassword, sizeof(stSnmpParam.Authentication[0].EncryptedPassword), out.c_str())
                            }
                            else
                            {
                                Transfer = "< " + (ndencEnPwd.ObjName() + " is invalid! >,");
                                rep.AddInValidMember(Transfer);
                            }
                        }
                    }
                } while (0);

                do
                {
                    const hl::json::Value &object = rep.FindMember(readwrite_user, bFind, &objitem);
                    if (rep.FindMember(authentication_type, nValue, &object))
                    {
                        stSnmpParam.Authentication[1].Authentication = nValue;
                    }

                    if (rep.FindMember(encrypted_type, nValue, &object))
                    {
                        stSnmpParam.Authentication[1].EncryptedType = nValue;
                    }

                    if (rep.FindMember(username, Transfer, &object))
                    {
                        if ((stSnmpParam.SnmpEnable == 1) && (Transfer.length() > 0) && (Transfer.length() < 17))
                        {
                            rs_memset_s(stSnmpParam.Authentication[1].Username, sizeof(stSnmpParam.Authentication[1].Username), 0, sizeof(stSnmpParam.Authentication[1].Username));
                            rs_sprintf_s(stSnmpParam.Authentication[1].Username, sizeof(stSnmpParam.Authentication[1].Username), "%s", Transfer.c_str());
                        }
                        else
                        {
                            if ((stSnmpParam.SnmpEnable == 0) && (Transfer.length() < 17))
                            {
                                rs_memset_s(stSnmpParam.Authentication[1].Username, sizeof(stSnmpParam.Authentication[1].Username), 0, sizeof(stSnmpParam.Authentication[1].Username));
                                rs_sprintf_s(stSnmpParam.Authentication[1].Username, sizeof(stSnmpParam.Authentication[1].Username), "%s", Transfer.c_str());
                            }
                            else
                            {
                                return rep.SetRespond(0, "The readwrite_user Username out of range !");
                            }
                        }
                    }

                    const hl::json::Value &objAuInfo = rep.FindMember(ndencAuPwd, bFind, &object);
                    if (bFind && objAuInfo.IsObject())
                    {
                        string peer_key;
                        if (rep.FindMember(ndcipher, Transfer, &objAuInfo) && rep.FindMember(ndseq, nValue, &objAuInfo) && rep.FindMember(ndPeerKey, peer_key, &objAuInfo))
                        {
                            string out;
                            if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                            {
                                rs_memset_s(stSnmpParam.Authentication[1].AuthenticationPassword, sizeof(stSnmpParam.Authentication[1].AuthenticationPassword), 0, sizeof(stSnmpParam.Authentication[1].AuthenticationPassword));
                                rs_strcpy_s(stSnmpParam.Authentication[1].AuthenticationPassword, sizeof(stSnmpParam.Authentication[1].AuthenticationPassword), out.c_str());
                            }
                            else
                            {
                                Transfer = "< " + (ndencAuPwd.ObjName() + " is invalid! >,");
                                rep.AddInValidMember(Transfer);
                            }
                        }
                    }

                    const hl::json::Value &objEnInfo = rep.FindMember(ndencEnPwd, bFind, &object);
                    if (bFind && objEnInfo.IsObject())
                    {
                        string peer_key;
                        if (rep.FindMember(ndcipher, Transfer, &objEnInfo) && rep.FindMember(ndseq, nValue, &objEnInfo) && rep.FindMember(ndPeerKey, peer_key, &objEnInfo))
                        {
                            string out;
                            if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                            {
                                rs_memset_s(stSnmpParam.Authentication[1].EncryptedPassword, sizeof(stSnmpParam.Authentication[1].EncryptedPassword), 0, sizeof(stSnmpParam.Authentication[1].EncryptedPassword));
                                rs_strcpy_s(stSnmpParam.Authentication[1].EncryptedPassword, sizeof(stSnmpParam.Authentication[1].EncryptedPassword), out.c_str())
                            }
                            else
                            {
                                Transfer = "< " + (ndencEnPwd.ObjName() + " is invalid! >,");
                                rep.AddInValidMember(Transfer);
                            }
                        }
                    }
                } while (0);
            }

            /////port conflict/////
            std::vector<RS_U32> vu32Port;
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_HTTPS, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_RTSP, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_ONVIF, &vu32Port);
            GetConflictPort(&stSnmpParam, IpcSysJsonPara::TYPE_NETWORK_SNMP, &vu32Port);

            if (CheckPortConflict(vu32Port))
            {
                pCMainThread()->m_IPChangeFlag = 0;
                return rep.SetRespond(0, "network_port_conflict!", "network_port_conflict");
            }
            /////port conflict/////

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_SNMP, stSnmpParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_SNMP, &stSnmpParamBp, &stSnmpParam);
        }

        return rep.SetRespond(1);
    }

    void action_rangeSnmpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Snmp);
    }

    void action_getSnmpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Snmp);
    }

    void action_setSnmpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Snmp);
    }
#endif

#ifdef _SUPPORT_RTMP_
    void action_RtmpConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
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
        ApiNode<bool> ndrtmpswitch("rtmp_enable");
        ApiNode<bool> ndsync_switch_status("sync_switch_status");
        ApiRangeNode<string> ndserveraddress("server_ipaddr", 0, 128 - 1);
        ApiFixedNode<string, 3> ndstreamtype("stream_type", list_of("Mainstream")("Substream"), list_of(0)(1));
		ApiArrayNode ndRTMPChannel("rtmp_channel", 0, MAX_CHN_NUM);
		ApiFixedNode<string, MAX_CHN_NUM> ndRTMPChannelItem("");
		initChannelNode(ndRTMPChannelItem, 0, GetMaxChnNum());
		ApiRangeNode<int> ndRTMPMaxChannel("rtmp_channel_max_select_num", 1, MAX_CHN_NUM); 

        string Transfer;
        int nValue = 0;
        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndrtmpswitch);
            rep.AddMemberRange(ndserveraddress);
            rep.AddMemberRange(ndstreamtype);
            rep.AddMemberRange(ndsync_switch_status);
		
            if (GetMaxChnNum() > 1)
            {
                rep.AddMemberRange(ndRTMPChannel, ndRTMPChannelItem);
                rep.AddMember(ndRTMPMaxChannel, 1);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::Rtmp_t *stRtmp_t = NULL;
            GetStructPtrM(stRtmp_t, IpcSysJsonPara::Rtmp_t, IpcSysJsonPara::TYPE_NETWORK_RTMP);
            rep.AddMember(ndrtmpswitch, stRtmp_t->rtmp_switch);
            Transfer = stRtmp_t->server_address;
            rep.AddMember(ndserveraddress, Transfer);
            rep.AddMember(ndstreamtype, stRtmp_t->stream_type);

            if (GetMaxChnNum() > 1)
            {
                hl::json::Value jvChnArray(hl::json::kArrayType);
                for (int j = 0; j < GetMaxChnNum(); j++)
                {
                    if (CHK_BIT(&stRtmp_t->rtmp_channel, j))
                        rep.AddMember(ndRTMPChannelItem, j, &jvChnArray);
                }
			    rep.AddMember(ndRTMPChannel, ndRTMPChannelItem, jvChnArray);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::Rtmp_t stRtmp_t, stRtmpBp_t;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTMP, stRtmp_t);
            rs_memcpy_s(&stRtmpBp_t, sizeof(stRtmp_t), &stRtmp_t, sizeof(stRtmp_t));

            if (rep.FindMember(ndrtmpswitch, nValue))
            {
                stRtmp_t.rtmp_switch = (RS_U8)nValue;
            }

            if (rep.FindMember(ndserveraddress, Transfer))
            {
                rs_strcpy_s(stRtmp_t.server_address, sizeof(stRtmp_t.server_address), Transfer.c_str());
            }

            if (rep.FindMember(ndstreamtype, nValue))
            {
                stRtmp_t.stream_type = (RS_U8)nValue;
            }

            if (GetMaxChnNum() > 1)
            {
                std::list<int> lstRTMPChannel;
                if (rep.FindMember(ndRTMPChannel, ndRTMPChannelItem, lstRTMPChannel))
                {
                    stRtmp_t.rtmp_channel = 0;
                    for (BOOST_AUTO(ptr, lstRTMPChannel.begin()); ptr != lstRTMPChannel.end(); ptr++)
                    {
                        SET_BIT(&stRtmp_t.rtmp_channel, *ptr);
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTMP, stRtmp_t, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTMP, &stRtmpBp_t, &stRtmp_t);
            httpoptlog::WebEventOptLog optlog(NET_CLT_NETSET, atoi(user_name.c_str()), remoteip, "RTMP");
        }
    }

    void action_rangeRtmpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_RTMP);
    }

    void action_getRtmpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_RTMP);
    }

    void action_setRtmpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_RTMP);
    }
#endif

    void action_AnalogChannelConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

    void action_rangeAnalogChannelConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_getAnalogChannelConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_setAnalogChannelConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_IPChannelConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

    void action_rangeIPChannelConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_getIPChannelConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_setIPChannelConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_RemoteDev(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

    void action_rangeRemoteDev(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_searchRemoteDev(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_setRemoteDev(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_protocolManage(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

    void action_rangeProtocolManage(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_getProtocolManage(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_setProtocolManage(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

#ifdef __RS_DOME__
    void action_PTZConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_PTZ))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);

        ApiFixedNode<string, 2> ndSignalType("signal_type");
        ApiFixedNode<string, 5> ndProtocol("protocol");
#ifndef NO_PELCOP_PELCOD
        ndProtocol.AddValue("Pelco-D", 0);
        ndProtocol.AddValue("Pelco-P", 1);
#endif
        ApiFixedNode<string, 4> ndBaudrate("baudrate", list_of("1200")("2400")("4800")("9600"), false, 0);
        ApiFixedNode<string, 4> ndDataBit("databit", list_of("8")("7")("6")("5"), false, 0);
        ApiFixedNode<string, 2> ndStopBit("stopbit", list_of("1")("2"), false, 0);
        ApiFixedNode<string, 5> ndParity("parity", list_of("None")("Odd")("Even")("Mark")("Space"), false, 0);
        ApiRangeNode<int> ndAddress("address", 1, 255);
        ApiArrayNode ndPtzDisable("ptz_disable", 0, 6);
        ApiFixedNode<string, 6> ndDisableOptionItem("", list_of("protocol")("baudrate")("databit")("stopbit")("parity")("address"), list_of(0)(1)(2)(3)(4)(5));
        hl::json::Value arrDisableOption(hl::json::kArrayType);

#ifdef __RS_DOME__
        ApiFixedNode<string, 3> ndFocusMode("focus_mode", list_of("Auto")("Semi-auto")("Manual"), false, 0);
        ApiFixedNode<string, 5> ndZoomStatus("zoom_status", list_of("2s")("5s")("10s")("Always Open")("Always Close"), false, 0);
        ApiFixedNode<string, 5> ndPTStatus("pan_tilt_status", list_of("2s")("5s")("10s")("Always Open")("Always Close"), false, 0);
        ApiFixedNode<string, 5> ndPresetStatus("preset_status", list_of("2s")("5s")("10s")("Always Open")("Always Close"), false, 0);
        ApiFixedNode<string, 8> ndMinFocusDistance("min_focus_distance", list_of("50cm")("1m")("1.5m")("3m")("6m")("10m")("20m")("Auto"), false, 0);
#endif
        if (type == ACTION_RANGE)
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

            hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[0], pChannelInfo);
            rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

            if (pIpcJParmManage().getFuncSwitch()->Box485Enable)
            {
                rep.AddItemsMemberRange(ndProtocol, &channelItem);
                rep.AddItemsMemberRange(ndBaudrate, &channelItem);
                rep.AddItemsMemberRange(ndDataBit, &channelItem);
                rep.AddItemsMemberRange(ndStopBit, &channelItem);
                rep.AddItemsMemberRange(ndParity, &channelItem);
                ndAddress.SetDefaultValue(254);
                rep.AddItemsMemberRange(ndAddress, &channelItem, "", "", AutoReply::MODE_R, true, true);
            }
#ifdef __RS_DOME__
            if (pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
            {
                rep.AddItemsMemberRange(ndFocusMode, &channelItem);
            }

            if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
            {
                rep.AddItemsMemberRange(ndZoomStatus, &channelItem);
                rep.AddItemsMemberRange(ndPTStatus, &channelItem);
                rep.AddItemsMemberRange(ndPresetStatus, &channelItem);
                rep.AddItemsMemberRange(ndMinFocusDistance, &channelItem);
            }
#endif
            rep.AddItemsMemberRange(ndPtzDisable, &channelItem);
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::Ptz_Set_t *pstPtzSet = NULL;
            GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);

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
            if (pIpcJParmManage().getFuncSwitch()->Box485Enable)
            {
                rep.AddMember(ndProtocol, pstPtzSet->UnitPtz[0].Protocol, &objChannel);
                rep.AddMember(ndBaudrate, pstPtzSet->UnitPtz[0].Baudrate, &objChannel);
                rep.AddMember(ndDataBit, pstPtzSet->UnitPtz[0].DataBit, &objChannel);
                rep.AddMember(ndStopBit, pstPtzSet->UnitPtz[0].StopBit, &objChannel);
                rep.AddMember(ndParity, pstPtzSet->UnitPtz[0].Check, &objChannel);
                rep.AddMember(ndAddress, pstPtzSet->UnitPtz[0].Number, &objChannel);

                rep.AddMember(ndDisableOptionItem, 0, &arrDisableOption);
                rep.AddMember(ndDisableOptionItem, 1, &arrDisableOption);
                rep.AddMember(ndDisableOptionItem, 2, &arrDisableOption);
                rep.AddMember(ndDisableOptionItem, 3, &arrDisableOption);
                rep.AddMember(ndDisableOptionItem, 4, &arrDisableOption);
                rep.AddMember(ndDisableOptionItem, 5, &arrDisableOption);

                rep.AddMember(ndPtzDisable, arrDisableOption, &objChannel);
            }

#ifdef __RS_DOME__
            if (pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
            {
                rep.AddMember(ndFocusMode, pstPtzSet->UnitPtzFocus[0].FocusMode, &objChannel);
            }

            if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
            {
                rep.AddMember(ndZoomStatus, pstPtzSet->ZoomStatus, &objChannel);
                rep.AddMember(ndPTStatus, pstPtzSet->PanTiltStatus, &objChannel);
                rep.AddMember(ndPresetStatus, pstPtzSet->PresetStatus, &objChannel);
                rep.AddMember(ndMinFocusDistance, pstPtzSet->MinFocusDistance, &objChannel);
            }
#endif

            rep.AddMember(vcNdChannel[0], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {
            bool bFind = false;
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);

            if (bFind && objChannelInfo.IsObject())
            {
                IpcSysJsonPara::Ptz_Set_t stPtzSet;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, stPtzSet);

                int nValue = 0;
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);

                if (rep.FindMember(ndProtocol, nValue, &objChannel))
                    stPtzSet.UnitPtz[0].Protocol = nValue;
                if (rep.FindMember(ndBaudrate, nValue, &objChannel))
                    stPtzSet.UnitPtz[0].Baudrate = nValue;
                if (rep.FindMember(ndDataBit, nValue, &objChannel))
                    stPtzSet.UnitPtz[0].DataBit = nValue;
                if (rep.FindMember(ndStopBit, nValue, &objChannel))
                    stPtzSet.UnitPtz[0].StopBit = nValue;
                if (rep.FindMember(ndParity, nValue, &objChannel))
                    stPtzSet.UnitPtz[0].Check = nValue;
#ifdef _SUPPORT_RS_FOCUS_
                if (pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
                {
                    if (rep.FindMember(ndFocusMode, nValue, &objChannel))
                    {
                        stPtzSet.UnitPtzFocus[0].FocusMode = nValue;
                        int FocusMode = stPtzSet.UnitPtzFocus[0].FocusMode;
                        MainThread::Instance()->SetFocusMode(FocusMode);
                    }
                }

                if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                {
                    if (rep.FindMember(ndZoomStatus, nValue, &objChannel))
                    {
                        stPtzSet.ZoomStatus = nValue;
                    }

                    if (rep.FindMember(ndPTStatus, nValue, &objChannel))
                    {
                        stPtzSet.PanTiltStatus = nValue;
                    }

                    if (rep.FindMember(ndPresetStatus, nValue, &objChannel))
                    {
                        stPtzSet.PresetStatus = nValue;
                    }

                    if (rep.FindMember(ndMinFocusDistance, nValue, &objChannel))
                    {
                        stPtzSet.MinFocusDistance = nValue;
                    }
                    DomeRsHttpApiInfo_T ptzCrl = {0};
                    ptzCrl.SpeedOrIndex = 60;
                    if (stPtzSet.MinFocusDistance == 0)
                    {
                        ptzCrl.SpeedOrIndex = 5;
                    }
                    else if (stPtzSet.MinFocusDistance == 1)
                    {
                        ptzCrl.SpeedOrIndex = 10;
                    }
                    else if (stPtzSet.MinFocusDistance == 2)
                    {
                        ptzCrl.SpeedOrIndex = 15;
                    }
                    else if (stPtzSet.MinFocusDistance == 3)
                    {
                        ptzCrl.SpeedOrIndex = 30;
                    }
                    else if (stPtzSet.MinFocusDistance == 4)
                    {
                        ptzCrl.SpeedOrIndex = 60;
                    }
                    else if (stPtzSet.MinFocusDistance == 5)
                    {
                        ptzCrl.SpeedOrIndex = 100;
                    }
                    else if (stPtzSet.MinFocusDistance == 6)
                    {
                        ptzCrl.SpeedOrIndex = 200;
                    }
                    else if (stPtzSet.MinFocusDistance == 7)
                    {
                        ptzCrl.SpeedOrIndex = 5;
                    }
                    CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_CTRLENS_MINFOCUS_DISTANCE, &ptzCrl);
                }
#endif

                if (rep.HasInValidMember())
                {
                    return rep.SetRespond(0, "The request data error!");
                }

                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, stPtzSet, true);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangePTZConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_PtzConfig);
    }

    void action_getPTZConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_PtzConfig);
    }

    void action_setPTZConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_PtzConfig);
    }

    void action_PtzFuncSchedule(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_PTZ))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        int nValue = 0;
        ApiObjectNode ndChannelInfo("channel_info");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);

        ApiNode<bool> ndScheduleTasksEnable("schedule_tasks_enable");
        ApiRangeNode<int> ndTasksRecoveryTimes("tasks_recovery_times", 5, 720);

        ApiArrayNode ndCategory("schedule", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 10> ndTimeItem("", list_of(0)(1)(2)(3)(4)(5)(6)(7)(8)(9), false, 0);

        ApiFixedNode<string, 5> ndType("schedule_type"); 
        ndType.AddValue("Close", 1);
        ndType.AddValue("Line Scan", 2);
        ndType.AddValue("Tour", 3);
        ndType.AddValue("Pattern Scan", 4);
        ndType.AddValue("Preset", 5);

        ApiRangeNode<int> ndTypeNum("schedule_type_num", 0, 8);
        ApiRangeNode<int> ndBeltTimesUse("belt_times_use", 0, 100); 

        if (type == ACTION_RANGE)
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

            hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[0], pChannelInfo);

            rep.AddItemsMemberRange(ndScheduleTasksEnable, &channelItem);
            rep.AddItemsMemberRange(ndBeltTimesUse, &channelItem);

            hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &channelItem);
            hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
            rep.AddMemberRange(ndType, &categoryItem);

            hl::json::Value &tasksNum = rep.AddMemberRange(ndTypeNum, &categoryItem);
            for (RS_S32 tasksName = 0; tasksName != 5; ++tasksName)
            {
                hl::json::Value tasksNumArray(rapidjson::kArrayType);
                if (tasksName == 0 || tasksName == 1)
                {
                    tasksNumArray.PushBack(0, rep.GetDoc().GetAllocator());
                }
                if (tasksName == 2 || tasksName == 3)
                {
                    for (int i = 1; i <= 4; ++i)
                    {
                        tasksNumArray.PushBack(i, rep.GetDoc().GetAllocator());
                    }
                }
                if (tasksName == 4)
                {
                    for (int i = 1; i <= 8; ++i)
                    {
                        tasksNumArray.PushBack(i, rep.GetDoc().GetAllocator());
                    }
                }
                rep.AddMemberValueRange(ndTypeNum, tasksNumArray, &tasksNum); 
            }

            hl::json::Value &week = rep.AddMemberRange(ndWeek, &categoryItem);
            hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
            rep.AddMemberRange(ndDay, &weekItem);
            hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
            rep.AddItemsMemberRange(ndTimeItem, &time);
            ndTasksRecoveryTimes.SetDefaultValue(5);
            rep.AddItemsMemberRange(ndTasksRecoveryTimes, &channelItem, "", "", AutoReply::MODE_R, true, true);
        }
        else if (type == ACTION_GET)
        {
            bool bFind = false;
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));

            const IpcSysJsonPara::PtzScheduleSet_t *pPtzSchedule = NULL;
            GetStructPtrM(pPtzSchedule, IpcSysJsonPara::PtzScheduleSet_t, IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);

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
            rep.AddMember(ndScheduleTasksEnable, pPtzSchedule->CruiseSwhich, &objChannel);

            RS_U32 beltTimesUsePercent = CIntfDomeManage::Instance()->TakeBeltTimesUsePercent();
            rep.AddMember(ndBeltTimesUse, beltTimesUsePercent, &objChannel);

            
            RS_U8 u8PtzCloseScheduleValue[8][48] = {0};
            RS_U8 u8PtzLineScanScheduleValue[8][48] = {0};
            RS_U8 u8PtzTourScheduleValue[8][48] = {0};
            RS_U8 u8PtzPatternScanScheduleValue[8][48] = {0};
            RS_U8 u8PtzPresetScheduleValue[8][48] = {0};

            
            for (int n = 0; n < 5; n++)
            {
                for (int i = 0; i != 7; i++)
                {
                    for (int j = 0; j < 48; j++)
                    {
                        if (n == 0)
                        {
                            if (pPtzSchedule->PtzScheduleTasks[i][j].PtzScheduledTasksName == 1)
                            {
                                u8PtzCloseScheduleValue[i][j] = pPtzSchedule->PtzScheduleTasks[i][j].PtzScheduledTasksNum;
                            }
                            else
                            {
                                u8PtzCloseScheduleValue[i][j] = 0;
                            }
                        }
                        if (n == 1)
                        {
                            if (pPtzSchedule->PtzScheduleTasks[i][j].PtzScheduledTasksName == 2)
                            {
                                u8PtzLineScanScheduleValue[i][j] = pPtzSchedule->PtzScheduleTasks[i][j].PtzScheduledTasksNum;
                            }
                            else
                            {
                                u8PtzLineScanScheduleValue[i][j] = 0;
                            }
                        }
                        if (n == 2)
                        {
                            if (pPtzSchedule->PtzScheduleTasks[i][j].PtzScheduledTasksName == 3)
                            {
                                u8PtzTourScheduleValue[i][j] = pPtzSchedule->PtzScheduleTasks[i][j].PtzScheduledTasksNum;
                            }
                            else
                            {
                                u8PtzTourScheduleValue[i][j] = 0;
                            }
                        }
                        if (n == 3)
                        {
                            if (pPtzSchedule->PtzScheduleTasks[i][j].PtzScheduledTasksName == 4)
                            {
                                u8PtzPatternScanScheduleValue[i][j] = pPtzSchedule->PtzScheduleTasks[i][j].PtzScheduledTasksNum;
                            }
                            else
                            {
                                u8PtzPatternScanScheduleValue[i][j] = 0;
                            }
                        }
                        if (n == 4)
                        {
                            if (pPtzSchedule->PtzScheduleTasks[i][j].PtzScheduledTasksName == 5)
                            {
                                u8PtzPresetScheduleValue[i][j] = pPtzSchedule->PtzScheduleTasks[i][j].PtzScheduledTasksNum;
                            }
                            else
                            {
                                u8PtzPresetScheduleValue[i][j] = 0;
                            }
                        }
                    }
                }
            }

            

            hl::json::Value arrMode(hl::json::kArrayType);
            for (int n = 0; n != ndType.GetUseCount(); n++)
            {
                int as32Type;
                hl::json::Value objMode(hl::json::kObjectType);
                if (ndType.GetSrcValueByIndex(n, as32Type))
                {
                    hl::json::Value arrDay(hl::json::kArrayType);
                    for (int i = 0; i != 7; i++)
                    {
                        hl::json::Value objDay(hl::json::kObjectType);
                        rep.AddMember(ndDay, i, &objDay);
                        hl::json::Value arrTimeData(hl::json::kArrayType);
                        for (int j = 0; j < 48; j++)
                        {
                            switch (as32Type)
                            {
                            case 1:
                                rep.AddMember(ndTimeItem, u8PtzCloseScheduleValue[i][j], &arrTimeData);
                                break;
                            case 2:
                                rep.AddMember(ndTimeItem, u8PtzLineScanScheduleValue[i][j], &arrTimeData);
                                break;
                            case 3:
                                rep.AddMember(ndTimeItem, u8PtzTourScheduleValue[i][j], &arrTimeData);
                                break;
                            case 4:
                                rep.AddMember(ndTimeItem, u8PtzPatternScanScheduleValue[i][j], &arrTimeData);
                                break;
                            case 5:
                                rep.AddMember(ndTimeItem, u8PtzPresetScheduleValue[i][j], &arrTimeData);
                                break;
                            default:
                                rep.AddMember(ndTimeItem, 0, &arrTimeData);
                                break;
                            }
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
            rep.AddMember(ndTasksRecoveryTimes, pPtzSchedule->Recovertime, &objChannel);
            rep.AddMember(vcNdChannel[0], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {

            bool bFind = false;
            IpcSysJsonPara::PtzScheduleSet_t stPTZScheduleParam[MAX_CHN_NUM], stPTZScheduleParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, stPTZScheduleParam);
            rs_memcpy_s(stPTZScheduleParamBp, sizeof(stPTZScheduleParam), stPTZScheduleParam, sizeof(stPTZScheduleParam));
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);

            
            RS_U8 u8PtzCloseScheduleValue[8][48] = {0};
            RS_U8 u8PtzLineScanScheduleValue[8][48] = {0};
            RS_U8 u8PtzTourScheduleValue[8][48] = {0};
            RS_U8 u8PtzPatternScanScheduleValue[8][48] = {0};
            RS_U8 u8PtzPresetScheduleValue[8][48] = {0};

            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);

                if (bFind && objChannel.IsObject())
                {
                    const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);
                    if (rep.FindMember(ndScheduleTasksEnable, nValue, &objChannel))
                    {
                        stPTZScheduleParam[0].CruiseSwhich = nValue;
                        if (CIntfDomeManage::Instance()->IsBeltTimesCanUse())
                        {
                            stPTZScheduleParam[0].CruiseSwhich = false;
                        }
                    }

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
                                            switch (as32Type)
                                            {
                                            case 1:
                                                u8PtzCloseScheduleValue[as32DayIndex][as32TimeIndex] = *ptr;
                                                break;
                                            case 2:
                                                u8PtzLineScanScheduleValue[as32DayIndex][as32TimeIndex] = *ptr;
                                                break;
                                            case 3:
                                                u8PtzTourScheduleValue[as32DayIndex][as32TimeIndex] = *ptr;
                                                break;
                                            case 4:
                                                u8PtzPatternScanScheduleValue[as32DayIndex][as32TimeIndex] = *ptr;
                                                break;
                                            case 5:
                                                u8PtzPresetScheduleValue[as32DayIndex][as32TimeIndex] = *ptr;
                                                break;
                                            default:
                                                break;
                                            }

                                            ++as32TimeIndex;
                                        }
                                    }
                                }
                            }
                        }
                    }

                    

                    for (int i = 0; i != 7; i++)
                    {
                        for (int j = 0; j < 48; j++)
                        {
                            if (u8PtzCloseScheduleValue[i][j] >= 1)
                            {
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksName = 1;
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksNum = u8PtzCloseScheduleValue[i][j];
                            }

                            if (u8PtzLineScanScheduleValue[i][j] >= 1)
                            {
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksName = 2;
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksNum = u8PtzLineScanScheduleValue[i][j];
                            }
                            if (u8PtzTourScheduleValue[i][j] >= 1)
                            {
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksName = 3;
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksNum = u8PtzTourScheduleValue[i][j];
                            }
                            if (u8PtzPatternScanScheduleValue[i][j] >= 1)
                            {
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksName = 4;
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksNum = u8PtzPatternScanScheduleValue[i][j];
                            }
                            if (u8PtzPresetScheduleValue[i][j] >= 1)
                            {
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksName = 5;
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksNum = u8PtzPresetScheduleValue[i][j];
                            }
                            
                            if (u8PtzCloseScheduleValue[i][j] == 0 && u8PtzLineScanScheduleValue[i][j] == 0 && u8PtzTourScheduleValue[i][j] == 0 && u8PtzPatternScanScheduleValue[i][j] == 0 && u8PtzPresetScheduleValue[i][j] == 0)
                            {
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksName = 0;
                                stPTZScheduleParam[0].PtzScheduleTasks[i][j].PtzScheduledTasksNum = 0;
                            }
                        }
                    }

                    if (rep.FindMember(ndTasksRecoveryTimes, nValue, &objChannel))
                    {
                        stPTZScheduleParam[0].Recovertime = nValue;
                    }
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, stPTZScheduleParam, true);

                    
                    if(stPTZScheduleParamBp[0].CruiseSwhich == false && stPTZScheduleParam[0].CruiseSwhich == true)
                    {
                        CIntfDomeManage::Instance()->SetScheduledTasksInterruptFlag(0); 
                    }
                }
            }
        }

        return rep.SetRespond(1);
    }
    void action_rangePtzFuncSchedule(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_PtzFuncSchedule);
    }

    void action_getPtzFuncSchedule(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_PtzFuncSchedule);
    }

    void action_setPtzFuncSchedule(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_PtzFuncSchedule);
    }
#endif

    void action_PTZLinkageConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

    void action_rangePTZLinkageConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_getPTZLinkageConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_setPTZLinkageConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_exceptionConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

    void action_rangeExceptionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_getExceptionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_setExceptionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_diskConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type || ACTION_TEST == type) && !(UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param)))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiArrayNode ndDisk("disk_info", 0, 17);
        ApiObjectNode ndDiskItem("");
        ApiRangeNode<int> ndID("id", 1, 9);
        ApiFixedNode<string, 7> ndDeviceType("device_type", list_of("None")("Normal")("Esata")("Sd")("Usb")("Network")("Raid"), list_of(0)(1)(2)(3)(4)(5)(6));
        ApiFixedNode<string, 17> ndStatus("status", list_of("NoHdd")("Unformat")("Normal")("Full")("ReadOnly")("HddError")("Connecting")("Offline")("Occupied")("Oversized")("Broken")("Degrade")("Rebuilding")("Backup")("RaidHdd")("Repair")("Formatting"), list_of(0)(1)(2)(3)(4)(5)(6)(7)(8)(9)(10)(11)(12)(13)(14)(15)(16));

        ApiRangeNode<int> ndTotalSize("total_size", 0, 2147483647);
        ApiRangeNode<int> ndFreeSize("free_size", 0, 2147483647);
        ApiRangeNode<int> ndTotalTime("total_time", 0, 2147483647);
        ApiRangeNode<int> ndFreeTime("free_time", 0, 2147483647);
        ApiNode<bool> ndSupportFormat("support_format"); 
        ApiNode<bool> ndFormatEnable("format_enable");
        ApiNode<bool> ndDeleteEnable("delete_enable");
        ApiFixedNode<string, 3> ndDiskType("disk_type", list_of("ReadAndWriteDisk") /*("RedundantDisk")("ReadOnlyDisk")*/, list_of(0) /*(1)(2)*/);
        ApiFixedNode<string, 2> ndOverWrite("over_write", list_of("Off")("Auto"), list_of(0)(1));            // IPC
        ApiFixedNode<string, 3> ndHddFormatType("hdd_format_type", list_of("AllHddData"), list_of(DFT_All)); // enum DiskFormatType

        ApiObjectNode ndNasItem("");
        ApiArrayNode ndNas("nas_info", 0, 8);
        ApiRangeNode<int> ndNasMaxCount("NasMaxCount", 1, 8);
        ApiRangeNode<int> ndNasEnable("Enable", 0, 1);
        ApiRangeNode<int> ndNasIndex("Index", 0, 7);
        ApiFixedNode<string, 2> ndNasType("Type", list_of("NFS")("SMB/CIFS"), list_of(0)(1));
        ApiRangeNode<string> ndNasUsername("Username", 1, 63);
        ApiRangeNode<string> ndNasPassword("Password", 1, 63);
        ApiNode<bool> ndNasPasswordEmpty("password_empty");
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<string> ndNasIp("Ip", 1, 15);
        ApiRangeNode<string> ndNasDir("Dir", 1, 95);
        ApiRangeNode<int> ndNasSize("Size", 4, MAX_NASMOUNT_GB);
        ApiRangeNode<int> ndNasTotalSize("TotalSize", 1, MAX_NASMOUNT_GB);
        ApiRangeNode<string> ndSerialNo("serial_no", 1, 20);
        ApiRangeNode<int> ndDefaultTimeout("default_timeout", 1, 120000); 
		ApiRangeNode<int> ndColNo("col_no", 1, 9);
		
        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            hl::json::Value &diskObj = rep.AddMemberRange(ndDisk);

            hl::json::Value objItem(rapidjson::kObjectType);
            rep.AddMemberRange(ndID, &objItem);
            rep.AddMemberRange(ndDeviceType, &objItem);
            rep.AddMemberRange(ndStatus, &objItem);
            rep.AddMemberRange(ndTotalSize, &objItem, "", "MB");
            rep.AddMemberRange(ndFreeSize, &objItem, "", "MB");
            rep.AddMemberRange(ndTotalTime, &objItem, "", "second");
            rep.AddMemberRange(ndFreeTime, &objItem, "", "second");
            rep.AddMemberRange(ndFormatEnable, &objItem);
            rep.AddMemberRange(ndDeleteEnable, &objItem);
#ifdef _SUPPORT_NETHDD_
            rep.AddMemberRange(ndDiskType, &objItem);
#endif
            rep.AddMemberRange(ndSerialNo, &objItem);
			rep.AddMemberRange(ndColNo, &objItem);
			
            if (pIpcJParmManage().getFuncSwitch()->NasEnable)
            {
                hl::json::Value &nasObj = rep.AddMemberRange(ndNas, &objItem);
                hl::json::Value nasobjItem(rapidjson::kObjectType);
                rep.AddMemberRange(ndNasEnable, &nasobjItem);
                rep.AddMemberRange(ndNasIndex, &nasobjItem);
                rep.AddMemberRange(ndNasType, &nasobjItem);
                rep.AddMemberRange(ndNasUsername, &nasobjItem);
                rep.AddMemberRange(ndNasPassword, &nasobjItem);
                rep.AddMemberRange(ndNasPasswordEmpty, &nasobjItem);
                rep.AddMemberRange(ndNasIp, &nasobjItem);
                rep.AddMemberRange(ndNasDir, &nasobjItem);
                ApiRangeNode<int> ndNasSizeRng("Size", 4, MAX_NASMOUNT_GB);
                rep.AddMemberRange(ndNasSizeRng, &nasobjItem, "", "GB");
                rep.AddMemberRange(ndNasTotalSize, &nasobjItem, "", "GB");

                rep.AddItemsMemberRange(nasobjItem, &nasObj);
            }
            rep.AddItemsMemberRange(objItem, &diskObj);
            rep.AddMemberRange(ndSupportFormat);
            rep.AddMemberRange(ndOverWrite);
            rep.AddMemberRange(ndHddFormatType);
            if (pIpcJParmManage().getFuncSwitch()->NasEnable)
            {
                rep.AddMemberRange(ndNasMaxCount);
            }
            rep.AddMember(ndDefaultTimeout, 60000);
        }
        else if (type == ACTION_GET)
        {
            HDD_STATE_E enState = HDDS_NONE;
            RS_S32 active = 0;
            RS_U64 u64TotalSize = 0, u64TotalTime = 0, u64FreeSpace = 0, u64FreeTime = 0;
            const IpcSysJsonPara::StorageDevParam_t *pstStorageDev = NULL;
            GetStructPtrM(pstStorageDev, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);
            const IpcSysJsonPara::NASDeviceInfo_t *pstNASDev = NULL;
            GetStructPtrM(pstNASDev, IpcSysJsonPara::NASDeviceInfo_t, IpcSysJsonPara::TYPE_NAS_DEVICE);

            string Transfer;
            hl::json::Value arrDisks(hl::json::kArrayType);
            for (int i = 0; i < CHddManage::Instance()->GetMaxHddNum(); i++)
            {
                if (NULL != CHddManage::Instance())
                {
                    CHddManage::Instance()->GetHddStateInfo(i, &enState, &u64TotalSize, &u64TotalTime, &u64FreeSpace, &u64FreeTime, &active);
                }

                if (i < MAX_HDD_NUM && enState == HDDS_NONE) 
                {
                    continue;
                }

                hl::json::Value objDisk(hl::json::kObjectType);
                rep.AddMember(ndID, i + 1, &objDisk);
				rep.AddMember(ndColNo, i + 1, &objDisk);

                if (NULL == CFileManage::Instance() || NULL == CRecordManage::Instance())
                {
                    rep.AddMember(ndStatus, 15, &objDisk);
                }
                 
                else if (enState == HDDS_DBUPGRADE)
                {
                    rep.AddMember(ndStatus, 1, &objDisk);
                }
                else
                {
                    if (i >= MAX_HDD_NUM && enState == HDDS_NONE)
                    {
                        enState = HDDS_OFFLINE;
                    }
                    rep.AddMember(ndStatus, enState, &objDisk);
                }

                rep.AddMember(ndTotalSize, u64TotalSize >> 20, &objDisk);
                rep.AddMember(ndFreeSize, u64FreeSpace >> 20, &objDisk);
                rep.AddMember(ndTotalTime, u64TotalTime, &objDisk);
                rep.AddMember(ndFreeTime, u64FreeTime, &objDisk);
                rep.AddMember(ndHddFormatType, DFT_All);
#ifdef _SUPPORT_NETHDD_
                rep.AddMember(ndDiskType, 0, &objDisk);
#endif
                if(enState != HDDS_OFFLINE)
                	rep.AddMember(ndFormatEnable, 1, &objDisk);
				else
					rep.AddMember(ndFormatEnable, 0, &objDisk);
				
                rep.AddMember(ndDeleteEnable, 1, &objDisk);

                if (i >= MAX_HDD_NUM)
                {
                    rep.AddMember(ndDeviceType, 5, &objDisk);
                    const IpcSysJsonPara::NetworkHddInfo_t &netHddParm = pstNASDev->NetHddInfo[i - MAX_HDD_NUM];

                    if (!netHddParm.Enable)
                    {
                        continue;
                    }

                    RS_S8 addr[32] = {0};
                    rs_sprintf_s(addr, sizeof(addr), "%d.%d.%d.%d", netHddParm.MountIP[0], netHddParm.MountIP[1],
                                 netHddParm.MountIP[2], netHddParm.MountIP[3]);
                    hl::json::Value hddParam(hl::json::kObjectType);
                    rep.AddMember(ndNasIndex, i, &hddParam);
                    rep.AddMember(ndNasEnable, netHddParm.Enable, &hddParam);
                    rep.AddMember(ndNasType, netHddParm.MountType, &hddParam);
                    Transfer = netHddParm.UserName;
                    rep.AddMember(ndNasUsername, Transfer, &hddParam);
                    if (0 != strlen(netHddParm.Password))
                    {
                        rep.AddMember(ndNasPasswordEmpty, false, &hddParam);
                    }
                    else
                    {
                        rep.AddMember(ndNasPasswordEmpty, true, &hddParam);
                    }
                    Transfer = addr;
                    rep.AddMember(ndNasIp, Transfer, &hddParam);
                    Transfer = netHddParm.MountDir;
                    rep.AddMember(ndNasDir, Transfer, &hddParam);
                    rep.AddMember(ndNasSize, netHddParm.MountSize, &hddParam);
                    rep.AddMember(ndNasTotalSize, MAX_NASMOUNT_GB, &hddParam);

                    rep.AddMember(ndNas, hddParam, &objDisk);
                    Transfer.clear();
                    Transfer = "NAS";
                    Transfer += to_string(i);
                    rep.AddMember(ndSerialNo, Transfer, &objDisk);
                }
                else
                {
                    Transfer.clear();
                    Transfer = "SD Card";
                    rep.AddMember(ndSerialNo, Transfer, &objDisk);
                    rep.AddMember(ndDeviceType, 3, &objDisk);
                }
                rep.AddMember(ndDiskItem, objDisk, &arrDisks);
            }

            rep.AddMember(ndDisk, ndDiskItem, arrDisks);
            rep.AddMember(ndSupportFormat, 1);
            rep.AddMember(ndOverWrite, pstStorageDev->OverWriteSwitch);
            if (pIpcJParmManage().getFuncSwitch()->NasEnable)
            {
                rep.AddMember(ndNasMaxCount, 1);
            }
        }
        else if (type == ACTION_SET)
        {
			IpcSysJsonPara::NASDeviceInfo_t stDeviceParam, stDeviceParamBp;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stDeviceParam);
			rs_memcpy_s(&stDeviceParamBp, sizeof(IpcSysJsonPara::NASDeviceInfo_t), &stDeviceParam, sizeof(IpcSysJsonPara::NASDeviceInfo_t));

            IpcSysJsonPara::StorageDevParam_t stStorage, stStorageBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STORAGE_DEVICE, stStorage);
            rs_memcpy_s(&stStorageBp, sizeof(IpcSysJsonPara::StorageDevParam_t), &stStorage, sizeof(IpcSysJsonPara::StorageDevParam_t));
            httpoptlog::WebEventOptLog optlog(NET_CLT_DISKSET, atoi(user_name.c_str()), remoteip);

			string Transfer;
			bool bFind = false;
			const hl::json::Value& diskArray = rep.FindMember(ndDisk, bFind);
			if (bFind && diskArray.IsArray())
			{
				int cnt = diskArray.Size();
                RS_U32 u32HddStatus[MAX_REC_HDD_NUM] = {0};
                CHddManage::Instance()->GetHddState((HDD_STATE_E *)u32HddStatus);
				for (int i = 0; i < cnt; i++)
				{
					const hl::json::Value &obj = diskArray[i];
					if (rep.FindMember(ndSerialNo, Transfer, &obj))
					{
						if(Transfer == "SD Card")
							continue;
					}
					
					if (rep.FindMember(ndID, nValue, &obj))
					{
        #ifdef _SUPPORT_NETHDD_
						const hl::json::Value &jvNasInfo = rep.FindMember(ndNas, bFind, &obj);
						if (bFind && jvNasInfo.IsObject())
						{
							RS_S32 iNetHddId = 0;
							rep.FindMember(ndNasIndex, iNetHddId, &jvNasInfo);
							if (iNetHddId < CHddManage::Instance()->GetMaxHddNum())
							{
								iNetHddId--;
								IpcSysJsonPara::NetworkHddInfo_t netHddParam;
								rs_memcpy_s(&netHddParam, sizeof(IpcSysJsonPara::NetworkHddInfo_t), &stDeviceParam.NetHddInfo[iNetHddId], sizeof(IpcSysJsonPara::NetworkHddInfo_t));
								if (netHddParam.Enable)
								{
                                    if (u32HddStatus[nValue - 1] == HDDS_FORMATTING)
                                    {
                                        return rep.SetRespond(0, "HDD formating...");
                                    }
									if (rep.FindMember(ndNasType, nValue, &jvNasInfo))
									{
										netHddParam.MountType = nValue;
									}
							
									if (rep.FindMember(ndNasSize, nValue, &jvNasInfo))
									{
										if (nValue >= 4 && nValue <= 8192)
										{
											netHddParam.MountSize = nValue;
										}
										else
										{
											return rep.SetRespond(0, "The request data error!", "param_error", 400);
										}
									}
									else
									{
										return rep.SetRespond(0, "The request data error!", "param_error", 400);
									}
									Transfer.clear();
									if (rep.FindMember(ndNasUsername, Transfer, &jvNasInfo))
									{
										rs_strncpy_s(netHddParam.UserName, sizeof(netHddParam.UserName), Transfer.c_str(), sizeof(netHddParam.UserName) - 1);
									}
							
									Transfer.clear();
							
									const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind, &jvNasInfo);
									if (bFind && objInfo.IsObject())
									{
										string peer_key;
										if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
											rep.FindMember(ndPeerKey, peer_key, &objInfo))
										{
											string out;
											if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out))
											{
												if (out.empty())
												{
													Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
													rep.AddInValidMember(Transfer);
												}
												else
												{
													rs_strcpy_s(netHddParam.Password, sizeof(netHddParam.Password), out.c_str());
												}
											}
											else
											{
												Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
												rep.AddInValidMember(Transfer);
											}
										}
									}
							
									Transfer.clear();
									if (rep.FindMember(ndNasDir, Transfer, &jvNasInfo))
									{
										rs_strncpy_s(netHddParam.MountDir, sizeof(netHddParam.MountDir), Transfer.c_str(), sizeof(netHddParam.MountDir) - 1);
									}
							
									RS_S8 arcIp[16]{};
									if (rep.FindMember(ndNasIp, arcIp, sizeof(arcIp), &jvNasInfo))
									{
										SGStringList srltStr = SGString(arcIp).split(".");
										for (int i = 0; i < srltStr.size() && i < 4; i++)
										{
											netHddParam.MountIP[i] = (char)(srltStr[i].toUInt());
										}
									}
							
									rs_memcpy_s(&stDeviceParam.NetHddInfo[iNetHddId], sizeof(IpcSysJsonPara::NetworkHddInfo_t), &netHddParam, sizeof(IpcSysJsonPara::NetworkHddInfo_t));
								}
							}
							else
							{
								rep.SetRespond(0, "The request data error!", "param_error", 400);
							}
						}
        #endif
					}
				}
			}


            if (rep.FindMember(ndOverWrite, nValue))
            {
                stStorage.OverWriteSwitch = nValue;
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STORAGE_DEVICE, stStorage, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STORAGE_DEVICE, &stStorageBp, &stStorage);

			if (memcmp(&stDeviceParam, &stDeviceParamBp, sizeof(stDeviceParam)))
	        {
	            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stDeviceParam, true);
	            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NAS_DEVICE, &stDeviceParamBp, &stDeviceParam);
	        }
        }
        else if (type == ACTION_TEST)
        {
#ifdef _SUPPORT_NETHDD_
            RS_S8 arcType[16]{};
            ApiRangeNode<string> ndType("Type", 0, 16);
            if (rep.FindMember(ndType, arcType, sizeof(arcType)))
            {
                if (0 == strncmp(arcType, "NetHdd", strlen("NetHdd")))
                {
                    bool bFind = false;
                    ApiNode<string> ndCtlInfo("Info");
                    const hl::json::Value &jvInfo = rep.FindMember(ndCtlInfo, bFind);
                    if (bFind && jvInfo.IsObject())
                    {
                        IpcSysJsonPara::NASDeviceInfo_t stDeviceParam, stDeviceParamBp;
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stDeviceParam);
                        rs_memcpy_s(&stDeviceParamBp, sizeof(IpcSysJsonPara::NASDeviceInfo_t), &stDeviceParam, sizeof(IpcSysJsonPara::NASDeviceInfo_t));

                        bFind = false;
                        RS_S8 arcMode[16]{};
                        ApiRangeNode<string> ndMode("Mode", 0, 16);
                        if (rep.FindMember(ndMode, arcMode, sizeof(arcMode), &jvInfo))
                        {
                            if (0 == strncmp(arcMode, "Add", strlen("Add")))
                            {
                                RS_BOOL isCanAdd = RS_FALSE;
#ifdef _SUPPORT_NETHDD_
                                isCanAdd = NasManage::Instance()->getNasAddEnable();
#endif
                                if (isCanAdd)
                                {
                                    bool bCanAdd = false;
                                    IpcSysJsonPara::NetworkHddInfo_t netHddParam;
                                    rs_memset_s(&netHddParam, sizeof(IpcSysJsonPara::NetworkHddInfo_t), 0, sizeof(IpcSysJsonPara::NetworkHddInfo_t));

                                    if (rep.FindMember(ndNasType, nValue, &jvInfo))
                                    {
                                        netHddParam.MountType = nValue;
                                    }

                                    if (rep.FindMember(ndNasSize, nValue, &jvInfo))
                                    {

                                        if (nValue >= 4 && nValue <= 8192)
                                        {
                                            netHddParam.MountSize = nValue;
                                        }
                                        else
                                        {
                                            return rep.SetRespond(0, "The request data error!", "param_error", 400);
                                        }
                                    }
                                    else
                                    {
                                        return rep.SetRespond(0, "The request data error!", "param_error", 400); 
                                    }
                                    Transfer.clear();
                                    if (rep.FindMember(ndNasUsername, Transfer, &jvInfo))
                                    {
                                        rs_strncpy_s(netHddParam.UserName, sizeof(netHddParam.UserName), Transfer.c_str(), sizeof(netHddParam.UserName) - 1);
                                    }

                                    Transfer.clear();

                                    const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind, &jvInfo);
                                    if (bFind && objInfo.IsObject())
                                    {
                                        string peer_key;
                                        if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                                            rep.FindMember(ndPeerKey, peer_key, &objInfo))
                                        {
                                            string out;
                                            if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out))
                                            {
                                                if (out.empty())
                                                {
                                                    Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                                                    rep.AddInValidMember(Transfer);
                                                }
                                                else
                                                {
                                                    rs_strcpy_s(netHddParam.Password, sizeof(netHddParam.Password), out.c_str());
                                                }
                                            }
                                            else
                                            {
                                                Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                                                rep.AddInValidMember(Transfer);
                                            }
                                        }
                                    }

                                    Transfer.clear();
                                    if (rep.FindMember(ndNasDir, Transfer, &jvInfo))
                                    {
                                        rs_strncpy_s(netHddParam.MountDir, sizeof(netHddParam.MountDir), Transfer.c_str(), sizeof(netHddParam.MountDir) - 1);
                                    }

                                    char arcIp[16]{};
                                    if (rep.FindMember(ndNasIp, arcIp, sizeof(arcIp), &jvInfo))
                                    {
                                        SGStringList srltStr = SGString(arcIp).split(".");
                                        for (int i = 0; i < srltStr.size() && i < 4; i++)
                                            netHddParam.MountIP[i] = (char)(srltStr[i].toUInt());
                                    }

                                    for (RS_S32 n = 0; n < MAX_NETHDD_NR; n++)
                                    {
                                        if (stDeviceParam.NetHddInfo[n].Enable)
                                        {
                                            continue;
                                        }

                                        bCanAdd = true;
                                        rs_memcpy_s(&stDeviceParam.NetHddInfo[n], sizeof(IpcSysJsonPara::NetworkHddInfo_t), &netHddParam, sizeof(IpcSysJsonPara::NetworkHddInfo_t));
                                        stDeviceParam.NetHddInfo[n].Enable = 1;
                                        break;
                                    }

                                    if (!bCanAdd)
                                    {
                                        DEBUG("Add network disk hard disk failure, the number exceeds the limit!!!\n");
                                    }
                                    else
                                    {
                                        bFind = true;
                                    }
                                }
                                else
                                {
                                    DEBUG("Add network disk hard disk failure, the number exceeds the limit!!!\n");
                                    return rep.SetRespond(0, "the number exceeds the limit!", "operation_failed");
                                }
                            }
                            else if (0 == strncmp(arcMode, "Del", strlen("Del")))
                            {
                                RS_S32 iNetHddId = -1;
                                if (rep.FindMember(ndNasIndex, iNetHddId, &jvInfo))
                                {
                                    iNetHddId--;
                                    if (iNetHddId >= 0 && iNetHddId < MAX_NETHDD_NR)
                                    {
                                        rs_memset_s(&stDeviceParam.NetHddInfo[iNetHddId], sizeof(IpcSysJsonPara::NetworkHddInfo_t), 0, sizeof(IpcSysJsonPara::NetworkHddInfo_t));
                                    }
                                    else
                                    {
                                        return rep.SetRespond(0, "delete Nasindex fail!!!");
                                    }
                                }
                                else
                                {
                                    return rep.SetRespond(0, "delete Nasindex is null!!!");
                                }
                            }
                            else if (0 == strncmp(arcMode, "Edit", strlen("Edit")))
                            {
                                RS_S32 iNetHddId = 0;
                                rep.FindMember(ndNasIndex, iNetHddId, &jvInfo);
                                if (iNetHddId < CHddManage::Instance()->GetMaxHddNum())
                                {
                                    iNetHddId--;
                                    IpcSysJsonPara::NetworkHddInfo_t netHddParam;
                                    rs_memcpy_s(&netHddParam, sizeof(IpcSysJsonPara::NetworkHddInfo_t), &stDeviceParam.NetHddInfo[iNetHddId], sizeof(IpcSysJsonPara::NetworkHddInfo_t));
                                    if (netHddParam.Enable)
                                    {
                                        if (rep.FindMember(ndNasType, nValue, &jvInfo))
                                        {
                                            netHddParam.MountType = nValue;
                                        }

                                        if (rep.FindMember(ndNasSize, nValue, &jvInfo))
                                        {
                                            if (nValue >= 4 && nValue <= 8192)
                                            {
                                                netHddParam.MountSize = nValue;
                                            }
                                            else
                                            {
                                                return rep.SetRespond(0, "The request data error!", "param_error", 400);
                                            }
                                        }
                                        else
                                        {
                                            return rep.SetRespond(0, "The request data error!", "param_error", 400);
                                        }
                                        Transfer.clear();
                                        if (rep.FindMember(ndNasUsername, Transfer, &jvInfo))
                                        {
                                            rs_strncpy_s(netHddParam.UserName, sizeof(netHddParam.UserName), Transfer.c_str(), sizeof(netHddParam.UserName) - 1);
                                        }

                                        Transfer.clear();

                                        const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind, &jvInfo);
                                        if (bFind && objInfo.IsObject())
                                        {
                                            string peer_key;
                                            if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                                                rep.FindMember(ndPeerKey, peer_key, &objInfo))
                                            {
                                                string out;
                                                if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out))
                                                {
                                                    if (out.empty())
                                                    {
                                                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                                                        rep.AddInValidMember(Transfer);
                                                    }
                                                    else
                                                    {
                                                        rs_strcpy_s(netHddParam.Password, sizeof(netHddParam.Password), out.c_str());
                                                    }
                                                }
                                                else
                                                {
                                                    Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                                                    rep.AddInValidMember(Transfer);
                                                }
                                            }
                                        }

                                        Transfer.clear();
                                        if (rep.FindMember(ndNasDir, Transfer, &jvInfo))
                                        {
                                            rs_strncpy_s(netHddParam.MountDir, sizeof(netHddParam.MountDir), Transfer.c_str(), sizeof(netHddParam.MountDir) - 1);
                                        }

                                        RS_S8 arcIp[16]{};
                                        if (rep.FindMember(ndNasIp, arcIp, sizeof(arcIp), &jvInfo))
                                        {
                                            SGStringList srltStr = SGString(arcIp).split(".");
                                            for (int i = 0; i < srltStr.size() && i < 4; i++)
                                            {
                                                netHddParam.MountIP[i] = (char)(srltStr[i].toUInt());
                                            }
                                        }

                                        rs_memcpy_s(&stDeviceParam.NetHddInfo[iNetHddId], sizeof(IpcSysJsonPara::NetworkHddInfo_t), &netHddParam, sizeof(IpcSysJsonPara::NetworkHddInfo_t));
                                    }
                                }
                                else
                                {
                                    rep.SetRespond(0, "The request data error!", "param_error", 400);
                                }
                            }
                            else if (0 == strncmp(arcMode, "Test", strlen("Test")))
                            {
                                IpcSysJsonPara::NetworkHddInfo_t hddParam;
                                rs_memset_s(&hddParam, sizeof(IpcSysJsonPara::NetworkHddInfo_t), 0, sizeof(IpcSysJsonPara::NetworkHddInfo_t));

                                if (rep.FindMember(ndNasEnable, nValue, &jvInfo))
                                {
                                    hddParam.Enable = nValue;
                                }

                                if (rep.FindMember(ndNasType, nValue, &jvInfo))
                                {
                                    hddParam.MountType = nValue;
                                }

                                if (rep.FindMember(ndNasSize, nValue, &jvInfo))
                                {
                                    if (nValue >= 4 && nValue <= 8192)
                                    {
                                        hddParam.MountSize = nValue;
                                    }
                                    else
                                    {
                                        return rep.SetRespond(0, "The request data error!", "param_error", 400);
                                    }
                                }
                                else
                                {
                                    return rep.SetRespond(0, "The request data error!", "param_error", 400);
                                }
                                Transfer.clear();
                                if (rep.FindMember(ndNasUsername, Transfer, &jvInfo))
                                {
                                    rs_strncpy_s(hddParam.UserName, sizeof(hddParam.UserName), Transfer.c_str(), sizeof(hddParam.UserName) - 1);
                                }

                                Transfer.clear();

                                const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind, &jvInfo);
                                if (bFind && objInfo.IsObject())
                                {
                                    string peer_key;
                                    if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                                        rep.FindMember(ndPeerKey, peer_key, &objInfo))
                                    {
                                        string out;
                                        if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out))
                                        {
                                            if (out.empty())
                                            {
                                                Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                                                rep.AddInValidMember(Transfer);
                                            }
                                            else
                                            {
                                                rs_strcpy_s(hddParam.Password, sizeof(hddParam.Password), out.c_str());
                                                DEBUG("\033[1m\033[36;40m<%s>(%d)  hddParam.Password:%s  \033[0m\n", __func__, __LINE__, hddParam.Password);
                                            }
                                        }
                                        else
                                        {
                                            Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                                            rep.AddInValidMember(Transfer);
                                        }
                                    }
                                }

                                Transfer.clear();
                                if (rep.FindMember(ndNasDir, Transfer, &jvInfo))
                                {
                                    rs_strncpy_s(hddParam.MountDir, sizeof(hddParam.MountDir), Transfer.c_str(), sizeof(hddParam.MountDir) - 1);
                                }

                                RS_S8 arcIp[16]{};
                                if (rep.FindMember(ndNasIp, arcIp, sizeof(arcIp), &jvInfo))
                                {
                                    SGStringList srltStr = SGString(arcIp).split(".");
                                    for (RS_S32 i = 0; i < srltStr.size() && i < 4; i++)
                                        hddParam.MountIP[i] = (RS_S8)(srltStr[i].toUInt());
                                }

#ifdef _SUPPORT_NETHDD_
                                if (strlen(arcIp) != 0 && MainThread::Instance()->CheckIPExist(arcIp) == 0)
                                {
                                    if (NasManage::Instance()->NasTest(&hddParam))
                                    {
                                        bFind = true;
                                    }
                                    else
                                    {
                                        return rep.SetRespond(0, "Test Nas fail!!!");
                                    }
                                }
                                else
                                {
                                    return rep.SetRespond(0, "IP does not exist!!!", "connect_error");
                                }
#endif
                            }
                        }

                        if (memcmp(&stDeviceParam, &stDeviceParamBp, sizeof(stDeviceParam)))
                        {
                            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stDeviceParam, true);
                            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NAS_DEVICE, &stDeviceParamBp, &stDeviceParam);
                        }
                    }
                }
            }
#endif
        }
        return rep.SetRespond(1);
    }

    void action_rangeDiskConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DiskManage);
    }

    void action_getDiskConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
		if(info->session_id == PASSTHOUGH_SID)
		{
			postWebEvent(info, handle, ACTION_GET, AST_DiskManage);
		}
		else
		{
        	truepostWebEvent(info, handle, ACTION_GET, AST_DiskManage);
		}
    }

    void action_setDiskConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DiskManage);
    }

    void action_controlDiskConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_TEST, AST_DiskManage);
    }

    static void *InitHddApi(RS_VOID *para)
    {
        if (NULL == CRecordManage::Instance())
        {
            DEBUG("AGENT", "m_pRecordManage error!\n");
            return NULL;
        }

        int tfg = 0;

        tfg = *(int *)&para;
        CHddManage::Instance()->InitHddManage();
        CHddManage::Instance()->SetFormatFlag(RS_FALSE);
        CRecordManage::Instance()->ResetHdd();
        pCMainThread()->StartRecordThread();
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
        if (CloudController::isBlocked())
        {
            CloudController::unblock();
        }
#endif

#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
        if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
        {
            if (AIDBEngine::self() != NULL)
                AIDBEngine::self()->start();
            if (ACSDBEngine::self() != NULL)
                ACSDBEngine::self()->start();
        }
#endif

        if (tfg)
        {
            ApiSessionManage::instanc()->SetHddFmtStatus(4);
        }
        return NULL;
    }

    void *HddFormatAPI(void *para)
    {
        if (para != NULL)
        {
            HDD_FORMAT_PARAM_S *pFormatPara = (HDD_FORMAT_PARAM_S *)para;
            MainThread *pTempMThread = pCMainThread();
            RS_BOOL bformatbitMap = RS_TRUE;
            DEBUG("\033[1;31;40m<%s>(%d) ready to format!!! \033[0m\n", __func__, __LINE__);
            if (NULL != CHddManage::Instance())
            {
                CHddManage::Instance()->FormatHddThreadBody(pFormatPara);
            }
            RS_S32 s32HddId = 0;
            for (s32HddId = 0; s32HddId < MAX_HDD_NUM; s32HddId++)
            {
                if (CHK_BIT(&pFormatPara->HddBitmap, s32HddId))
                {
                    bformatbitMap = pFormatPara->Result[s32HddId] == HFR_OK ? bformatbitMap : RS_FALSE;
                }
            }

#ifdef _SUPPORT_NETHDD_
            for (s32HddId = MAX_HDD_NUM; s32HddId < CHddManage::Instance()->GetMaxHddNum(); s32HddId++)
            {
                if (CHK_BIT(&pFormatPara->HddBitmap, s32HddId))
                {
                    bformatbitMap = pFormatPara->Result[s32HddId] == HFR_OK ? bformatbitMap : RS_FALSE;
                }
            }
#endif

            ApiSessionManage::instanc()->SetHddFmtStatus(2);
            ApiSessionManage::instanc()->SetHddFmtResult(bformatbitMap ? static_cast<RS_U8>(HFR_OK) : static_cast<RS_U8>(HFR_FAILED));

            if (CreateDetachedThread(InitHddApi, (void *)(1)) < 0)
            {
                DEBUG("InitHddApi create thread failed!\n");
            }
            ApiSessionManage::instanc()->SetHddFmtStatus(3);
            CHddManage::Instance()->m_HDDFormatPercent = 90;

            if (pFormatPara)
                delete pFormatPara;
        }
        return NULL;
    }
    void action_diskFormat(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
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

        RS_S8 currentLoginuserPwd[24];
        ApiArrayNode ndHDDFormatId("hdd_id", 1, 9);

        RS_S32 u32MaxHddNum = CHddManage::Instance()->GetMaxHddNum();
        ApiRangeNode<int> ndHDDFormatIdItem("", 1, u32MaxHddNum);
        ApiFixedNode<string, 1> ndHddFormatType("hdd_format_type", list_of("AllHddData"), list_of(DFT_All)); // enum DiskFormatType
        rep.AddMember(ndHddFormatType, DFT_All);
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiObjectNode ndencPwd("base_secondary_authentication");

        bool bFind = false;
        const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);

        if (bFind && objInfo.IsObject())
        {
            string Transfer;
            RS_S32 nValue = -1;
            if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo))
            {
                if (!authentication(rep, nValue, Transfer.c_str(), atoi(user_name.c_str()), remoteip))
                    return;
            }
            else
            {
                return rep.SetRespond(0, "The request data auth error!");
            }
        }
        else
        {
            return rep.SetRespond(0, "The request data auth error!");
        }

        if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE)
        {
            return rep.SetRespond(0, "The Device Not Support Record Playback!");
        }

        if ((NULL != CHddManage::Instance()) && (CHddManage::Instance()->GetFormatFlag() == RS_TRUE))
        {
            return rep.SetRespond(0, "HDD formating...");
        }

        list<int> lstHddFormatId;
        if (rep.FindMember(ndHDDFormatId, ndHDDFormatIdItem, lstHddFormatId) && (NULL != CHddManage::Instance()))
        {

            RS_U32 u32HddBitmap = 0;
            for (auto it = lstHddFormatId.begin(); it != lstHddFormatId.end(); ++it)
            {
                SET_BIT(&u32HddBitmap, (*it) - MAX_HDD_NUM); 
            }

            CHddManage::Instance()->SetFormatFlag(RS_TRUE);
            pCMainThread()->StopRecordThread();
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
            CloudController::block();
#endif

#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
            if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                if (AIDBEngine::self() != NULL)
                    AIDBEngine::self()->stop();
                if (ACSDBEngine::self() != NULL)
                    ACSDBEngine::self()->stop();
            }
#endif

#ifdef _SUPPORT_SDCAPTURE_
			for(int ch = 0;ch < GetMaxChnNum(); ch++)
			{
				SdCapturer::Instance()->cleanPicBuf(ch);
			}
#endif

            CHddManage::Instance()->m_HDDFormatPercent += 3;
            HDD_FORMAT_PARAM_S *pHddFormat = new HDD_FORMAT_PARAM_S;
            rs_memset_s(pHddFormat, sizeof(HDD_FORMAT_PARAM_S), 0, sizeof(HDD_FORMAT_PARAM_S));
            pHddFormat->State = HDD_FORMAT_STATE_FORMATTING;
            pHddFormat->HddBitmap = u32HddBitmap;
            pHddFormat->data = pCMainThread();

            if (CreateDetachedThread(HddFormatAPI, (void *)pHddFormat) < 0)
            {
                DEBUG("HddFormat create thread failed!\n");
            }
            ApiSessionManage::instanc()->SetHddFmtBitmap(u32HddBitmap);
            ApiSessionManage::instanc()->SetHddFmtStatus(1);

            return rep.SetRespond(1);
        }
        else
        {
            return rep.SetRespond(0, "The request data invalid!!");
        }
    }

    void action_callDiskFormat(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DiskFormat);
    }

    void action_getDiskFormatPercent(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        unsigned char hddfmtStatue = 0;
        static unsigned char trys = 0;
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document doc;
        if (info->body.size())
        {
            if (doc.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &doc;
        }

        hddfmtStatue = ApiSessionManage::instanc()->GetHddFmtStatus();
        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        AutoReply rep(*v, handle, user_name, remoteip);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (!UserManage::checkAdminUser(user_name.c_str()))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<string, 2> ndHddFormatState("hdd_format_state", list_of("Formatting")("Ok"), list_of(1)(2));
        ApiArrayNode ndHddFormatInfo("hdd_format_info", 0, MAX_REC_HDD_NUM);
        ApiObjectNode ndHddFormatItem("");
        ApiRangeNode<int> ndHDDFormatId("hdd_id", 1, MAX_REC_HDD_NUM);
        ApiRangeNode<int> ndHddFormatPercent("hdd_format_percent", 0, 100);
        ApiFixedNode<string, 7> ndHddFormatResult("hdd_format_result", list_of("Idle")("Ok")("InvalidParam")("NoExist")("HwError")("Failed")("Oversized"), false, 0);

        if (NULL == CHddManage::Instance() || CHddManage::Instance()->m_HDDFormatPercent == 0 || NULL == CRecordManage::Instance() || NULL == CFileManage::Instance())
        {
            return rep.SetRespond(0, "No hard disk is being formatted!", "operation_failed", 400);
        }

        RS_U32 bitMap = ApiSessionManage::instanc()->GetHddFmtBitmap();
        rep.AddMember(ndHDDFormatId, bitMap);

        switch (hddfmtStatue)
        {
        case 0: 
        {
        }
        break;
        case 1: 
        {
            if (CHddManage::Instance()->m_HDDFormatPercent < 90)
            {
                CHddManage::Instance()->m_HDDFormatPercent += 3;
            }
        }
        break;
        case 2: 
        {
        }
        break;
        case 3: 
        {
            if (CHddManage::Instance()->m_HDDFormatPercent < 95)
            {
                CHddManage::Instance()->m_HDDFormatPercent += 5;
            }
        }
        break;
        case 4: 
        {
            rep.AddMember(ndHddFormatState, 2);
            rep.AddMember(ndHddFormatPercent, 100);

            hl::json::Value arrFormatResult(hl::json::kArrayType);
            hl::json::Value objFormatResult(hl::json::kObjectType);
            {
                rep.AddMember(ndHDDFormatId, bitMap, &objFormatResult);
                rep.AddMember(ndHddFormatResult, ApiSessionManage::instanc()->GetHddFmtResult() + 1, &objFormatResult);
                rep.AddMember(ndHddFormatItem, objFormatResult, &arrFormatResult);
            }
            rep.AddMember(ndHddFormatInfo, ndHddFormatItem, arrFormatResult);

            httpoptlog::StorageOptLog optlog(NET_STLT_FORMAT, atoi(user_name.c_str()), remoteip);
            CHddManage::Instance()->m_HDDFormatPercent = 0;
            ApiSessionManage::instanc()->SetHddFmtStatus(0);
            ApiSessionManage::instanc()->SetHddFmtResult(0);
            trys = 0;
            return rep.SetRespond(1);
        }
        break;
        default:
            break;
        }

        if (trys > 300)
        {
            DEBUG("Hdd formated timeout: trys(%d), HddFmtStatus(%d), HddFmtResult(%d)",
                  trys, ApiSessionManage::instanc()->GetHddFmtStatus(),
                  ApiSessionManage::instanc()->GetHddFmtResult());
            if (CreateDetachedThread(InitHddApi, (void *)(0)) < 0)
            {
                DEBUG("InitHddApi create thread failed!\n");
            }

            ApiSessionManage::instanc()->SetHddFmtStatus(4);
            ApiSessionManage::instanc()->SetHddFmtResult(100);
        }

        rep.AddMember(ndHddFormatState, 1);
        rep.AddMember(ndHddFormatPercent, CHddManage::Instance()->m_HDDFormatPercent);
        trys++;
        // usleep(500000);
        mSleep(500);
        return rep.SetRespond(1);
    }

    void action_diskGroupConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

    void action_rangeDiskGroupConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_getDiskGroupConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_setDiskGroupConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }
#ifdef _SUPPORT_CLOUDSTORAGE_
    void action_cloudConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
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

        ApiNode<bool> ndCloudEnable("cloud_storage");
        ApiFixedNode<string, 2> ndCloudType("cloud_type", list_of("DROPBOX"), false, 0);
        ApiObjectNode ndChannelInfo("channel_info");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<string> ndFolderName("folder_name", 0, 62);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiRangeNode<string> ndUrl("url", 0, 512);
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiFixedNode<string, 3> ndVideoType("video_type", list_of("AVF")("AVI")("MP4"), false, 0);
        ApiFixedNode<string, 8> ndCloudOverWrite("cloud_over_write", list_of("OFF")("Auto")("1Day")("3Days")("7Days")("14Days")("30Days")("90Days"), false, 0);
#endif

        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndCloudEnable);
            rep.AddMemberRange(ndCloudType);
            rep.AddMember(ndMaxChannel, MAX_CHN_NUM);

#ifdef _SUPPORT_VIDEO_UPLOAD_
            rep.AddMemberRange(ndCloudOverWrite);
            rep.AddMemberRange(ndVideoType);
#endif

            for (int ch = 0; ch < MAX_CHN_NUM; ++ch)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetData())
                        pChannelInfo = &retValue;
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndFolderName, &channelItem);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::NewCloudStorage_t *pstNewCloudStorage = NULL;
            GetStructPtrM(pstNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);

            rep.AddMember(ndCloudEnable, pstNewCloudStorage->CloudEnable);
            rep.AddMember(ndCloudType, pstNewCloudStorage->CloudType);

#ifdef _SUPPORT_VIDEO_UPLOAD_
            rep.AddMember(ndCloudOverWrite, pstNewCloudStorage->CloudOverWrite);
            rep.AddMember(ndVideoType, pstNewCloudStorage->VideoBKFormat);
#endif

            for (int ch = 0; ch < MAX_CHN_NUM; ++ch)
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
                Transfer = pstNewCloudStorage->DriveName[ch];
                rep.AddMember(ndFolderName, Transfer, &objChannel);
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::NewCloudStorage_t stCloudStorage, stCloudStorageBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stCloudStorage);
            rs_memcpy_s(&stCloudStorageBp, sizeof(IpcSysJsonPara::NewCloudStorage_t), &stCloudStorage, sizeof(IpcSysJsonPara::NewCloudStorage_t));

            if (rep.FindMember(ndCloudEnable, nValue))
            {
                stCloudStorage.CloudEnable = nValue;
            }

            if (rep.FindMember(ndCloudType, nValue))
            {
                stCloudStorage.CloudType = nValue;
            }

#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (rep.FindMember(ndCloudOverWrite, nValue))
            {
                stCloudStorage.CloudOverWrite = (RS_U8)nValue;
            }

            if (rep.FindMember(ndVideoType, nValue))
            {
                stCloudStorage.VideoBKFormat = (RS_U8)nValue;
            }
#endif
            httpoptlog::WebEventOptLog optlog(NET_CLT_CLOUDSTORAGE, atoi(user_name.c_str()), remoteip);
            bool bFind = false;
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                for (int ch = 0; ch < MAX_CHN_NUM; ++ch)
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        if (rep.FindMember(ndFolderName, Transfer, &objChannel))
                        {
                            rs_memset_s(stCloudStorage.DriveName[ch], sizeof(stCloudStorage.DriveName[ch]), 0, sizeof(stCloudStorage.DriveName[ch]));
                            rs_strcpy_s(stCloudStorage.DriveName[ch], sizeof(stCloudStorage.DriveName[ch]), Transfer.c_str());

                            for (int i = strlen(stCloudStorage.DriveName[ch]) - 1; i > 0; i--)
                            {
                                if (stCloudStorage.DriveName[ch][i] == ' ')
                                {
                                    stCloudStorage.DriveName[ch][i] = '\0';
                                }
                                else
                                {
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

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stCloudStorage, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, &stCloudStorageBp, &stCloudStorage);
        }
        else if (type == ACTION_TEST)
        {
            RS_S8 pMsgInfo[512] = {0};

#ifdef _SUPPORT_CLOUDSTORAGE_
            if (CLOUD_ACTIVE_SUCCESS != CloudController::activateForRemote((char *)pMsgInfo, 500))
            {
                return rep.SetRespond(0, "cloud active failed", "cloud_active_failed");
            }
#endif

            Transfer.clear();
            Transfer = pMsgInfo;
            rep.AddMember(ndUrl, Transfer);
        }

        return rep.SetRespond(1);
    }

    void action_rangeCloudConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_SharedCloudConfig);
    }

    void action_getCloudConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_SharedCloudConfig);
    }

    void action_setCloudConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_SharedCloudConfig);
    }

    void action_activateCloudConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_TEST, AST_SharedCloudConfig);
    }
#endif

    void action_audioConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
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
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiNode<bool> ndAudioEnable("audio_enable");
        ApiFixedNode<string, 8> ndAudioType("audio_type");
        ApiFixedNode<string, 2> ndAudioIn("audio_in", list_of("MicIn")("LineIn"), list_of(0)(1));

        ndAudioType.AddValue("G711A", 0);
        ndAudioType.AddValue("G711U", 1);
#if !defined(__PLATFORM_MTK_SSC339G__) && !defined(__PLATFORM_MTK_SSC379G__) && !defined(__PLATFORM_MTK_SSC369G__) &&  \
    !defined(__PLATFORM_MTK_SSC327DE__) && !defined(__PLATFORM_MTK_SSC335X__) && !defined(__PLATFORM_NT9852X__) && \
    !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__) && !defined(__PLATFORM_NT9853X__)
        ndAudioType.AddValue("G726_16K", 3);
#endif

        ApiRangeNode<int> ndInVolume("in_volume", 0, 10);
        ApiRangeNode<int> ndOutVolume("out_volume", 0, 10);
        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            bool bFind;
            rep.AddMember(ndMaxChannel, 1);
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
            if (!bFind)
            {
                hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                if (retValue != rep.GetDoc())
                    pChannelInfo = &retValue;
            }

            hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[0], pChannelInfo);

            rep.AddItemsMemberRange(ndAudioType, &channelItem);
            ndInVolume.SetDefaultValue(5);
            rep.AddItemsMemberRange(ndInVolume, &channelItem, "", "", AutoReply::MODE_R, true, true);
            if(cpstFuncSwitch->DualTalkEnable == RS_TRUE || cpstFuncSwitch->AudioAlarmFlag == RS_TRUE)
            {
                ndOutVolume.SetDefaultValue(5);
                rep.AddItemsMemberRange(ndOutVolume, &channelItem, "", "", AutoReply::MODE_R, true, true);
            }

#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC338Q_64M_) || defined(_SDK_NT98529_) || \
    defined(_SDK_NT98525_) || defined(_SDK_SC379G_128M_) || defined(__PLATFORM_NT9853X__)
            if (cpstFuncSwitch->MicAndLineEnable == RS_TRUE)
            {
                rep.AddItemsMemberRange(ndAudioIn, &channelItem);
            }
#endif
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
            GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
            bool bFind = false;
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
            if (!bFind)
            {
                hl::json::Value objChannelInfo(hl::json::kObjectType);
                hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                if (retValue != rep.GetData())
                    pChannelInfo = &retValue;
            }

            hl::json::Value objChannel(hl::json::kObjectType);

            rep.AddMember(ndAudioType, pstVolumeParam->Audiotype, &objChannel);
            rep.AddMember(ndInVolume, pstVolumeParam->MicInVolume, &objChannel);
            if(cpstFuncSwitch->DualTalkEnable == RS_TRUE || cpstFuncSwitch->AudioAlarmFlag == RS_TRUE)
            {
                rep.AddMember(ndOutVolume, pstVolumeParam->LineOutVolume, &objChannel);
            }

#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC338Q_64M_) || defined(_SDK_NT98529_) || \
    defined(_SDK_NT98525_) || defined(_SDK_SC379G_128M_) || defined(__PLATFORM_NT9853X__)
            if (cpstFuncSwitch->MicAndLineEnable == RS_TRUE)
            {
                rep.AddMember(ndAudioIn, pstVolumeParam->AudioIn, &objChannel);
            }
#endif

            rep.AddMember(vcNdChannel[0], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::VolumeParam_t stVolumeParam, stVolumeParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
            rs_memcpy_s(&stVolumeParamBp, sizeof(IpcSysJsonPara::VolumeParam_t), &stVolumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));

            bool bFind = false;
            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            httpoptlog::WebEventOptLog optlog(NET_CLT_VOICE_SET, atoi(user_name.c_str()), remoteip);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[0], bFind, &objChannelInfo);

                if (rep.FindMember(ndAudioType, nValue, &objChannel))
                {
                    stVolumeParam.Audiotype = nValue;
                }

                if (rep.FindMember(ndInVolume, nValue, &objChannel))
                {
                    stVolumeParam.MicInVolume = nValue;
                }

                if(cpstFuncSwitch->DualTalkEnable == RS_TRUE || cpstFuncSwitch->AudioAlarmFlag == RS_TRUE)
                {
                    if (rep.FindMember(ndOutVolume, nValue, &objChannel))
                    {
                        stVolumeParam.LineOutVolume = nValue;
                    }
                }

#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC338Q_64M_) || defined(_SDK_NT98529_) || \
    defined(_SDK_NT98525_) || defined(_SDK_SC379G_128M_) || defined(__PLATFORM_NT9853X__)
                if (cpstFuncSwitch->MicAndLineEnable == RS_TRUE)
                {
                    if (rep.FindMember(ndAudioIn, nValue, &objChannel))
                    {
                        stVolumeParam.AudioIn = nValue;
                    }
                }
#endif
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }
			
			if (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser())
			{
				 return rep.SetRespondForMutualFunc(0,ndChannel, 0, "Please close the channel intercom", "part_failed", "illegal_operation", 0, false, 400);
			}

            if (memcmp(&stVolumeParam, &stVolumeParamBp, sizeof(stVolumeParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVolumeParamBp, &stVolumeParam);
            }
        }
		else if(type == ACTION_DEFAULT)
		{
			IpcSysJsonPara::VolumeParam_t stVolumeParam, stVolumeParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParamBp);
            std::vector<int> vcReqChs;
            queryReceiveChannels(type, rep, ndChannel, vcReqChs);
            unsigned int u32ChnParamBit = 0;

            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                if (ch < (int)vcReqChs.size() && vcReqChs[ch] != -1)
                {
                    SET_BIT_UNINT(&u32ChnParamBit, ch);

                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_VOLUME, ch);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam); 
                }
            }

			if (memcmp(&stVolumeParam, &stVolumeParamBp, sizeof(stVolumeParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVolumeParamBp, &stVolumeParam);
            }

			
		}

        return rep.SetRespond(1);
    }

    void action_rangeAudioConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_AudioManage);
    }

    void action_getAudioConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_AudioManage);
    }

    void action_setAudioConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_AudioManage);
    }

	void action_defaultAudioConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_DEFAULT, AST_AudioManage);
    }

    void action_schedulesTemplate(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        bool bFind;
        bool isnewsche = pSessionManage()->getSessionScheType(sid);
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiObjectNode ndScheduleListItems("");
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24 * 60 - 1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24 * 60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);
        ApiFixedNode<string, 1> ndOperType("oper_type", list_of("get_default_data"), false, 0);
        int opertype = -1;
        std::string sTransfer;
        if (rep.FindMember(ndOperType, sTransfer))
        {
            if (sTransfer == "get_default_data")
            {
                opertype = 0;
            }
        }

        // ApiBoolNodeV2 ndSupportCrossDay("support_cross_day");
        ApiArrayNode ndTemplateList("tamplate_list", 1, 16);
        ApiObjectNode ndTemplateListItems("");
        ApiRangeNode<string> ndTemplateName("tamplate_name", 1, 35);

        if (type == ACTION_RANGE)
        {
            hl::json::Value &TamplateList = rep.AddMemberRange(ndTemplateList);
            hl::json::Value &TamplateListItems = rep.AddItemsMemberRange(ndTemplateListItems, &TamplateList);
            rep.AddMemberRange(ndTemplateName, &TamplateListItems);

            hl::json::Value &ScheduleList = rep.AddMemberRange(ndScheduleList, &TamplateListItems);
            hl::json::Value &ScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &ScheduleList);
            rep.AddMemberRange(ndScheduleListItemEnable, &ScheduleListItems);
            rep.AddMemberRange(ndStartTime, &ScheduleListItems);
            rep.AddMemberRange(ndEndTime, &ScheduleListItems);
            hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &ScheduleListItems);
            rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::ScheduleTemplate_t *ScheduleTemplateParam = NULL;
            GetStructPtrM(ScheduleTemplateParam, IpcSysJsonPara::ScheduleTemplate_t, IpcSysJsonPara::TYPE_SCHEDULE_TEMPLATE);

            hl::json::Value arrMode(hl::json::kArrayType);
            for (unsigned int i = 0; i < SCHEDULE_TEMPLATE_COUNT; i++)
            {
                hl::json::Value objMode(hl::json::kObjectType);
                hl::json::Value jvScheduleListArr(hl::json::kArrayType);
                if (strlen(ScheduleTemplateParam->Name[i]) != 0)
                {
                    for (unsigned int j = 0; j < 8; j++)
                    {
                        if (ScheduleTemplateParam->Template[i][j]._weekday == 0)
                        {
                            continue;
                        }
                        hl::json::Value jvScheduleListItemObj(hl::json::kObjectType);
                        rep.AddMember(ndScheduleListItemEnable, ScheduleTemplateParam->Template[i][j]._enable, &jvScheduleListItemObj);

                        hl::json::Value jvWeekdayArr(hl::json::kArrayType);
                        for (int d = 0; d < 7; d++)
                        {
                            if (CHK_BIT_UNINT(&ScheduleTemplateParam->Template[i][j]._weekday, d))
                            {
                                rep.AddMember(ndWeekdayItems, d, &jvWeekdayArr);
                            }
                        }
                        rep.AddMember(ndWeekday, jvWeekdayArr, &jvScheduleListItemObj);
                        rep.AddMember(ndStartTime, ScheduleTemplateParam->Template[i][j]._start_time, &jvScheduleListItemObj);
                        rep.AddMember(ndEndTime, ScheduleTemplateParam->Template[i][j]._end_time, &jvScheduleListItemObj);
                        rep.AddMember(ndScheduleListItems, jvScheduleListItemObj, &jvScheduleListArr);
                    }

                    if (jvScheduleListArr.Size() > 0)
                    {
                        std::string Transfer;
                        Transfer = ScheduleTemplateParam->Name[i];
                        rep.AddMember(ndTemplateName, Transfer, &objMode);
                        rep.AddMember(ndScheduleList, jvScheduleListArr, &objMode);
                        rep.AddMember(ndTemplateListItems, objMode, &arrMode);
                    }
                }
            }
            rep.AddMember(ndTemplateList, arrMode);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::ScheduleTemplate_t ScheduleTemplateParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SCHEDULE_TEMPLATE, ScheduleTemplateParam);
            rs_memset_s(&ScheduleTemplateParam, sizeof(ScheduleTemplateParam), 0, sizeof(ScheduleTemplateParam));

            const hl::json::Value &templateArray = rep.FindMember(ndTemplateList, bFind);
            if (bFind && templateArray.IsArray())
            {
                for (unsigned int i = 0; i < templateArray.Size(); ++i)
                {          
					if(i >= SCHEDULE_TEMPLATE_COUNT)
						break;
					
                    const hl::json::Value &objtemplate = templateArray[i];
                    std::string Transfer;
                    if (rep.FindMember(ndTemplateName, Transfer, &objtemplate))
                    {
                        rs_memset_s(ScheduleTemplateParam.Name[i], sizeof(ScheduleTemplateParam.Name[i]), 0, sizeof(ScheduleTemplateParam.Name[i]));
                        rs_strcpy_s(ScheduleTemplateParam.Name[i], sizeof(ScheduleTemplateParam.Name[i]), Transfer.c_str());
                        DEBUG("[%d]Name =%s", i, ScheduleTemplateParam.Name[i]);
                        int nValue;
                        const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind, &objtemplate);

                        if (bFind && jvScheduleListArr.IsArray())
                        {
                            for (unsigned int j = 0; j < jvScheduleListArr.Size(); j++)
                            {
                                const hl::json::Value &jvScheduleListItemObj = jvScheduleListArr[j];
                                if (rep.FindMember(ndScheduleListItemEnable, nValue, &jvScheduleListItemObj))
                                {
                                    ScheduleTemplateParam.Template[i][j]._enable = nValue;
                                    DEBUG("[%d][%d]_enable =%d", i, j, ScheduleTemplateParam.Template[i][j]._enable);
                                }

                                std::list<int> lstWeekday;
                                lstWeekday.clear();
                                if (rep.FindMember(ndWeekday, ndWeekdayItems, lstWeekday, &jvScheduleListItemObj))
                                {
                                    ScheduleTemplateParam.Template[i][j]._weekday = 0;
                                    for (std::list<int>::iterator it = lstWeekday.begin(); it != lstWeekday.end(); ++it)
                                    {
                                        SET_BIT_UNINT(&ScheduleTemplateParam.Template[i][j]._weekday, *it);
                                    }
                                    DEBUG("[%d][%d]_weekday =%d", i, j, ScheduleTemplateParam.Template[i][j]._weekday);
                                }

                                if (rep.FindMember(ndStartTime, nValue, &jvScheduleListItemObj))
                                {
                                    ScheduleTemplateParam.Template[i][j]._start_time = nValue;
                                    DEBUG("[%d][%d]_start_time =%d", i, j, ScheduleTemplateParam.Template[i][j]._start_time);
                                }

                                if (rep.FindMember(ndEndTime, nValue, &jvScheduleListItemObj))
                                {
                                    ScheduleTemplateParam.Template[i][j]._end_time = nValue;
                                    DEBUG("[%d][%d]_end_time =%d", i, j, ScheduleTemplateParam.Template[i][j]._end_time);
                                }
                            }
                        }
                    }
                }
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SCHEDULE_TEMPLATE, ScheduleTemplateParam, true);
                if (rep.HasInValidMember())
                {
                    return rep.SetRespond(0, "The request data error!");
                }
            }
        }
        return rep.SetRespond(1);
    }

    void action_rangeSchedulesTemplate(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_ScheduleTemplate);
    }

    void action_getSchedulesTemplate(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_ScheduleTemplate);
    }

    void action_setSchedulesTemplate(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_ScheduleTemplate);
    }

    void action_IOSchedulesConfig(const std::string schedule_type, const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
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
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiFixedNode<string, 8> ndScheduleListItems("");
        initLocalNode(ndScheduleListItems, 0, 8);

#if (MAX_CHN_NUM > 1)
        ApiArrayNode ndRecordChannel("channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndRecordChannelItem("");
        initChannelNode(ndRecordChannelItem, 0, MAX_CHN_NUM);
#endif

        bool bFind;
        bool isnewsche = pSessionManage()->getSessionScheType(sid);
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24 * 60 - 1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24 * 60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, pstFuncSwitch->u8IOAlarmInNum);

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

                if (isnewsche)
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
            unsigned int u32IndexBit = 0;
            int nValue;
            bool bFind = false;

            for (int s32Index = 0; s32Index < pstFuncSwitch->u8IOAlarmInNum; s32Index++)
            {
                SET_BIT_UNINT(&u32IndexBit, s32Index);

                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdLocalIn[s32Index], bFind, &objChannelInfo);
                    if (bFind && objChannelInfo.IsObject())
                    {
                        if (isnewsche)
                        {
                            const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind, &objChannel);
                            unsigned int as32Type;
                            std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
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

                                pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FUN_IO, u8Schedule, s32Index);
                            }
                        }
                    }
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeIOSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_IOSchedule);
    }

    void action_getIOSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_IOSchedule);
    }

    void action_setIOSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_IOSchedule);
    }

    void action_schedulesConfig(const std::string schedule_type, const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        bool bFind;
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);

        // #ifdef __PLATFORM_MTK_SSC369G__
        ApiNode<bool> ndSupportCopy("support_copy");
        ApiFixedNode<string, 1> ndCopyChn("copy_ch", list_of("all"), false, 0);
        // #endif

        ApiArrayNode ndCategory("category", 0, 5);
        ApiObjectNode ndCategoryItem("");

        ApiFixedNode<string, 5> ndType("schedule_type");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);

        bool isnewsche = pSessionManage()->getSessionScheType(sid);
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiObjectNode ndScheduleListItems("");
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24 * 60 - 1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24 * 60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);

        struct ScheduleType_t
        {
            int s32Index;
            std::string strTypeName;
        };
        std::vector<ScheduleType_t> vScheduleType[GetMaxChnNum()];

        for(int ch = 0; ch < GetMaxChnNum(); ch++)
        {
            if (schedule_type == "Record")
            {
                vScheduleType[ch].push_back({IpcSysJsonPara::JST_REC_NORMAL, "Normal"});
                if(CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_MD))
                    vScheduleType[ch].push_back({IpcSysJsonPara::JST_REC_MOTION, "Motion"});
                if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
                    vScheduleType[ch].push_back({IpcSysJsonPara::JST_REC_IO, "Io"});
            }
            else if (schedule_type == "Capture")
            {
                vScheduleType[ch].push_back({IpcSysJsonPara::JST_CAP_NORMAL, "Normal"});
                if(CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_MD))
                    vScheduleType[ch].push_back({IpcSysJsonPara::JST_CAP_MOTION, "Motion"});

                if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
                    vScheduleType[ch].push_back({IpcSysJsonPara::JST_CAP_IO, "Io"});
            }
            else if (schedule_type == "Intelligent")
            {
                vScheduleType[ch].push_back({IpcSysJsonPara::JST_REC_SMART, "IntelligentAnalysis"});
            }
        }

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
            rep.AddMember(ndSupportCopy, true);

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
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
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

                // #ifdef __PLATFORM_MTK_SSC369G__
                rep.AddItemsMemberRange(ndCopyChn, &channelItem);
                // #endif

                ndType.Clear();
                for(auto iter = vScheduleType[ch].begin(); iter != vScheduleType[ch].end(); iter++)
                {
                    ndType.AddValue(iter->strTypeName, iter->s32Index);
                }

                hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &channelItem);
                hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
                rep.AddMemberRange(ndType, &categoryItem);

                if (isnewsche)
                {
                    hl::json::Value &jvScheduleList = rep.AddMemberRange(ndScheduleList, &categoryItem);
                    hl::json::Value &jvScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &jvScheduleList);
                    rep.AddMemberRange(ndScheduleListItemEnable, &jvScheduleListItems);
                    rep.AddMemberRange(ndStartTime, &jvScheduleListItems);
                    rep.AddMemberRange(ndEndTime, &jvScheduleListItems);
                    hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &jvScheduleListItems);
                    rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);
                }
                else
                {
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
            for (int ch = 0; ch < GetMaxChnNum(); ch++)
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

                ndType.Clear();
                for(auto iter = vScheduleType[ch].begin(); iter != vScheduleType[ch].end(); iter++)
                {
                    ndType.AddValue(iter->strTypeName, iter->s32Index);
                }

                hl::json::Value objChannel(hl::json::kObjectType);
                // #ifdef __PLATFORM_MTK_SSC369G__
                rep.AddMember(ndCopyChn, 0, &objChannel);
                // #endif

                hl::json::Value arrMode(hl::json::kArrayType);
                int mode = 0;
                for (int n = 0; n != ndType.GetUseCount(); n++)
                {
                    hl::json::Value objMode(hl::json::kObjectType);
                    if(ndType.GetSrcValueByIndex(n, mode))
                    {
                        std::string strType;
                        if (ndType.GetDstValueByIndex(n, strType) && strType.length() != 0)
                        {
                            rep.AddMember(ndType, mode, &objMode);
                        }

                        if (isnewsche)
                        {
                            unsigned int jschtype;
                            std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                            u8Schedule.clear();
                            pIpcJParmManage().GetScheduleParameter(mode, u8Schedule, ch);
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
                                rep.AddMember(ndScheduleList, jvScheduleListArr, &objMode);
                            }
                        }
                        else
                        {
                            RS_U8 u8Schedule[8][48] = {0};
                            pIpcJParmManage().GetScheduleParameter(mode, u8Schedule, ch);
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
                            rep.AddMember(ndWeek, DayArray, &objMode);
                        }
                        rep.AddMember(ndCategoryItem, objMode, &arrMode);
                    }
                }
                rep.AddMember(ndCategory, arrMode, &objChannel);
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            if (schedule_type == "Record")
            {
                httpoptlog::WebEventOptLog optlog(NET_CLT_SCHEDULE, atoi(user_name.c_str()), remoteip);
            }
            else if (schedule_type == "Capture")
            {
                httpoptlog::WebEventOptLog optlog(NET_CLT_CAPTURE, atoi(user_name.c_str()), remoteip, "Capture Schedule");
            }

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                ndType.Clear();
                for(auto iter = vScheduleType[ch].begin(); iter != vScheduleType[ch].end(); iter++)
                {
                    ndType.AddValue(iter->strTypeName, iter->s32Index);
                }

                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);
                        if (bFind && categoryArray.IsArray())
                        {
                            bool isChannel = false; 
                            for (unsigned int k = 0; k < categoryArray.Size(); ++k)
                            {
                                const hl::json::Value &objCategory = categoryArray[k];
                                int mode = 0;
                                std::string str;
                                if (rep.FindMember(ndType, str, &objCategory))
                                {
                                    ndType.GetSrcValue(str, mode);

                                    if (isnewsche)
                                    {
                                        int nValue;
                                        const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind, &objCategory);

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
                                            pIpcJParmManage().GetScheduleParameter(mode, u8ScheduleBp, ch);
                                            if(!(u8Schedule == u8ScheduleBp))
                                            {
                                                isChannel = true;
                                                if(k < categoryArray.Size() - 1)
                                                {
                                                    pIpcJParmManage().SetScheduleParameter(mode, u8Schedule, ch);
                                                }
                                            }
                                            if(isChannel && (k == categoryArray.Size() - 1))
                                            {
                                                pIpcJParmManage().SetScheduleParameter(mode, u8Schedule, ch, true);
                                            }
                                        }
                                    }
                                    else
                                    {
                                        const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objCategory);
                                        if (bFind && weekArray.IsArray() && (7 == weekArray.Size()))
                                        {
                                            RS_U8 u8Schedule[8][48] = {0};
                                            RS_U8 u8ScheduleBp[8][48] = {0};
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
                                                pIpcJParmManage().GetScheduleParameter(mode, u8ScheduleBp, ch);
                                                if(memcmp(u8Schedule, u8ScheduleBp, sizeof(u8Schedule)))
                                                {
                                                    isChannel = true;
                                                    if(k < categoryArray.Size() - 1)
                                                    {
                                                        pIpcJParmManage().SetScheduleParameter(mode, u8Schedule, ch);
                                                    }
                                                }
                                                if(isChannel && (k == categoryArray.Size() - 1))
                                                {
                                                    pIpcJParmManage().SetScheduleParameter(mode, u8Schedule, ch, true);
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
        }

        return rep.SetRespond(1);
    }

    void action_rangeRecordSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_RecordSchedule);
    }

    void action_getRecordSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_RecordSchedule);
    }

    void action_setRecordSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_RecordSchedule);
    }

    void action_rangeCaptureSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_CaptureSchedule);
    }

    void action_getCaptureSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_CaptureSchedule);
    }

    void action_setCaptureSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_CaptureSchedule);
    }

    void action_EmailSchedulesConfig(const std::string schedule_type, const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        bool bFind;
        bool isnewsche = pSessionManage()->getSessionScheType(sid);
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiObjectNode ndScheduleListItems("");
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24 * 60 - 1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24 * 60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);
        ApiFixedNode<string, 1> ndOperType("oper_type", list_of("get_default_data"), false, 0);
        
        int opertype = -1;
        std::string sTransfer;
        if (rep.FindMember(ndOperType, sTransfer))
        {
            if (sTransfer == "get_default_data")
            {
                opertype = 0;
            }
        }

        if (type == ACTION_RANGE)
        {
            hl::json::Value &ScheduleList = rep.AddMemberRange(ndScheduleList);
            hl::json::Value &ScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &ScheduleList);
            rep.AddMemberRange(ndScheduleListItemEnable, &ScheduleListItems);
            rep.AddMemberRange(ndStartTime, &ScheduleListItems);
            rep.AddMemberRange(ndEndTime, &ScheduleListItems);
            hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &ScheduleListItems);
            rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);
        }
        else if (type == ACTION_GET)
        {
            if (isnewsche)
            {
                unsigned int jschtype;
                std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                u8Schedule.clear();

                if(opertype == 0) 
                {
                    pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_ELM_NORMAL, u8Schedule, 0, 0);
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
                        rep.AddMember(ndScheduleList, jvScheduleListArr);
                    }
                }
                else
                {
                    pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_ELM_NORMAL, u8Schedule, 0);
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
                        rep.AddMember(ndScheduleList, jvScheduleListArr);
                    }
                } 
            }
        }
        else if (type == ACTION_SET)
        {
            if (isnewsche)
            {
                int nValue;
                const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind);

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
                        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_ELM_NORMAL, u8ScheduleBp, ch);
                        if(!(u8Schedule == u8ScheduleBp))
                        {
                            pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_ELM_NORMAL, u8Schedule, ch, true);
                        }
                    }
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_DisarmingSchedulesConfig(const std::string schedule_type, const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));
        if (!rep.IsValid(user_name))
        {
            return;
        }
        if ((ACTION_SET == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }
        bool bFind;
        bool isnewsche = pSessionManage()->getSessionScheType(sid);
        ApiArrayNode ndScheduleList("schedule_list", 0, 8);
        ApiObjectNode ndScheduleListItems("");
        ApiNode<bool> ndScheduleListItemEnable("enable");
        ApiRangeNode<int> ndStartTime("start_time", 0, 24 * 60 - 1);
        ApiRangeNode<int> ndEndTime("end_time", 0, 24 * 60);
        ApiArrayNode ndWeekday("weekday", 1, 7);
        ApiFixedNode<string, 7> ndWeekdayItems("", list_of("Sunday")("Monday")("Tuesday")("Wednesday")("Thursday")("Friday")("Saturday"), false, 0);
        ApiFixedNode<string, 1> ndOperType("oper_type", list_of("get_default_data"), false, 0);
        
        int opertype = -1;
        std::string sTransfer;
        if (rep.FindMember(ndOperType, sTransfer))
        {
            if (sTransfer == "get_default_data")
            {
                opertype = 0;
            }
        }
        if (type == ACTION_RANGE)
        {
            hl::json::Value &ScheduleList = rep.AddMemberRange(ndScheduleList);
            hl::json::Value &ScheduleListItems = rep.AddItemsMemberRange(ndScheduleListItems, &ScheduleList);
            rep.AddMemberRange(ndScheduleListItemEnable, &ScheduleListItems);
            rep.AddMemberRange(ndStartTime, &ScheduleListItems);
            rep.AddMemberRange(ndEndTime, &ScheduleListItems);
            hl::json::Value &jvWeekday = rep.AddMemberRange(ndWeekday, &ScheduleListItems);
            rep.AddItemsMemberRange(ndWeekdayItems, &jvWeekday);
        }
        else if (type == ACTION_GET)
        {
            if (isnewsche)
            {
                unsigned int jschtype;
                std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                u8Schedule.clear();
                if(opertype == 0) 
                {
                    pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUM_DISARMING, u8Schedule, 0, 0);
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
                        rep.AddMember(ndScheduleList, jvScheduleListArr);
                    }
                }
                else
                {
                    pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUM_DISARMING, u8Schedule, 0);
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
                        rep.AddMember(ndScheduleList, jvScheduleListArr);
                    }
                } 
            }
        }
        else if (type == ACTION_SET)
        {
            if (isnewsche)
            {
                int nValue;
                const hl::json::Value &jvScheduleListArr = rep.FindMember(ndScheduleList, bFind);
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
                        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FUM_DISARMING, u8ScheduleBp, ch);
                        if(!(u8Schedule == u8ScheduleBp))
                        {
                            pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FUM_DISARMING, u8Schedule, ch, true);
                        }
                    }
                }
                
                DisarmManage::Instance()->SwitchToIpcDisarm();
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeDisarmingSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DisarmingSchedule);
    }

    void action_getDisarmingSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_DisarmingSchedule);
    }

    void action_setDisarmingSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DisarmingSchedule);
    }

    void action_getIntelligentSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_IntelligentSchedule);
    }

    void action_setIntelligentSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_IntelligentSchedule);
    }

    void action_rangeAISchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_AISchedule);
    }

    void action_getAISchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_AISchedule);
    }

    void action_setAISchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_AISchedule);
    }

    void action_rangeAlarmSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_AlarmSchedule);
    }

    void action_getAlarmSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_AlarmSchedule);
    }

    void action_setAlarmSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_AlarmSchedule);
    }

    void action_rangeEmailSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_EmailSchedule);
    }
    void action_getEmailSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_EmailSchedule);
    }
    void action_setEmailSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_EmailSchedule);
    }
    void action_rangeIntelligentSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_IntelligentSchedule);
    }

    void action_rangeDeterrenceSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DeterrenceSchedule);
    }

    void action_getDeterrenceSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_DeterrenceSchedule);
    }

    void action_setDeterrenceSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DeterrenceSchedule);
    }

    void action_rangePTZSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_PTZSchedule);
    }

    void action_getPTZSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_PTZSchedule);
    }

    void action_setPTZSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_PTZSchedule);
    }

    void action_recordConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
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
        ApiNode<bool> ndRecordSwitch("record_switch");
        ApiNode<bool> ndPreRecord("prerecord");
        ApiNode<bool> ndNetBreakRecordSwitch("net_break_record");
        ApiFixedNode<string, 2> ndStreamMode("stream_mode", list_of("Mainstream")("Substream"), list_of(0)(1));
#ifdef __PLATFORM_MTK_SSC369G__
		ApiNode<bool> ndSupportCopy("support_copy");
		ApiFixedNode<string, 1> ndCopyChn("copy_ch", list_of("all"), false, 0);
#endif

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
                rep.AddItemsMemberRange(ndRecordSwitch, &channelItem);
                rep.AddItemsMemberRange(ndStreamMode, &channelItem);
                rep.AddItemsMemberRange(ndPreRecord, &channelItem);
			#ifdef __PLATFORM_MTK_SSC369G__
				rep.AddItemsMemberRange(ndCopyChn, &channelItem);
    		#endif	

                rep.AddItemsMemberRange(ndNetBreakRecordSwitch, &channelItem);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::RecGeneralParam_t *pstRecGenParam = NULL;
            GetStructPtrM(pstRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);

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
                rep.AddMember(ndRecordSwitch, pstRecGenParam[ch].ChnSwitch, &objChannel);
                rep.AddMember(ndStreamMode, pstRecGenParam[ch].RecStreamMode, &objChannel);
                rep.AddMember(ndPreRecord, pstRecGenParam[ch].PreRecSwitch, &objChannel);
                rep.AddMember(ndNetBreakRecordSwitch, pstRecGenParam[ch].OffLineRecSwitch, &objChannel);
			#ifdef __PLATFORM_MTK_SSC369G__
				rep.AddMember(ndCopyChn, 0, &objChannel);
            #endif

                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::RecGeneralParam_t stRecGenParam[MAX_CHN_NUM], stRecGenParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, stRecGenParam);
            rs_memcpy_s(stRecGenParamBp, sizeof(stRecGenParam), stRecGenParam, sizeof(stRecGenParam));
            httpoptlog::WebEventOptLog optlog(NET_CLT_RECSET, atoi(user_name.c_str()), remoteip);

            bool bFind = false;
            int nValue = 0;
            unsigned int u32ChnParamBit = 0;

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                httpoptlog::WebEventOptLog optlog(NET_CLT_RECSET, atoi(user_name.c_str()), remoteip);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);

                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, ch);

                        if (rep.FindMember(ndRecordSwitch, nValue, &objChannel))
                        {
                            stRecGenParam[ch].ChnSwitch = (RS_U8)nValue;
                        }

                        if (rep.FindMember(ndStreamMode, nValue, &objChannel))
                        {
                            stRecGenParam[ch].RecStreamMode = (RS_U8)nValue;
                        }

                        if (rep.FindMember(ndPreRecord, nValue, &objChannel))
                        {
                            stRecGenParam[ch].PreRecSwitch = (RS_U8)nValue;
                        }

                        if (rep.FindMember(ndNetBreakRecordSwitch, nValue, &objChannel))
                        {
                            stRecGenParam[ch].OffLineRecSwitch = (RS_U8)nValue;
                        }
                    }
                }

                if (rep.HasInValidMember())
                {
                    optlog.SetOpResult(RE_PARAMETER_ERROR);
                    return rep.SetRespond(0, "The request data error!");
                }
            }

            if (memcmp(stRecGenParam, stRecGenParamBp, sizeof(stRecGenParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, stRecGenParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_GENERAL, stRecGenParamBp, stRecGenParam, u32ChnParamBit);
            }
        }
		else if(type == ACTION_DEFAULT)
		{
			IpcSysJsonPara::RecGeneralParam_t stRecGenParam[MAX_CHN_NUM], stRecGenParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, stRecGenParamBp);
			std::vector<int> vcReqChs;
            queryReceiveChannels(type, rep, ndChannel, vcReqChs);
            unsigned int u32ChnParamBit = 0;

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                if (ch < (int)vcReqChs.size() && vcReqChs[ch] != -1)
                {
                    SET_BIT_UNINT(&u32ChnParamBit, ch);

                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_GENERAL, ch);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, stRecGenParam); 
                }
            }

			if (memcmp(stRecGenParam, stRecGenParamBp, sizeof(stRecGenParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, stRecGenParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_GENERAL, stRecGenParamBp, stRecGenParam, u32ChnParamBit);
            }

			
		}

        return rep.SetRespond(1);
    }

    void action_rangeRecordConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_RecordConfig);
    }

    void action_getRecordConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_RecordConfig);
    }

    void action_PlaybackPage(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        
        
        AutoReply rep(v, handle, user_name, remoteip);

        if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE)
        {
            return rep.SetRespond(0, "The Device Not Support Record Playback!");
        }

        string Transfer;

        ApiFixedNode<string, 2> ndDisplayMode("display_mode", list_of("Treelike")("Checkbox"), false, 0); 

        ApiNode<bool> ndnormalMode("normal");
        ApiNode<bool> ndmanualMode("manual");
        ApiObjectNode ndAlarm("event");

#ifdef _SUPPORT_INT_V3_
        ApiObjectNode ndSmart("ai");
#else
        ApiObjectNode ndSmart("smart");
#endif
#ifdef _SUPPORT_THERMAL_
        ApiObjectNode ndthermal("thermal");
        ApiNode<bool> ndFireDetectMode("fireDetect");
        ApiNode<bool> ndMeasureMode("measure");
#endif

        ApiNode<bool> ndIOMode("IO");
        ApiNode<bool> ndmotionMode("motion");
        ApiNode<bool> ndPIRMode("PIR");
        ApiNode<bool> ndSoundyMode("Sound");
        ApiNode<bool> ndNetBreakyMode("Netbreak");
        ApiNode<bool> ndOcculusionMode("occulusion");
        ApiNode<bool> ndPIDMode("pid");
        ApiNode<bool> ndLCDMode("lcd");
        ApiNode<bool> ndSODMode("sod");
        ApiNode<bool> ndPD_vdMode("pd&vd");
        ApiNode<bool> ndMTRMode("multitype");
        ApiNode<bool> ndPDMode("pd");
        ApiNode<bool> ndFDMode("fd");
        ApiNode<bool> ndCCMode("cc");
        ApiNode<bool> ndCDMode("cd");
        ApiNode<bool> ndQDMode("qd");
        ApiNode<bool> ndLPDMode("lpd");
        ApiNode<bool> ndRSDMode("rsd");
        ApiNode<bool> ndSDMode("sd");
        ApiNode<bool> ndIntrusionMode("intrusion");
        ApiNode<bool> ndRegionEntranceMode("regionEntrance");
        ApiNode<bool> ndRegionExitingMode("regionExiting");
        ApiNode<bool> ndPedestrianMode("Pedestrian");
        ApiNode<bool> ndMotorVehicleMode("MotorVehicle");
        ApiNode<bool> ndNonmotorizedVehicleMode("Non-motorized Vehicle");
        ApiObjectNode ndRecord("record_type");
        ApiObjectNode ndNormal("Normal");
        ApiObjectNode ndPicture("Picture");
        ApiNode<bool> ndFaceAttrMode("faceAttr");
        ApiArrayNode ndRecordColorArr("recordColorArr", 0, 10);
        ApiObjectNode ndColorItem("");
        ApiRangeNode<unsigned int> ndcommonColor("common", 0, 0xFFFFFFFF);
        ApiRangeNode<unsigned int> ndeventColor("event", 0, 0xFFFFFFFF);
#ifdef _SUPPORT_THERMAL_
        ApiRangeNode<unsigned int> ndThermalColor("thermal", 0, 0xFFFFFFFF);
#endif

        ApiArrayNode ndTypeFilter("type_filter_arr", 0, 64);
        ApiObjectNode ndTypeFilterItem("");
		ApiArrayNode ndTypeFilterType("type", 0, 64);
		ApiFixedNode<string,4> ndTypeFilterTypeItem("",list_of("default")("pedestrian")("vehicle")("nonvehicle"),false,0);
        ApiRangeNode<string> ndType("type", 0, 64);
        ApiRangeNode<string> ndChildren("children", 0, 64);
        ApiObjectNode ndChildrenItem("");
        ApiArrayNode ndRecordColor("record_type_arr", 0, 64);
        ApiObjectNode ndRecordColorItem("");
        ApiRangeNode<string> ndColor("color", 0, 64);
        ApiArrayNode ndTypeEnumArr("type_enum_arr", 0, 64);
		ApiNode<bool> ndExpend("expand"); 
        ApiObjectNode ndParamLimit("param_limit");
        ApiRangeNode<int> ndSimilarityLicense("similarity_license", 0, 5);
		
        if (type == ACTION_RANGE)
        {
            if (pIpcJParmManage().getFuncSwitch()->SupportImageSearch)
            {
                hl::json::Value &ndPictureItem = rep.AddMemberRange(ndPicture);
                rep.AddMember(ndDisplayMode, 0, &ndPictureItem);
                hl::json::Value &ndPictureRecordItem = rep.AddItemsMemberRange(ndRecord, &ndPictureItem);
                rep.AddItemsMemberRange(ndnormalMode, &ndPictureRecordItem);
                hl::json::Value &PicturealarmItem = rep.AddItemsMemberRange(ndAlarm, &ndPictureRecordItem);

                if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
                {
                    rep.AddItemsMemberRange(ndIOMode, &PicturealarmItem);
                }

                rep.AddItemsMemberRange(ndmotionMode, &PicturealarmItem);
            }

            
            hl::json::Value &ndNormalItem = rep.AddMemberRange(ndNormal);
            rep.AddMember(ndDisplayMode, 0, &ndNormalItem);

            hl::json::Value &ndRecordItem = rep.AddItemsMemberRange(ndRecord, &ndNormalItem);

            rep.AddItemsMemberRange(ndnormalMode, &ndRecordItem);

            hl::json::Value &alarmItem = rep.AddItemsMemberRange(ndAlarm, &ndRecordItem);

            if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
            {
                rep.AddItemsMemberRange(ndIOMode, &alarmItem);
            }

            if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
            {
                rep.AddItemsMemberRange(ndSoundyMode, &alarmItem);
            }

            rep.AddItemsMemberRange(ndNetBreakyMode, &alarmItem);
            rep.AddItemsMemberRange(ndmotionMode, &alarmItem);

#ifdef _SUPPORT_INT_V3_
            if (CIntelligent::Instance()->HasChnSupportAiInt() || (pIpcJParmManage().getFuncSwitch()->SupportRSD))
            {
                hl::json::Value &smartItem = rep.AddItemsMemberRange(ndSmart, &ndRecordItem);
#if !defined(_SDK_SC335X_16M_) && !defined(_SDK_SC327DE_128M_)
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
                {
                    rep.AddItemsMemberRange(ndOcculusionMode, &alarmItem);
                }
#endif
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
                {
                    rep.AddItemsMemberRange(ndPIDMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
                {
                    rep.AddItemsMemberRange(ndLCDMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
                {
                    rep.AddItemsMemberRange(ndSODMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
                {
                    rep.AddItemsMemberRange(ndPD_vdMode, &smartItem);
                }
                
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_MULTITYPE))
                {
                    rep.AddItemsMemberRange(ndMTRMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
                {
                    rep.AddItemsMemberRange(ndFDMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
                {
                    rep.AddItemsMemberRange(ndCCMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
                {
                    rep.AddItemsMemberRange(ndCDMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
                {
                    rep.AddItemsMemberRange(ndQDMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
                {
                    rep.AddItemsMemberRange(ndLPDMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
                {
                    rep.AddItemsMemberRange(ndIntrusionMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
                {
                    rep.AddItemsMemberRange(ndRegionEntranceMode, &smartItem);
                }
                if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
                {
                    rep.AddItemsMemberRange(ndRegionExitingMode, &smartItem);
                }

                if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
                {
                    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD) &&
                        CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
                    {
                        rep.AddItemsMemberRange(ndFaceAttrMode, &smartItem);
                    }
                }

                if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
                {
                    rep.AddItemsMemberRange(ndRSDMode, &smartItem);
                }

				if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
                {
                    rep.AddItemsMemberRange(ndSDMode, &smartItem);
                }

                rep.AddItemsMemberRange(ndPedestrianMode, &smartItem);
                rep.AddItemsMemberRange(ndMotorVehicleMode, &smartItem);
                rep.AddItemsMemberRange(ndNonmotorizedVehicleMode, &smartItem);
            }
            {
                hl::json::Value &ndParamLimitItem = rep.AddMemberRange(ndParamLimit);
                ndSimilarityLicense.SetDefaultValue(3);
                rep.AddItemsMemberRange(ndSimilarityLicense, &ndParamLimitItem, "", "", AutoReply::MODE_R, true, true);
            }
#endif

            hl::json::Value arrColor(hl::json::kArrayType);
             
            {
                //Common
                {
                    hl::json::Value objcommonMode(hl::json::kObjectType);
                    rep.AddMember(ndcommonColor, 0, &objcommonMode);
                    Transfer = "#48C840";
                    rep.AddMember(ndColor, Transfer, &objcommonMode);
                    rep.AddMember(ndColorItem, objcommonMode, &arrColor);
                }

                //Event
				if(CIntelligent::Instance()->HasChnSupportAiInt())
                {
                    hl::json::Value objeventMode(hl::json::kObjectType);
                    rep.AddMember(ndeventColor, 0, &objeventMode);
                    Transfer = "#30A0F8";
                    rep.AddMember(ndColor, Transfer, &objeventMode);
                    rep.AddMember(ndColorItem, objeventMode, &arrColor);
                }
                rep.AddMember(ndRecordColorArr, arrColor, &ndNormalItem);
            }
                
            {
                Transfer.clear();
                hl::json::Value arrRecordColor(hl::json::kArrayType);

                //Common
                {
                    hl::json::Value objcommon(hl::json::kObjectType);
                    Transfer = "common";
                    rep.AddMember(ndType, Transfer, &objcommon);
                    Transfer = "#48C840";
                    rep.AddMember(ndColor, Transfer, &objcommon);
                    hl::json::Value objcommonchildren(hl::json::kArrayType);
                    {
                        hl::json::Value objnormal(hl::json::kObjectType);
                        Transfer = "normal";
                        rep.AddMember(ndType, Transfer, &objnormal);
                        Transfer = "#48C840";
                        rep.AddMember(ndColor, Transfer, &objnormal);
                        ApiNode<bool> ndExpend("expand"); 
                        rep.AddMember(ndExpend, false, &objnormal);
                        hl::json::Value objnormalchildren(hl::json::kArrayType);
                        { 
                            hl::json::Value objnor(hl::json::kObjectType);
                            Transfer = "nor";
                            rep.AddMember(ndType, Transfer, &objnor);
                            Transfer = "#48C840";
                            rep.AddMember(ndColor, Transfer, &objnor);
                            rep.AddMember(ndChildrenItem, objnor, &objnormalchildren);

                            rep.AddMember(ndChildren, objnormalchildren, &objnormal);
                        }
                        rep.AddMember(ndChildrenItem, objnormal, &objcommonchildren);

                        if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
                        {
                            hl::json::Value objio(hl::json::kObjectType);
                            Transfer = "io";
                            rep.AddMember(ndType, Transfer, &objio);
                            Transfer = "#48C840";
                            rep.AddMember(ndColor, Transfer, &objio);
                            rep.AddMember(ndChildrenItem, objio, &objcommonchildren);
                        }

                        hl::json::Value objnetbreak(hl::json::kObjectType);
                        Transfer = "netbreak";
                        rep.AddMember(ndType, Transfer, &objnetbreak);
                        Transfer = "#48C840";
                        rep.AddMember(ndColor, Transfer, &objnetbreak);
                        rep.AddMember(ndChildrenItem, objnetbreak, &objcommonchildren);
                        
                    }
                    rep.AddMember(ndChildren, objcommonchildren, &objcommon);

                    rep.AddMember(ndRecordColorItem, objcommon, &arrRecordColor);
                }

                //Event			
                if(CIntelligent::Instance()->HasChnSupportAiInt())
                {
                    hl::json::Value objevent(hl::json::kObjectType);
                    Transfer = "event";
                    rep.AddMember(ndType, Transfer, &objevent);
                    Transfer = "#30A0F8";
                    rep.AddMember(ndColor, Transfer, &objevent);
                    hl::json::Value objeventchildren(hl::json::kArrayType);
                    {

						hl::json::Value objmd(hl::json::kObjectType);
                        Transfer = "md";
                        rep.AddMember(ndType, Transfer, &objmd);
                        Transfer = "#30A0F8";
                        rep.AddMember(ndColor, Transfer, &objmd);
                        rep.AddMember(ndChildrenItem, objmd, &objeventchildren);
						
                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
                        {
                            hl::json::Value objpdvd(hl::json::kObjectType);
                            Transfer = "pdvd";
                            rep.AddMember(ndType, Transfer, &objpdvd);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objpdvd);
                            rep.AddMember(ndChildrenItem, objpdvd, &objeventchildren);
                        }
                        
                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_MULTITYPE))
                        {
                            hl::json::Value objmtr(hl::json::kObjectType);
                            Transfer = "multitype";
                            rep.AddMember(ndType, Transfer, &objmtr);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objmtr);
                            rep.AddMember(ndChildrenItem, objmtr, &objeventchildren);
                        }

                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
                        {
                            hl::json::Value objlpd(hl::json::kObjectType);
                            Transfer = "lpd";
                            rep.AddMember(ndType, Transfer, &objlpd);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objlpd);
                            rep.AddMember(ndChildrenItem, objlpd, &objeventchildren);
                        }

                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
                        {
                            hl::json::Value objfd(hl::json::kObjectType);
                            Transfer = "fd";
                            rep.AddMember(ndType, Transfer, &objfd);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objfd);
                            rep.AddMember(ndChildrenItem, objfd, &objeventchildren);
                        }

                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
                        {
                            hl::json::Value objintrusion(hl::json::kObjectType);
                            Transfer = "intrusion";
                            rep.AddMember(ndType, Transfer, &objintrusion);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objintrusion);
                            rep.AddMember(ndChildrenItem, objintrusion, &objeventchildren);
                        }

                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
                        {
                            hl::json::Value objenter(hl::json::kObjectType);
                            Transfer = "enter";
                            rep.AddMember(ndType, Transfer, &objenter);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objenter);
                            rep.AddMember(ndChildrenItem, objenter, &objeventchildren);
                        }

                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
                        {
                            hl::json::Value objexit(hl::json::kObjectType);
                            Transfer = "exit";
                            rep.AddMember(ndType, Transfer, &objexit);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objexit);
                            rep.AddMember(ndChildrenItem, objexit, &objeventchildren);
                        }

#ifdef _SUPPORT_THERMAL_
                        hl::json::Value objfire(hl::json::kObjectType);
                        Transfer = "fire";
                        rep.AddMember(ndType, Transfer, &objfire);
                        Transfer = "#30A0F8";
                        rep.AddMember(ndColor, Transfer, &objfire);
                        rep.AddMember(ndChildrenItem, objfire, &objeventchildren);

                        hl::json::Value objmeasure(hl::json::kObjectType);
                        Transfer = "temp_measure";
                        rep.AddMember(ndType, Transfer, &objmeasure);
                        Transfer = "#30A0F8";
                        rep.AddMember(ndColor, Transfer, &objmeasure);
                        rep.AddMember(ndChildrenItem, objmeasure, &objeventchildren);
#endif

                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
                        {
                            hl::json::Value objlcd(hl::json::kObjectType);
                            Transfer = "lcd";
                            rep.AddMember(ndType, Transfer, &objlcd);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objlcd);
                            rep.AddMember(ndChildrenItem, objlcd, &objeventchildren);
                        }

                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
                        {
                            hl::json::Value objcc(hl::json::kObjectType);
                            Transfer = "cc";
                            rep.AddMember(ndType, Transfer, &objcc);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objcc);
                            rep.AddMember(ndChildrenItem, objcc, &objeventchildren);
                        }

                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
                        {
                            hl::json::Value objsod(hl::json::kObjectType);
                            Transfer = "sod";
                            rep.AddMember(ndType, Transfer, &objsod);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objsod);
                            rep.AddMember(ndChildrenItem, objsod, &objeventchildren);
                        }

                        if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
                        {
                            hl::json::Value objrsd(hl::json::kObjectType);
                            Transfer = "rsd";
                            rep.AddMember(ndType, Transfer, &objrsd);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objrsd);
                            rep.AddMember(ndChildrenItem, objrsd, &objeventchildren);
                        }

                        if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
                        {
                            hl::json::Value objrsd(hl::json::kObjectType);
                            Transfer = "sd";
                            rep.AddMember(ndType, Transfer, &objrsd);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objrsd);
                            rep.AddMember(ndChildrenItem, objrsd, &objeventchildren);
                        }

                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
                        {
                            hl::json::Value objqd(hl::json::kObjectType);
                            Transfer = "qd";
                            rep.AddMember(ndType, Transfer, &objqd);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objqd);
                            rep.AddMember(ndChildrenItem, objqd, &objeventchildren);
                        }

                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
                        {
                            hl::json::Value objcd(hl::json::kObjectType);
                            Transfer = "cd";
                            rep.AddMember(ndType, Transfer, &objcd);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objcd);
                            rep.AddMember(ndChildrenItem, objcd, &objeventchildren);
                        }

                        /*
                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
                        {
                            hl::json::Value objattr(hl::json::kObjectType);
                            Transfer = "attr";
                            rep.AddMember(ndType, Transfer, &objattr);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objattr);
                            rep.AddMember(ndChildrenItem, objattr, &objeventchildren);
                        }*/

                    #ifdef _SUPPORT_INT_V3_
                        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
                        {
                            hl::json::Value objod(hl::json::kObjectType);
                            Transfer = "od";
                            rep.AddMember(ndType, Transfer, &objod);
                            Transfer = "#30A0F8";
                            rep.AddMember(ndColor, Transfer, &objod);
                            rep.AddMember(ndChildrenItem, objod, &objeventchildren);
                        }
                    #endif

                    }
                    rep.AddMember(ndChildren, objeventchildren, &objevent);

                    rep.AddMember(ndRecordColorItem, objevent, &arrRecordColor);
                }
                
                rep.AddMember(ndRecordColor, arrRecordColor, &ndNormalItem);
            }

            {
                hl::json::Value arrTypeFilter(hl::json::kArrayType);
                Transfer.clear();

                hl::json::Value objdefaultFilter(hl::json::kObjectType);
				hl::json::Value defaultArr(hl::json::kArrayType);
				rep.AddMember(ndTypeFilterTypeItem,0,&defaultArr);
				rep.AddMember(ndTypeFilterType ,defaultArr,&objdefaultFilter);			
                Transfer = "#48C840";
                rep.AddMember(ndColor, Transfer, &objdefaultFilter);
                rep.AddMember(ndTypeFilterItem, objdefaultFilter, &arrTypeFilter);

#ifdef _SUPPORT_INT_V3_
				if (CIntelligent::Instance()->HasChnSupportAiInt())
				{
					hl::json::Value objpdFilter(hl::json::kObjectType);
					hl::json::Value pdArr(hl::json::kArrayType);
					rep.AddMember(ndTypeFilterTypeItem,1,&pdArr);
					rep.AddMember(ndTypeFilterType ,pdArr,&objpdFilter);		
					Transfer = "#30A0F8";
					rep.AddMember(ndColor, Transfer, &objpdFilter);
					rep.AddMember(ndTypeFilterItem, objpdFilter, &arrTypeFilter);

				    if (!pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
                    {
                        hl::json::Value objvdFilter(hl::json::kObjectType);
    					hl::json::Value vdArr(hl::json::kArrayType);
    					rep.AddMember(ndTypeFilterTypeItem,2,&vdArr);
    					rep.AddMember(ndTypeFilterTypeItem,3,&vdArr);
    					rep.AddMember(ndTypeFilterType ,vdArr,&objvdFilter);	
    					Transfer = "#30A0F8";
    					rep.AddMember(ndColor, Transfer, &objvdFilter);
    					rep.AddMember(ndTypeFilterItem, objvdFilter, &arrTypeFilter);
                    }
				}
#endif				
                /*hl::json::Value objnonMotorFilter(hl::json::kObjectType);
                Transfer = "Non-motorized Vehicle";
                rep.AddMember(ndType, Transfer, &objnonMotorFilter);
                Transfer = "#30A0F8";
                rep.AddMember(ndColor, Transfer, &objnonMotorFilter);
                rep.AddMember(ndTypeFilterItem, objnonMotorFilter, &arrTypeFilter);
                */
                rep.AddMember(ndTypeFilter, arrTypeFilter, &ndNormalItem);
			}

            std::vector<std::string> TypeEnumString;
            
            TypeEnumString.push_back("pedestrian");
            TypeEnumString.push_back("vehicle");
            TypeEnumString.push_back("nonvehicle");
            TypeEnumString.push_back("nor");
            TypeEnumString.push_back("md");
            TypeEnumString.push_back("io");
            TypeEnumString.push_back("sd");
            TypeEnumString.push_back("od");
            TypeEnumString.push_back("manual");
            TypeEnumString.push_back("netbreak");
            TypeEnumString.push_back("pid");
            TypeEnumString.push_back("lcd");
            TypeEnumString.push_back("intrusion");
            TypeEnumString.push_back("enter");
            TypeEnumString.push_back("exit");
            TypeEnumString.push_back("sod");
            TypeEnumString.push_back("pdvd");
            TypeEnumString.push_back("multitype");
            TypeEnumString.push_back("fd");
            TypeEnumString.push_back("cc");
            TypeEnumString.push_back("attr");
            TypeEnumString.push_back("cd");
            TypeEnumString.push_back("qd");
            TypeEnumString.push_back("lpd");
            TypeEnumString.push_back("rsd");
#ifdef _SUPPORT_THERMAL_
			TypeEnumString.push_back("fire");
			TypeEnumString.push_back("temp_measure");
#endif
            rapidjson::Value arrTypeEnum(rapidjson::kArrayType);
            for (int i = 0; i < TypeEnumString.size(); i++)
            {
                hl::json::Value tmpstring;
                tmpstring.SetString(TypeEnumString[i], rep.GetDoc().GetAllocator());
                arrTypeEnum.PushBack(tmpstring, rep.GetDoc().GetAllocator());
            }
            rep.AddMember(ndTypeEnumArr, arrTypeEnum);
        }
        return rep.SetRespond(1);
    }

    void action_setRecordConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_RecordConfig);
    }

	void action_defaultRecordConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_DEFAULT, AST_RecordConfig);
    }

    void action_rangePlaybackPage(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
        return action_PlaybackPage(*v, handle, user_name, remoteip, ACTION_RANGE);
    }

    void action_searchRecord(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_GET == type && !UserManage::canPlayback(atoi(user_name.c_str()), -1))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE)
        {
            return rep.SetRespond(0, "The Device Not Support Record Playback!");
        }

        if (NULL == CFileManage::Instance())
        {
            DEBUG("AGENT", "m_pFileManager error!\n");
            return rep.SetRespond(0, "The Device Not Support Record Playback!");
        }

        string Transfer;
        ApiArrayNode ndChannelInfo("channel_info", 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfoItem("");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);

        vector<int> vcReqChs;
        if ((type != ACTION_RANGE) && !queryReceiveChannels(type, rep, ndChannelInfo, ndChannel, vcReqChs))
        {
            return;
        }

        ApiArrayNode ndRecord("record", 0, MAX_CHN_NUM);
        ApiArrayNode ndChnData("channel_data", 0, 10000);
        ApiObjectNode ndRecordItem("");
        ApiRangeNode<string> ndStartDate("start_date", 10, 10);
        ApiRangeNode<string> ndEndDate("end_date", 10, 10);
        ApiRangeNode<string> ndStartHour("start_time", 8, 8);
        ApiRangeNode<string> ndEndHour("end_time", 8, 8);
        ApiRangeNode<unsigned int> ndRecType("record_type", 0, 0xFFFFFFFF);
        ApiArrayNode ndRecExType("record_type_ex", 0, 4);
        ApiRangeNode<unsigned int> ndRecExTypeItem("", 0, 0xFFFFFFFF);
        ApiFixedNode<string, 7> ndsearch_type("search_type", list_of("Record")("Picture"), false, 0); 
        ApiRangeNode<unsigned int> ndSize("size", 0, 2147483647);
        ApiNode<bool> ndUnfinished("unfinished");
        ApiRangeNode<unsigned int> ndRecordId("record_id", 0, 0xFFFFFFFF);
        ApiRangeNode<int> ndDiskEventId("disk_event_id", 0, 255);

        ApiArrayNode ndSmartRegion("smart_region", 18, 18);
        ApiRangeNode<unsigned int> ndSmartRegionItem("", 0, 0xFFFFFFFF);
        ApiArrayNode ndRecordTypeArr("record_type_arr", 0, 64);
        bool bSupportNewRecType = false;
        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndChannel);
            rep.AddMemberRange(ndsearch_type);
            rep.AddMemberRange(ndStartDate, NULL, "The date format is MM/DD/YYYY");
            rep.AddMemberRange(ndEndDate, NULL, "The date format is MM/DD/YYYY");
            rep.AddMemberRange(ndStartHour, NULL, "The time format is hh:mm:ss");
            rep.AddMemberRange(ndEndHour, NULL, "The time format is hh:mm:ss");
            rep.AddMemberRange(ndRecType, NULL, "", "", AutoReply::MODE_R);
            rep.AddMemberRange(ndRecExType);
            rep.AddMemberRange(ndRecordId);
            rep.AddMemberRange(ndDiskEventId);
            rep.AddMemberRange(ndSize, NULL, "", "", AutoReply::MODE_R);
            rep.AddMemberRange(ndUnfinished, NULL, "", "", AutoReply::MODE_R);
            rep.AddMemberRange(ndRecordTypeArr);
        }
        else if (type == ACTION_GET)
        {
#ifdef _SUPPORT_NETHDD_
            HDD_STATE_E enState = HDDS_NONE;
            RS_S32 active = 0;
            RS_U64 u64TotalSize = 0, u64TotalTime = 0, u64FreeSpace = 0, u64FreeTime = 0;
            CHddManage::Instance()->GetHddStateInfo(0, &enState, &u64TotalSize, &u64TotalTime, &u64FreeSpace, &u64FreeTime, &active);

             
            if (!CHddManage::Instance()->CheckSdCard())
            {
                if (enState == HDDS_OK || enState == HDDS_FULL)
                {
#if defined(_SUPPORT_INT_V3_)
                    if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
                    {
                        if (AIDBEngine::self() != NULL)
                            AIDBEngine::self()->stop();
                        if (ACSDBEngine::self() != NULL)
                            ACSDBEngine::self()->stop();
                    }
#endif
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
                    CloudController::block();
#endif
                    CHddManage::Instance()->RemoveHdd();
                }
            }

#endif
            FSM_SEARCH_TYPE_S stSearchType;
            rs_memset_s(&stSearchType, sizeof(stSearchType), 0, sizeof(stSearchType));
            RS_U32 u32Channel = 0;
            int maxList = 0;
            int chIndex[MAX_CHN_NUM];
            rs_memset_s(chIndex, sizeof(chIndex), 0, sizeof(chIndex));
            int indexCount = 0;
            vector<int> vcChannel;

            for (int i = 0; i != (int)vcReqChs.size(); ++i)
            {
                if (vcReqChs[i] != -1)
                {
                    int ch = i;
                    if (ch >= 0 && ch < MAX_CHN_NUM)
                    {
                        if (!UserManage::canPlayback(atoi(user_name.c_str()), ch))
                        {
                            vcChannel.push_back(ch);
                            continue;
                        }

                        SET_BIT_UNINT(&u32Channel, ch);
                        chIndex[i] = indexCount + 1;
                        ++indexCount;
                    }
                }
            }

            stSearchType.u32Channel = u32Channel;

            int size = (int)vcChannel.size();

            if (size == 1 && indexCount == 0)
            {
                rep.SetRespond(0, "No permission!", "no_permission");
            }
            else
            {
                for (int i = 0; i != size; ++i)
                {
                    rep.AddChnPartFailedMember(ndChannel, vcChannel[i], "no_permission");
                }
            }

            RS_U8 time_year;
            RS_U8 time_month;
            RS_U8 time_day;
            RS_U8 time_hour;
            RS_U8 time_min;
            RS_U8 time_sec;

            bool bHasDate = false, bHasTime = false;

            if (rep.FindMember(ndStartDate, Transfer))
            {
                stringToDate(Transfer, time_year, time_month, time_day, 0);
                bHasDate = true;
            }

            if (rep.FindMember(ndStartHour, Transfer))
            {
                stringToTime(Transfer, time_hour, time_min, time_sec);
                bHasTime = true;
            }

            if (bHasDate && bHasTime)
            {
                if (!IsLegal(time_year + 2000, time_month, time_day, time_hour, time_min, time_sec))
                {
                    return rep.SetRespond(0, "Requested startTime error!");
                }

                stSearchType.stStart.year = time_year;
                stSearchType.stStart.month = time_month;
                stSearchType.stStart.day = time_day;
                stSearchType.stStart.hour = time_hour;
                stSearchType.stStart.minute = time_min;
                stSearchType.stStart.second = time_sec;
            }
            else
            {
                return rep.SetRespond(0, "Requested startTime error!");
            }

            bHasDate = bHasTime = false;

            if (rep.FindMember(ndEndDate, Transfer))
            {
                stringToDate(Transfer, time_year, time_month, time_day, 0);
                bHasDate = true;
            }
            if (rep.FindMember(ndEndHour, Transfer))
            {
                stringToTime(Transfer, time_hour, time_min, time_sec);
                bHasTime = true;
            }

            if (bHasDate && bHasTime)
            {
                if (!IsLegal(time_year + 2000, time_month, time_day, time_hour, time_min, time_sec))
                {
                    DEBUG("\033[1;32;47m [%s]<%d> endTime error :%4d-%2d-%2d %2d:%2d:%2d \033[0m\n", __FUNCTION__, __LINE__,
                          time_year + 2000, time_month, time_day, time_hour, time_min, time_sec); // green

                    return rep.SetRespond(0, "Requested endTime error!");
                }

                stSearchType.stEnd.year = time_year;
                stSearchType.stEnd.month = time_month;
                stSearchType.stEnd.day = time_day;
                stSearchType.stEnd.hour = time_hour;
                stSearchType.stEnd.minute = time_min;
                stSearchType.stEnd.second = time_sec;
            }
            else
            {
                return rep.SetRespond(0, "Requested endTime error!");
            }

            char timestr[128] = {0};
            char endtimestr[128] = {0};
            rs_sprintf_s(timestr, sizeof(timestr), "%d-%d-%d %d:%d:%d", stSearchType.stStart.year, stSearchType.stStart.month, stSearchType.stStart.day,
                         stSearchType.stStart.hour, stSearchType.stStart.minute, stSearchType.stStart.second);
            rs_sprintf_s(endtimestr, sizeof(endtimestr), "%d-%d-%d %d:%d:%d", stSearchType.stEnd.year, stSearchType.stEnd.month, stSearchType.stEnd.day,
                         stSearchType.stEnd.hour, stSearchType.stEnd.minute, stSearchType.stEnd.second);

            unsigned int tmp = 0;
            unsigned int u32ExTmp[4] = {0};
            unsigned char ExTypeFlag = 0;
            unsigned char ExTypeNum = 0;
            list<unsigned int> listExTmp;
            list<string> listType;
            bool bFind = false;
            const hl::json::Value &jvScheduleListArr = rep.FindMember(ndRecordTypeArr, bFind);
            if (bFind && jvScheduleListArr.IsArray())
            {
                bSupportNewRecType = true;
                if (jvScheduleListArr.Size() >= 1)
                {
                    stSearchType.u32RecordType = 0x0;

                    for (int i = 0; i < jvScheduleListArr.Size(); i++)
                    {
                        std::string typeString = jvScheduleListArr[i].GetString();
                        if (typeString == "all") // All
                            stSearchType.u32RecordType |= REC_ALL;
                        if (typeString == "nor") // Normal
                            stSearchType.u32RecordType |= REC_NORMAL;
                        if (typeString == "md") // Motion
                            stSearchType.u32RecordType |= REC_MDALARM;
                        if (typeString == "io") // IO
                            stSearchType.u32RecordType |= REC_IOALARM;
                        if (typeString == "lcd") // LCD
                            stSearchType.u32RecordType |= REC_SMART_PEALINE;
                        if (typeString == "sod") // SOD
                        {
                            stSearchType.u32RecordType |= REC_SMART_OSC;
                            stSearchType.u32RecordType |= REC_SMART_AVD;
                        }
                        if (typeString == "pid") // PID
                            stSearchType.u32RecordType |= REC_SMART_PEAAREA;
                        if (typeString == "pdvd") // PD&VD
                            stSearchType.u32RecordType |= REC_SMART_HD;
                        if (typeString == "multitype") // MULTITYPE
                        {
                            stSearchType.u32RecordType |= REC_SMART_MULTITYPE;
                        }
                        if (typeString == "fd") // FD
                            stSearchType.u32RecordType |= REC_SMART_FD;
                        if (typeString == "cc") // CC
                            stSearchType.u32RecordType |= REC_SMART_CC;
                        if (typeString == "netbreak") // Netbreak
                            stSearchType.u32RecordType |= REC_OFFLINEALARM;
                        if (typeString == "sd") // Sound Detection
                            stSearchType.u32RecordType |= REC_SOUND_ALARM;
                        if (typeString == "manual") 
                            stSearchType.u32RecordType |= REC_MANUAL;
                        if (typeString == "attr") // Attribute Detection
                            stSearchType.u32RecordType |= REC_FD_ATTRIBUTE;
                        if (typeString == "cd") // CD
                            stSearchType.u32RecordType |= REC_SMART_CD;
                        if (typeString == "qd") // QD
                            stSearchType.u32RecordType |= REC_SMART_QD;
                        if (typeString == "lpd") // LPD
                            stSearchType.u32RecordType |= REC_SMART_LPD;
                        if (typeString == "rsd") // RSD
                            stSearchType.u32RecordType |= REC_SMART_RSD;
                        if (typeString == "od") // OD
                            stSearchType.u32RecordType |= REC_VTALARM;
                        if (typeString == "fire") // Fire Detection
                            stSearchType.u32RecordType |= REC_THERMAL_FIREDET;
                        if (typeString == "temp_measure") // Measurement
                            stSearchType.u32RecordType |= REC_THERMAL_MEASURE;
                        if (typeString == "intrusion") // Intrusion
                            stSearchType.u32RecordType |= REC_INTRUSION;
                        if (typeString == "enter") // RegionEntrance
                            stSearchType.u32RecordType |= REC_REGION_ENTRANCE;
                        if (typeString == "exit") // RegionExiting
                            stSearchType.u32RecordType |= REC_REGION_EXITING;
                        /*                        
                        if (typeString == "pedestrian") // Pedestrian
                            stSearchType.u32RecordType |= REC_PERSON_SUB_ALARM;
                        if (typeString == "vehicle") // MotorVechicle
                            stSearchType.u32RecordType |= REC_VEHICLE_SUB_ALARM;
                        if (typeString == "nonvehicle") // Non-motorized Vehicle
                            stSearchType.u32RecordType |= REC_NONMOTOR_SUB_ALARM;*/
                    }
                }
                else
                {
                    
                    stSearchType.u32RecordType |= REC_ALL;
                }
            }
            else
            {
                if (rep.FindMember(ndRecExType, ndRecExTypeItem, listExTmp))
                {
                    for (BOOST_AUTO(ptr, listExTmp.begin()); ptr != listExTmp.end(); ptr++)
                    {
                        u32ExTmp[ExTypeNum] = *ptr;
                        if (u32ExTmp[ExTypeNum] == REC_ALL)
                        {
                            ExTypeFlag++;
                        }
                        ExTypeNum++;
                    }
                }

                if (rep.FindMember(ndRecType, tmp, NULL))
                {
                    if (AllRecord == tmp && ExTypeFlag == ExTypeNum)
                    {
                        stSearchType.u32RecordType = REC_ALL;
                    }
                    else
                    {
                        stSearchType.u32RecordType = 0x0;

                        for (unsigned char i = 0; i < 32; i++)
                        {
                            if (!(tmp & (static_cast<U32>(0x1) << i)))
                            {
                                continue;
                            }

                            switch (i)
                            {
                            case 0: // Normal
                                stSearchType.u32RecordType |= REC_NORMAL;
                                break;
                            case 1: // Motion
                                stSearchType.u32RecordType |= REC_MDALARM;
                                break;
                            case 2: // IO
                                stSearchType.u32RecordType |= REC_IOALARM;
                                break;
                            case 3: // LCD
                                stSearchType.u32RecordType |= REC_SMART_PEALINE;
                                break;
                            case 4: // AVD
                                stSearchType.u32RecordType |= REC_SMART_AVD;
                                break;
                            case 5: // SOD
                                stSearchType.u32RecordType |= REC_SMART_OSC;
                                break;
                            case 6: // PID
                                stSearchType.u32RecordType |= REC_SMART_PEAAREA;
                                break;
                            case 7: // PD&VD
                                stSearchType.u32RecordType |= REC_SMART_HD;
                                break;
                            case 8: // FD
                                stSearchType.u32RecordType |= REC_SMART_FD;
                                break;
                            case 9: // CC
                                stSearchType.u32RecordType |= REC_SMART_CC;
                                break;
                            case 10: // PIR
                                stSearchType.u32RecordType |= REC_PIRALARM;
                                break;
                            case 11: // Netbreak
                                stSearchType.u32RecordType |= REC_OFFLINEALARM;
                                break;
                            case 12: // Sound Detection
                                stSearchType.u32RecordType |= REC_SOUND_ALARM;
                                break;
                            case 13: 
                                stSearchType.u32RecordType |= REC_MANUAL;
                                break;
                            case 14: // Attribute Detection
                                stSearchType.u32RecordType |= REC_FD_ATTRIBUTE;
                                break;
                            case 15: // CD
                                stSearchType.u32RecordType |= REC_SMART_CD;
                                break;
                            case 16: // QD
                                stSearchType.u32RecordType |= REC_SMART_QD;
                                break;
                            case 17: // LPD
                                stSearchType.u32RecordType |= REC_SMART_LPD;
                                break;
                            case 18: // RSD
                                stSearchType.u32RecordType |= REC_SMART_RSD;
                                break;
                            case 23: // OD
                                stSearchType.u32RecordType |= REC_VTALARM;
                                break;
                            default:
                                break;
                            }
                        }

                        for (unsigned char i = 0; i < 4; i++)
                        {
                            if (i == 0)
                            {
                                for (unsigned char j = 0; j < 32; j++)
                                {
                                    if (!(u32ExTmp[i] & (static_cast<U32>(0x1) << j)))
                                    {
                                        continue;
                                    }

                                    switch (j)
                                    {
                                    case 0: // Fire Detection
                                        stSearchType.u32RecordType |= REC_THERMAL_FIREDET;
                                        break;
                                    case 1: // Measurement
                                        stSearchType.u32RecordType |= REC_THERMAL_MEASURE;
                                        break;
                                    case 2: // Intrusion
                                        stSearchType.u32RecordType |= REC_INTRUSION;
                                        break;
                                    case 3: // RegionEntrance
                                        stSearchType.u32RecordType |= REC_REGION_ENTRANCE;
                                        break;
                                    case 4: // RegionExiting
                                        stSearchType.u32RecordType |= REC_REGION_EXITING;
                                        break;
                                    case 9: // Pedestrian
                                        stSearchType.u32RecordType |= REC_PERSON_SUB_ALARM;
                                        break;
                                    case 10: // MotorVechicle
                                        stSearchType.u32RecordType |= REC_VEHICLE_SUB_ALARM;
                                        break;
                                    case 11: // Non-motorized Vehicle
                                        stSearchType.u32RecordType |= REC_NONMOTOR_SUB_ALARM;
                                        break;
                                    default:
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
                else
                {
                    return rep.SetRespond(0, "Requested RecType  error!");
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

#ifdef _SUPPORT_NETHDD_
            bool isAnyHddStatusOK = false;
            RS_U32 u32HddStatus[MAX_REC_HDD_NUM] = {0};
            CHddManage::Instance()->GetHddState((HDD_STATE_E *)u32HddStatus);
            for (int i = 0; i < MAX_REC_HDD_NUM; ++i)
            {
                if (((u32HddStatus[i] == HDDS_OK) || (u32HddStatus[i] == HDDS_FULL) || (u32HddStatus[i] == HDDS_RDONLY)) &&
                    (CHddManage::Instance()->GetValidHddNum() > 0))
                {
                    isAnyHddStatusOK = true;
                }
            }

            if (!isAnyHddStatusOK)
            {
                hl::json::Value arrChannel(hl::json::kArrayType);
                rep.AddMember(ndRecord, arrChannel);
                DEBUG("hdd is error status");
                return rep.SetRespond(1);
            }

#endif

            RS_S32 total_num = 0;
            RS_S32 s32TmpFsmFd = -1;
            rec_output_event_t output_event;
            rs_memset_s(&output_event, sizeof(output_event), 0, sizeof(output_event));

            s32TmpFsmFd = CFileManage::Instance()->FSM_StartTimeSearchForEvent(&stSearchType, &output_event);

            if (s32TmpFsmFd < 0)
            {
                return rep.SetRespond(0, "Search failed!", "search_failed", 500);
            }
            else
            {
                bool isSmartSearch = false;

                if (pIpcJParmManage().getFuncSwitch()->MotionSearchFlag)
                {
                    list<unsigned int> lstSmartRegion;

                    if (rep.FindMember(ndSmartRegion, ndSmartRegionItem, lstSmartRegion))
                    {
                        isSmartSearch = true;
                        mo_area_t area = {};
#ifdef _SUPPORT_MOTIONSEARCH_
                        MotionSearch::Instance()->deSmartRegion(lstSmartRegion, area);
#endif
                        CFileManage::Instance()->FSM_AddAreaFilter(s32TmpFsmFd, area, &output_event);
                    }
                }
                maxList = ndChnData.GetMaxSize();
                total_num = output_event.event_nums;

                if (total_num > maxList)
                {
                    rep.AddMember(ndUnfinished, 1);
                }

                int account = 0;
                account = ((total_num < maxList) ? total_num : maxList);

                vector<vector<int>> vvDataIndex;
                vvDataIndex.resize(indexCount);

                for (int j = 0; j != account; ++j)
                {
                    int ch = output_event.buf[j].chn;
                    int index = chIndex[ch];

                    if (index > 0)
                    {
                        vvDataIndex[index - 1].push_back(j);
                    }
                }

                hl::json::Value arrChannel(hl::json::kArrayType);

                for (int k = 0; k != indexCount; ++k)
                {
                    if (vvDataIndex[k].size() <= 0)
                    {
                        continue;
                    }

                    hl::json::Value arrData(hl::json::kArrayType);

                    for (vector<int>::const_iterator iter = vvDataIndex[k].begin(); iter != vvDataIndex[k].end(); ++iter)
                    {
                        if (*iter < 0 || *iter >= account)
                        {
                            continue;
                        }

                        if (!(stSearchType.u32RecordType & output_event.buf[*iter].rec_type))
                        {
                            continue;
                        }

                        hl::json::Value obj(hl::json::kObjectType);

                        rep.AddMember(ndChannel, output_event.buf[*iter].chn, &obj);
                        std::vector<std::string> recTypeString;
                        unsigned int tmpType = 0;
                        unsigned int tmpExType[4] = {0};
                         
                        
                        if ((output_event.buf[*iter].rec_type & REC_NORMAL) && (stSearchType.u32RecordType & REC_NORMAL))
                        {
                            tmpType = NormalRecord;
                            recTypeString.push_back("nor");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_MDALARM) && (stSearchType.u32RecordType & REC_MDALARM))
                        {
                            tmpType = MotionRecord;
                            recTypeString.push_back("md");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_IOALARM) && (stSearchType.u32RecordType & REC_IOALARM))
                        {
                            tmpType = IORecord;
                            recTypeString.push_back("io");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_THERMAL_FIREDET) && (stSearchType.u32RecordType & REC_THERMAL_FIREDET))
                        {
                            tmpExType[0] = FireDetRecord;
                            recTypeString.push_back("fire");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_THERMAL_MEASURE) && (stSearchType.u32RecordType & REC_THERMAL_MEASURE))
                        {
                            tmpExType[0] = MeasureRecord;
                            recTypeString.push_back("temp_measure");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SMART_PEALINE) && (stSearchType.u32RecordType & REC_SMART_PEALINE))
                        {
                            tmpType = AllIntelliRec;        
                            recTypeString.push_back("lcd"); 
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SMART_OSC) && (stSearchType.u32RecordType & REC_SMART_OSC))
                        {
                            tmpType = AllIntelliRec;
                            recTypeString.push_back("sod");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SMART_PEAAREA) && (stSearchType.u32RecordType & REC_SMART_PEAAREA))
                        {
                            tmpType = AllIntelliRec;
                            recTypeString.push_back("pid");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SMART_HD) && (stSearchType.u32RecordType & REC_SMART_HD))
                        {
                            tmpType = AllIntelliRec;
                            recTypeString.push_back("pdvd");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SMART_MULTITYPE) && (stSearchType.u32RecordType & REC_SMART_MULTITYPE))
                        {
                            tmpType = AllIntelliRec;
                            recTypeString.push_back("multitype");
                        }

                        if ((output_event.buf[*iter].rec_type & REC_SMART_FD) && (stSearchType.u32RecordType & REC_SMART_FD))
                        {
                            tmpType = AllIntelliRec;
                            recTypeString.push_back("fd");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SMART_CC) && (stSearchType.u32RecordType & REC_SMART_CC))
                        {
                            tmpType = AllIntelliRec;
                            recTypeString.push_back("cc");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SMART_CD) && (stSearchType.u32RecordType & REC_SMART_CD))
                        {
                            tmpType = AllIntelliRec;
                            recTypeString.push_back("cd");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SMART_QD) && (stSearchType.u32RecordType & REC_SMART_QD))
                        {
                            tmpType = AllIntelliRec;
                            recTypeString.push_back("qd");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SMART_LPD) && (stSearchType.u32RecordType & REC_SMART_LPD))
                        {
                            tmpType = AllIntelliRec;
                            recTypeString.push_back("lpd");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SMART_RSD) && (stSearchType.u32RecordType & REC_SMART_RSD))
                        {
                            tmpType = AllIntelliRec;
                            recTypeString.push_back("rsd");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_SOUND_ALARM) && (stSearchType.u32RecordType & REC_SOUND_ALARM))
                        {
                            tmpType = SoundAlarmRecord;
                            recTypeString.push_back("sd");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_OFFLINEALARM) && (stSearchType.u32RecordType & REC_OFFLINEALARM))
                        {
                            tmpType = NetbreakRecord;
                            recTypeString.push_back("netbreak");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_VTALARM) && (stSearchType.u32RecordType & REC_VTALARM))
                        {
                            tmpType = OdAlarmRecord;
                            recTypeString.push_back("od");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_FD_ATTRIBUTE) && (stSearchType.u32RecordType & REC_FD_ATTRIBUTE))
                        {
                            tmpType = FDAttrRecord;
                            recTypeString.push_back("attr");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_INTRUSION) && (stSearchType.u32RecordType & REC_INTRUSION))
                        {
                            tmpExType[0] = IntrusionRecord;
                            recTypeString.push_back("intrusion");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_REGION_ENTRANCE) && (stSearchType.u32RecordType & REC_REGION_ENTRANCE))
                        {
                            tmpExType[0] = RegionEntranceRecord;
                            recTypeString.push_back("enter");
                        }
                        if ((output_event.buf[*iter].rec_type & REC_REGION_EXITING) && (stSearchType.u32RecordType & REC_REGION_EXITING))
                        {
                            tmpExType[0] = RegionExitingRecord;
                            recTypeString.push_back("exit");
                        }

                         
                        if(recTypeString.size() != 0) 
                        {
                            if((output_event.buf[*iter].rec_type & REC_PERSON_SUB_ALARM))
                            {
                                tmpExType[0] = PedestrianRecord;
                                recTypeString.insert(recTypeString.begin(), "pedestrian");
                            }
                            if ((output_event.buf[*iter].rec_type & REC_VEHICLE_SUB_ALARM))
                            {
                                tmpExType[0] = MotorVehicleRecord;
                                recTypeString.insert(recTypeString.begin(), "vehicle");
                            }
                            if ((output_event.buf[*iter].rec_type & REC_NONMOTOR_SUB_ALARM))
                            {
                                tmpExType[0] = NonmotorizedRecord;
                                recTypeString.insert(recTypeString.begin(), "nonvehicle");
                            }
                        }

                        if (isSmartSearch)
                        {
                            tmpType = (static_cast<U32>(0x1) << 19);
                        }

                        if (bSupportNewRecType)
                        {
                            rapidjson::Value recTypeArray(rapidjson::kArrayType);
                            for (int i = 0; i < (int)recTypeString.size(); i++)
                            {
                                hl::json::Value tmpstring;
                                tmpstring.SetString(recTypeString[i], rep.GetDoc().GetAllocator());
                                recTypeArray.PushBack(tmpstring, rep.GetDoc().GetAllocator());
                            }
                            rep.AddMember(ndRecordTypeArr, recTypeArray, &obj);
                        }
                        else
                        {
                            rep.AddMember(ndRecType, tmpType, &obj);
                            hl::json::Value RecExType(hl::json::kArrayType);
                            for (int j = 0; j < ExTypeNum; j++)
                            {
                                rep.AddMember(ndRecExTypeItem, tmpExType[j], &RecExType);
                            }
                            rep.AddMember(ndRecExType, ndRecExTypeItem, RecExType, &obj);
                        }
                        if (dateToString(Transfer, output_event.buf[*iter].start_time.year,
                                         output_event.buf[*iter].start_time.month, output_event.buf[*iter].start_time.day, 0))
                        {
                            rep.AddMember(ndStartDate, Transfer, &obj);
                        }

                        if (timeToString(Transfer, output_event.buf[*iter].start_time.hour,
                                         output_event.buf[*iter].start_time.minute, output_event.buf[*iter].start_time.second))
                        {
                            rep.AddMember(ndStartHour, Transfer, &obj);
                        }

                        if (dateToString(Transfer, output_event.buf[*iter].end_time.year,
                                         output_event.buf[*iter].end_time.month, output_event.buf[*iter].end_time.day, 0))
                        {
                            rep.AddMember(ndEndDate, Transfer, &obj);
                        }

                        if (timeToString(Transfer, output_event.buf[*iter].end_time.hour,
                                         output_event.buf[*iter].end_time.minute, output_event.buf[*iter].end_time.second))
                        {
                            rep.AddMember(ndEndHour, Transfer, &obj);
                        }

                        rep.AddMember(ndRecordId, output_event.buf[*iter].record_id, &obj);
                        rep.AddMember(ndDiskEventId, output_event.buf[*iter].disk_event_id, &obj);
                        rep.AddMember(ndSize, output_event.buf[*iter].file_size, &obj);
                        rep.AddMember(ndRecordItem, obj, &arrData);
                    }

                    rep.AddMember(ndChnData, arrData, &arrChannel);
                }

                rep.AddMember(ndRecord, arrChannel);
                CFileManage::Instance()->FSM_StopRecSearch(s32TmpFsmFd);
            }
        }
    }

    void action_rangeSearchRecord(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
        return action_searchRecord(*v, handle, user_name, remoteip, ACTION_RANGE);
    }

    void action_getSearchRecord(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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
        return action_searchRecord(*v, handle, user_name, remoteip, ACTION_GET);
    }

    void action_searchMonth(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_GET == type && !UserManage::canPlayback(atoi(user_name.c_str()), -1))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE)
        {
            return rep.SetRespond(0, "The Device Not Support Record Playback!");
        }

        if (NULL == CFileManage::Instance())
        {
            DEBUG("AGENT", "m_pFileManager error!\n");
            return rep.SetRespond(0, "m_pFileManager error!");
        }

        ApiFixedNode<string, MAX_CHN_NUM> ndChannelArray("channel");
        initChannelNode(ndChannelArray, 0, MAX_CHN_NUM);

        ApiRangeNode<int> ndIsHasRecItem("", 0, 1);
        ApiRangeNode<int> ndRecordTypeItem("", 0, 3); 
        ApiRangeNode<string> ndStartDate("start_date", 10, 10);
        ApiArrayNode ndIsHasRec("is_has_rec", 0, 31);
        ApiArrayNode ndRecordType("record_type", 0, 31);
        ApiFixedNode<string, 14> ndSearchType("search_type", list_of("Record")("Picture")("RecordTag")("FD")("PVD")("PidLcd")("Repeat")("FaceAttendance")("LicensePlate")("Lcd")("Intrusion")("RegionEntrance")("RegionExiting")("MultiType"),
                                              list_of(0)(1)(2)(3)(4)(5)(6)(7)(8)(9)(10)(11)(12)(13));

        string Transfer;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndChannelArray);
            rep.AddMemberRange(ndStartDate, NULL, "The date format is MM/DD/YYYY");
            hl::json::Value &item1 = rep.AddMemberRange(ndIsHasRec);
            rep.AddItemsMemberRange(ndIsHasRecItem, &item1);
            hl::json::Value &item2 = rep.AddMemberRange(ndRecordType);
            rep.AddItemsMemberRange(ndRecordTypeItem, &item2);
            rep.AddMemberRange(ndSearchType);
        }
        else if (type == ACTION_GET)
        {
            RS_U64 u64DayBitMapUsedInfo[MAX_HALF_HOUR] = {0};
            FSM_SEARCH_TYPE_S stSearchRecFileType;

            rs_memset_s(&stSearchRecFileType, sizeof(FSM_SEARCH_TYPE_S), 0, sizeof(FSM_SEARCH_TYPE_S));
            int searchType = 0;
            int nValue;
            if (rep.FindMember(ndSearchType, nValue))
            {
                searchType = nValue;
            }
            else
            {
                return rep.SetRespond(0, "Requested search type error!");
            }

            quint32 typeFlags = 0;
            if (searchType > 2)
            {
                switch (searchType)
                {
                case 3:
                case 6:
                case 7:
                    sg_set_bit(&typeFlags, ACPT_Face);
                    break;
                case 4:
                    sg_set_bit(&typeFlags, ACPT_HumanBody);
                    sg_set_bit(&typeFlags, ACPT_Vehicle);
                    sg_set_bit(&typeFlags, ACPT_NonVehicle);
                    break;
                case 5:
                    sg_set_bit(&typeFlags, ACPT_PIDHumanBody);
                    sg_set_bit(&typeFlags, ACPT_PIDVehicle);
                    sg_set_bit(&typeFlags, ACPT_PIDNonVehicle);
                    sg_set_bit(&typeFlags, ACPT_LCDHumanBody);
                    sg_set_bit(&typeFlags, ACPT_LCDVehicle);
                    sg_set_bit(&typeFlags, ACPT_LCDNonVehicle);
                    break;
                case 8:
                    sg_set_bit(&typeFlags, ACPT_LicensePlate);
                    break;
                case 9:
                    sg_set_bit(&typeFlags, ACPT_LCDHumanBody);
                    sg_set_bit(&typeFlags, ACPT_LCDVehicle);
                    sg_set_bit(&typeFlags, ACPT_LCDNonVehicle);
                    break;
                case 10:
                    sg_set_bit(&typeFlags, ACPT_IntrusionHumanBody);
                    sg_set_bit(&typeFlags, ACPT_IntrusionVehicle);
                    sg_set_bit(&typeFlags, ACPT_IntrusionNonVehicle);
                    break;
                case 11:
                    sg_set_bit(&typeFlags, ACPT_RegionEntranceHumanBody);
                    sg_set_bit(&typeFlags, ACPT_RegionEntranceVehicle);
                    sg_set_bit(&typeFlags, ACPT_RegionEntranceVehicle);
                    break;
                case 12:
                    sg_set_bit(&typeFlags, ACPT_RegionExitingHumanBody);
                    sg_set_bit(&typeFlags, ACPT_RegionExitingVehicle);
                    sg_set_bit(&typeFlags, ACPT_RegionExitingNonVehicle);
                    break;
                case 13:
                    sg_set_bit(&typeFlags, ACPT_MULTITYPE);
                    break;
                default:
                    typeFlags = 0;
                    break;
                }
            }
            SGBitArray chnFlags;
            int chnCnt = MAX_CHN_NUM;
            {
                chnFlags.fill(chnCnt, true);
            }

            DateTime_t tmpStartDate;
            if (rep.FindMember(ndStartDate, Transfer) && stringToDate(Transfer, tmpStartDate.year, tmpStartDate.month, tmpStartDate.day, 0))
            {
                if (!IsLegalDate(tmpStartDate.year + 2000, tmpStartDate.month, tmpStartDate.day))
                {
                    return rep.SetRespond(0, "Requested Start Date error!");
                }

                stSearchRecFileType.u32RecordType = REC_ALL;
                stSearchRecFileType.stStart.year = tmpStartDate.year;
                stSearchRecFileType.stStart.month = tmpStartDate.month;
                stSearchRecFileType.stStart.day = 1;
                stSearchRecFileType.stStart.hour = 0;
                stSearchRecFileType.stStart.minute = 0;
                stSearchRecFileType.stStart.second = 0;
                stSearchRecFileType.stEnd.year = tmpStartDate.year;
                stSearchRecFileType.stEnd.month = tmpStartDate.month;
                stSearchRecFileType.stEnd.day = 2;
                stSearchRecFileType.stEnd.hour = 0;
                stSearchRecFileType.stEnd.minute = 0;
                stSearchRecFileType.stEnd.second = 0;
                stSearchRecFileType.s32DiskgroupNum = 0;

                for (int i = 0; i < MAX_CHN_NUM; ++i)
                {
                    SET_BIT_UNINT(&stSearchRecFileType.u32Channel, i);
                }

                SGVector<int> overview;
                if (searchType <= 2)
                {
                    RS_S32 as32StartMonth = CFileManage::Instance()->FSM_StartMonthSearch(&stSearchRecFileType, u64DayBitMapUsedInfo, searchType);
                    if (as32StartMonth < 0)
                    {
                        return rep.SetRespond(0, "Data search failed!", "search_failed", 500);
                    }

                    CFileManage::Instance()->FSM_StopRecSearch(as32StartMonth);
                }
#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
                else if (AIDBEngine::self())
                {
                    SGDate firstDay(tmpStartDate.year + 2000, tmpStartDate.month, 1);
                    int daysCnt = firstDay.daysInMonth();
                    qint64 startSec = SGDateTime(firstDay, SGTime(0, 0, 0), SG::UTC).toTime_t();
                    SGVector<qint64> startSecs(daysCnt + 1);
                    for (int di = 0; di < daysCnt + 1; di++)
                    {
                        startSecs[di] = startSec + di * 86400;
                    }
                    overview = AIDBEngine::self()->getLogOverview(startSecs, chnFlags, typeFlags);
                }
#endif

                hl::json::Value arrHasRec(hl::json::kArrayType);
                hl::json::Value arrRecType(hl::json::kArrayType);
                if (searchType <= 2)
                {
                    for (int i = 0; i < MAX_MONTH_DAY; i++)
                    {
                        if (!(u64DayBitMapUsedInfo[i] & REC_ALL))
                        {
                            rep.AddMember(ndIsHasRecItem, 0, &arrHasRec);
                            rep.AddMember(ndRecordTypeItem, SRFS_NONE, &arrRecType);
                        }
                        else if ((u64DayBitMapUsedInfo[i] & REC_ALL_ALARM) && (u64DayBitMapUsedInfo[i] & 0x1))
                        {
                            rep.AddMember(ndIsHasRecItem, 1, &arrHasRec);
                            rep.AddMember(ndRecordTypeItem, SRFS_BOTH, &arrRecType);
                        }
                        else if ((u64DayBitMapUsedInfo[i] & REC_ALL_ALARM))
                        {
                            rep.AddMember(ndIsHasRecItem, 1, &arrHasRec);
                            rep.AddMember(ndRecordTypeItem, SRFS_ALARM, &arrRecType);
                        }
                        else if ((u64DayBitMapUsedInfo[i] & 0x1))
                        {
                            rep.AddMember(ndIsHasRecItem, 1, &arrHasRec);
                            rep.AddMember(ndRecordTypeItem, SRFS_NORMAL, &arrRecType);
                        }
                    }
                }
                else
                {
                    for (int index = 0; index < overview.size(); index++)
                    {
                        if (overview[index] > 0)
                        {
                            rep.AddMember(ndIsHasRecItem, 1, &arrHasRec);
                            rep.AddMember(ndRecordTypeItem, 3, &arrRecType);
                        }
                        else
                        {
                            rep.AddMember(ndIsHasRecItem, 0, &arrHasRec);
                            rep.AddMember(ndRecordTypeItem, 0, &arrRecType);
                        }
                    }
                }

                rep.AddMember(ndIsHasRec, ndIsHasRecItem, arrHasRec);
                rep.AddMember(ndRecordType, ndRecordTypeItem, arrRecType);
            }
            else
            {
                return rep.SetRespond(0, "Requested Start Date error!");
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeSearchMonth(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_MonthSearch);
    }

    void action_getSearchMonth(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_MonthSearch);
    }

    /*reboot immediately*/
    void *RestartMachineEntry(void *para)
    {
#ifdef _SUPPORT_STRESSTEST_
        Stresstest::Instance()->StressStop(); 
#endif

        REBOOT_RES_CODE tres = REBOOT_CODE_UNDEF;

        prctl(PR_SET_NAME, (unsigned long)"HttpApi RestartMachineEntry", 0, 0, 0);
        tres = *(REBOOT_RES_CODE *)(&para);

        ALARM_INFO_S stAlarmInfo;
        rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
        stAlarmInfo.AlarmType = DEVSTATUS_REPORT_E;
        stAlarmInfo.RebootResCode = REBOOT_CODE_UNDEF;

        if (tres >= REBOOT_CODE_UNDEF && tres <= REBOOT_CODE_MAX)
        {
            stAlarmInfo.RebootResCode = tres;
        }

		newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
        DEBUG("\033[1;31;40m<%s>(%d)==== save all param!!!	\033[0m\n", __func__, __LINE__);

#if defined(_SDK_SC30KD_64M_)
        pSessionManage()->setDevReboot(1);

        MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
        SAVE_JSON_PARAME(pIpcJParmManage(), SAVE_PARAM_ALL, MainThread::blocked_restart_callback);

        while (MainThread::Instance()->m_bBlockedRestart)
        {
            usleep(100);
        }
#endif

        DEBUG("\033[1;31;40m<%s>(%d)==== device reboot!!!	\033[0m\n", __func__, __LINE__);
        pCMainThread()->DelayRebootSystem(3);
        return NULL;
    }

    void action_searchPicture(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE)
        {
            return rep.SetRespond(0, "The Device Not Support Record Playback!");
        }

        if (NULL == CFileManage::Instance())
        {
            DEBUG("AGENT", "m_pFileManager error!\n");
            return rep.SetRespond(0, "m_pFileManager error!");
        }

        string Transfer;
        int nValue = 0;

        ApiFixedNode<string, MAX_CHN_NUM> ndChannelArray("channel");
        initChannelNode(ndChannelArray, 0, MAX_CHN_NUM);

        ApiRangeNode<string> ndStartDate("start_date", 10, 10);
        ApiRangeNode<string> ndEndDate("end_date", 10, 10);
        ApiRangeNode<string> ndStartTime("start_time", 8, 8);
        ApiRangeNode<string> ndEndTime("end_time", 8, 8);
        ApiRangeNode<int> ndPicWidth("pic_width", 0, 65535);
        ApiRangeNode<int> ndPicHeight("pic_height", 0, 65535);
        ApiRangeNode<int> ndPicSort("pic_sort", 0, 1);                                                
        ApiRangeNode<unsigned int> ndRecordType("record_type", 0, 0x7FFFFFF);                         // 0x7FFFF
        ApiFixedNode<string, 7> ndsearch_type("search_type", list_of("Record")("Picture"), false, 0); 
        ApiRangeNode<string> ndPicInfo("pic_info", 0, 128);
        ApiRangeNode<string> ndMsgType("msg_type", 0, 128);

        ApiObjectNode ndObjectItem("");
        ApiArrayNode ndAllPicInfo("all_pic_info", 0, 5000);
        ApiRangeNode<int> ndAllPicNum("all_pic_num", 0, 5000);

        ApiObjectNode ndPicture("picture");
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<string> ndTime("time", 19, 19); // yy/MM/dd hh:mm:ss
        ApiRangeNode<string> ndImage("image", 0, 1024 * 1024);
        ApiNode<bool> ndOverLoad("overload"); 
        ApiArrayNode ndRecordTypeArr("record_type_arr", 0, 64);

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndStartDate, NULL, "The date format is MM/DD/YYYY");
            rep.AddMemberRange(ndEndDate, NULL, "The date format is MM/DD/YYYY");
            rep.AddMemberRange(ndStartTime, NULL, "The time format is hh:mm:ss");
            rep.AddMemberRange(ndEndTime, NULL, "The time format is hh:mm:ss");
            rep.AddMemberRange(ndPicWidth);
            rep.AddMemberRange(ndPicHeight);
            rep.AddMemberRange(ndPicSort);
            rep.AddMemberRange(ndRecordType);
            rep.AddMemberRange(ndPicInfo);
            rep.AddMemberRange(ndAllPicNum);
            rep.AddMemberRange(ndAllPicInfo);
            rep.AddMemberRange(ndOverLoad);
            rep.AddMemberRange(ndRecordTypeArr);
            hl::json::Value &objPic = rep.AddMemberRange(ndPicture);
            rep.AddItemsMemberRange(ndChannel, &objPic);
            rep.AddItemsMemberRange(ndTime, &objPic);
            rep.AddItemsMemberRange(ndImage, &objPic);
        }
        else if (type == ACTION_GET)
        {
             
            int tmpSort = 0;
            bool btmpHasHdd = false;
            int tmpPicWidth = 0, tmpPicHeight = 0;
            unsigned int u32CurHddState[MAX_REC_HDD_NUM]{};
            CHddManage::Instance()->GetHddState((HDD_STATE_E *)u32CurHddState);

            for (int i = 0; i < MAX_REC_HDD_NUM; i++)
            {
                if ((HDDS_OK == u32CurHddState[i]) || (HDDS_FULL == u32CurHddState[i]) ||
                    (HDDS_RDONLY == u32CurHddState[i]))
                {
                    btmpHasHdd = RS_TRUE;
                    break;
                }
            }

            if (!btmpHasHdd)
            {
                return rep.SetRespond(0, "search_failed");
            }

            FSM_SEARCH_TYPE_S sttmpSearchType;
            rs_memset_s(&sttmpSearchType, sizeof(sttmpSearchType), 0, sizeof(sttmpSearchType));

            sttmpSearchType.u32RecordType = 0;

            bool bFind = false;
            const hl::json::Value &jvScheduleListArr = rep.FindMember(ndRecordTypeArr, bFind);
            if (bFind && jvScheduleListArr.IsArray())
            {
                if (jvScheduleListArr.Size() >= 1)
                {
                    for (int i = 0; i < jvScheduleListArr.Size(); i++)
                    {
                        std::string typeString = jvScheduleListArr[i].GetString();
                        if (typeString == "normal")
                            sttmpSearchType.u32RecordType |= PIC_NORMAL;
                        if (typeString == "motion")
                            sttmpSearchType.u32RecordType |= PIC_MDALARM;
						 if(typeString == "io")
                            sttmpSearchType.u32RecordType |= PIC_IOALARM;
                    }
                }
            }
            else
            {
                if (rep.FindMember(ndRecordType, nValue))
                {
                    for (int j = 0; j < 32; ++j)
                    {
                        if (0 != (nValue & (static_cast<U32>(1) << j)))
                        {
                            switch ((static_cast<U32>(1) << j))
                            {
                            case REC_NORMAL:
                                sttmpSearchType.u32RecordType |= PIC_NORMAL;
                                break;
                            case REC_MDALARM:
                                sttmpSearchType.u32RecordType |= PIC_MDALARM;
                                break;
                            case REC_IOALARM:
                                sttmpSearchType.u32RecordType |= PIC_IOALARM;
                                break;
                            case REC_PIRALARM:
                                sttmpSearchType.u32RecordType |= PIC_PIRALARM;
                                break;
                            case REC_SOUND_ALARM:
                                sttmpSearchType.u32RecordType |= PIC_SOUND_ALARM;
                                break;
                            case REC_MANUAL:
                                sttmpSearchType.u32RecordType |= PIC_MANUAL;
                                break;
                            default:
                                break;
                            }
                        }
                    }
                }
            }

            if (rep.FindMember(ndPicSort, nValue))
                tmpSort = nValue;

            if (rep.FindMember(ndPicWidth, nValue))
                tmpPicWidth = nValue;

            if (rep.FindMember(ndPicHeight, nValue))
                tmpPicHeight = nValue;

            if (rep.FindMember(ndPicInfo, Transfer))
            {
                string tmpStr = Transfer;
                if (tmpStr.empty())
                {
                    return rep.SetRespond(0);
                }

                if (rep.FindMember(ndMsgType, Transfer))
                {
                    rep.AddMember(ndMsgType, Transfer);
                }

                SharedCArray decPicInfo;
                uchar *pucDataBuf = (uchar *)memalign(512, PICTURE_WRITE_BUFFER);
                if (pucDataBuf == NULL)
                {
                    return rep.SetRespond(0, "search_failed");
                }

                SGVector<char> vttmpDataBuf(PICTURE_WRITE_BUFFER, 0);
                RS_S32 s32tmpOffset;

                AiTools::base64Decode(decPicInfo, tmpStr.c_str(), tmpStr.length());
                output_pic_t *pPicData = (output_pic_t *)decPicInfo.data();

                
                int s32tmpRdFd = rfs_read_start(0);
                if (s32tmpRdFd < 0)
                {
                    free(pucDataBuf);
                    return rep.SetRespond(0, "search_failed");
                }

                if (rfs_read_pic_for_backup(s32tmpRdFd, pPicData, pucDataBuf, PICTURE_WRITE_BUFFER, &s32tmpOffset) <= 0)
                {
                    free(pucDataBuf);
                    rfs_read_stop(s32tmpRdFd);
                    return rep.SetRespond(0, "search_failed");
                }

                RSFrameHead *psttmpFrameHead = (RSFrameHead *)(pucDataBuf + s32tmpOffset);
                uchar *puctmpFrameData = pucDataBuf + s32tmpOffset + sizeof(RSFrameHead);
                if (RSFrameTag != psttmpFrameHead->FrameTag)
                {
                    free(pucDataBuf);
                    rfs_read_stop(s32tmpRdFd);
                    return rep.SetRespond(0, "search_failed");
                }

                int itmpPicBytes = 0;
                char *pctmpPicBuf = vttmpDataBuf.data();
                if (0 != tmpPicWidth && 0 != tmpPicHeight)
                {
                    SHOW_NOT_IMPLE_FUNC;
                }
                else
                {
                    rs_memcpy_s(pctmpPicBuf, psttmpFrameHead->FrameSize, puctmpFrameData, psttmpFrameHead->FrameSize);

                    itmpPicBytes = psttmpFrameHead->FrameSize;
                }

                hl::json::Value objPic(hl::json::kObjectType);
                rep.AddMember(ndChannel, pPicData->chn, &objPic);

                char buf[32];
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));

                rs_sprintf_s(buf, sizeof(buf), "%04d/%02d/%02d %02d:%02d:%02d",
                             pPicData->time.year + 2000, pPicData->time.month, pPicData->time.day,
                             pPicData->time.hour, pPicData->time.minute, pPicData->time.second);

                Transfer = buf;
                rep.AddMember(ndTime, Transfer, &objPic);

                SharedCArray vttmpImgEnc = AiTools::base64Encode(pctmpPicBuf, itmpPicBytes);
                if (vttmpImgEnc.isEmpty())
                {
                    free(pucDataBuf);
                    rfs_read_stop(s32tmpRdFd);
                    return rep.SetRespond(0);
                }
                Transfer = vttmpImgEnc.data();
                rep.AddMember(ndImage, Transfer, &objPic);
                rep.AddMember(ndPicture, objPic);

                rfs_read_stop(s32tmpRdFd);
                free(pucDataBuf);
            }
            else 
            {
                bool bHasStartDate = false, bHasEndDate = false, bHasStartTime = false, bHasEndTime = false;
                DateTime_t tmpStartDate, tmpEndDate;

                bool bFind = false;
                const hl::json::Value &arrChannel = rep.FindMember(ndChannelArray, bFind);
                if (bFind && arrChannel.IsArray())
                {
                    int ch = -1;
                    int len = arrChannel.Size();
                    for (int i = 0; i != len; ++i)
                    {
                        if (arrChannel[i].IsString() && ndChannelArray.GetSrcValue(arrChannel[i].GetString(), ch))
                            SET_BIT_UNINT(&sttmpSearchType.u32Channel, ch);
                    }
                }

                if (rep.FindMember(ndStartDate, Transfer))
                {
                    stringToDate(Transfer, tmpStartDate.year, tmpStartDate.month, tmpStartDate.day, 0);
                    bHasStartDate = true;
                }
                if (rep.FindMember(ndStartTime, Transfer))
                {
                    stringToTime(Transfer, tmpStartDate.hour, tmpStartDate.minute, tmpStartDate.second);
                    bHasStartTime = true;
                }

                if (rep.FindMember(ndEndDate, Transfer))
                {
                    stringToDate(Transfer, tmpEndDate.year, tmpEndDate.month, tmpEndDate.day, 0);
                    bHasEndDate = true;
                }
                if (rep.FindMember(ndEndTime, Transfer))
                {
                    stringToTime(Transfer, tmpEndDate.hour, tmpEndDate.minute, tmpEndDate.second);
                    bHasEndTime = true;
                }

                if (bHasStartDate && bHasStartTime && bHasEndDate && bHasEndTime)
                {
                    if (!IsLegal(tmpStartDate.year + 2000, tmpStartDate.month, tmpStartDate.day, tmpStartDate.hour, tmpStartDate.minute, tmpStartDate.second))
                    {
                        DEBUG("\033[1;32;47m [%s]<%d> startTime error :%4d-%2d-%2d %2d:%2d:%2d \033[0m\n", __FUNCTION__, __LINE__,
                              tmpStartDate.year + 2000, tmpStartDate.month, tmpStartDate.day, tmpStartDate.hour, tmpStartDate.minute, tmpStartDate.second);

                        return rep.SetRespond(0, "Requested Start Date or Time error!");
                    }
                    else
                    {
                        sttmpSearchType.stStart.year = tmpStartDate.year;
                        sttmpSearchType.stStart.month = tmpStartDate.month;
                        sttmpSearchType.stStart.day = tmpStartDate.day;
                        sttmpSearchType.stStart.hour = tmpStartDate.hour;
                        sttmpSearchType.stStart.minute = tmpStartDate.minute;
                        sttmpSearchType.stStart.second = tmpStartDate.second;
                    }

                    if (!IsLegal(tmpEndDate.year + 2000, tmpEndDate.month, tmpEndDate.day, tmpEndDate.hour, tmpEndDate.minute, tmpEndDate.second))
                    {
                        DEBUG("\033[1;32;47m [%s]<%d> endTime error :%4d-%2d-%2d %2d:%2d:%2d \033[0m\n", __FUNCTION__, __LINE__,
                              tmpEndDate.year + 2000, tmpEndDate.month, tmpEndDate.day, tmpEndDate.hour, tmpEndDate.minute, tmpEndDate.second);

                        return rep.SetRespond(0, "Requested Start Date or Time error!");
                    }
                    else
                    {
                        sttmpSearchType.stEnd.year = tmpEndDate.year;
                        sttmpSearchType.stEnd.month = tmpEndDate.month;
                        sttmpSearchType.stEnd.day = tmpEndDate.day;
                        sttmpSearchType.stEnd.hour = tmpEndDate.hour;
                        sttmpSearchType.stEnd.minute = tmpEndDate.minute;
                        sttmpSearchType.stEnd.second = tmpEndDate.second;
                    }

                    int itmpShFd = CFileManage::Instance()->FSM_StartTimeSearch(&sttmpSearchType, RFS_DATA_TYPE_PIC);
                    if (itmpShFd < 0)
                    {
                        return rep.SetRespond(0, "search_failed");
                    }

                    pic_output_info_t sttmpPicInfo;
                    rs_memset_s(&sttmpPicInfo, sizeof(sttmpPicInfo), 0, sizeof(sttmpPicInfo));

                    if (RS_FAILURE == CFileManage::Instance()->FSM_GetTimeSearchEvent(itmpShFd, 0, &sttmpPicInfo, RFS_DATA_TYPE_PIC))
                    {
                        CFileManage::Instance()->FSM_StopRecSearch(itmpShFd);

                        return rep.SetRespond(0, "search_failed");
                    }

                    if (sttmpPicInfo.pic_nums > 5000)
                        rep.AddMember(ndOverLoad, 1);
                    else
                        rep.AddMember(ndOverLoad, 0);

                    rep.AddMember(ndAllPicNum, sttmpPicInfo.pic_nums);

                    hl::json::Value arrPicInfo(hl::json::kArrayType);
                    for (int j = 0; j < sttmpPicInfo.pic_nums; ++j)
                    {
                        int tmpIndex = j;
                        if (tmpSort)
                            tmpIndex = sttmpPicInfo.pic_nums - 1 - j;
                        hl::json::Value obj(hl::json::kObjectType);
                        SharedCArray tmpPicInfoEnc = AiTools::base64Encode(&sttmpPicInfo.pic_buf[tmpIndex], 44);
                        Transfer = tmpPicInfoEnc.data();
                        rep.AddMember(ndPicInfo, Transfer, &obj);

                        rep.AddMember(ndObjectItem, obj, &arrPicInfo);
                    }
                    rep.AddMember(ndAllPicInfo, arrPicInfo);

                    CFileManage::Instance()->FSM_StopRecSearch(itmpShFd);
                }
                else
                {
                    if (!bHasStartDate || !bHasStartTime)
                    {
                        return rep.SetRespond(0, "Requested Start Date or Time error!");
                    }

                    if (!bHasEndDate || !bHasEndTime)
                    {
                        return rep.SetRespond(0, "Requested End Date or Time error!");
                    }
                }
            }
        }
    }

    void action_rangeSearchPicture(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_getSearchPicture(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_PicSearch);
    }

    void action_searchTag(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
            return;

        if (ACTION_GET == type && !UserManage::canPlayback(atoi(user_name.c_str()), -1))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        string Transfer;
        int nValue = 0;
        ApiRangeNode<string> ndStartDate("start_date", 10, 10);
        ApiRangeNode<string> ndEndDate("end_date", 10, 10);
        ApiRangeNode<string> ndStartTime("start_time", 8, 8);
        ApiRangeNode<string> ndEndTime("end_time", 8, 8);
        ApiRangeNode<string> ndTagName("Tag_name", 1, 39);
        ApiRangeNode<string> ndTagDate("Tag_date", 10, 10);
        ApiRangeNode<string> ndTagTime("Tag_time", 8, 8);
        ApiRangeNode<uint> ndLabelId("label_id", 0, 4294967295);
        ApiRangeNode<uint> ndRecordId("record_id", 0, 4294967295);
        ApiRangeNode<int> ndOperate("operate", 0, 2);
        ApiArrayNode ndAllTagInfo("all_tag_info", 0, 5000);
        ApiRangeNode<int> ndAllTagNum("all_tag_num", 0, 5000);
        ApiObjectNode ndTagInfo("tag_info");
        ApiRangeNode<string> ndKeyWord("Keyword", 0, 39);//240815 20->39
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndObjectItem("");
        ApiFixedNode<string, 7> ndPrePlay("Pre-play",
                                          list_of("5s")("10s")("30s")("1Min")("2Min")("5Min")("10Min"),
                                          list_of(0)(1)(2)(3)(4)(5)(6));
        ApiFixedNode<string, 7> ndPostPlay("Post-play",
                                           list_of("5s")("10s")("30s")("1Min")("2Min")("5Min")("10Min"),
                                           list_of(0)(1)(2)(3)(4)(5)(6));

        ApiRangeNode<string> ndCurDate("date", 10, 10);
        ApiRangeNode<string> ndCurTime("time", 8, 8);

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndStartDate, NULL, "The date format is MM/DD/YYYY");
            rep.AddMemberRange(ndEndDate, NULL, "The date format is MM/DD/YYYY");
            rep.AddMemberRange(ndStartTime, NULL, "The time format is hh:mm:ss");
            rep.AddMemberRange(ndEndTime, NULL, "The time format is hh:mm:ss");
            rep.AddMemberRange(ndPrePlay);
            rep.AddMemberRange(ndPostPlay);

            DateTime_t DateTime = SysTimeManage::GetSysTime();

            if (dateToString(Transfer, DateTime.year - 2000, DateTime.month, DateTime.day, 0))
            {
                rep.AddMember(ndCurDate, Transfer);
            }

            if (timeToString(Transfer, DateTime.hour, DateTime.minute, DateTime.second))
            {
                rep.AddMember(ndCurTime, Transfer);
            }

            Transfer = "Tag";
            rep.AddMemberRange(ndTagName, NULL, "", "", AutoReply::MODE_RW, true, true, false, "", Transfer);
        }
        else if (type == ACTION_GET)
        {
#if defined(SUPPORT_VE_VIRTUAL_I)
            fs_rec_input_t rec_input;
#else
            struct
            {
                rec_input_t input;
                RS_U8 chnbitadr;
            } rec_input;
            rs_memset_s(&rec_input.input, sizeof(rec_input.input), 0, sizeof(rec_input.input));
            rec_input.input.chncount = MAX_CHN_NUM;
#endif
            bool bFind = false;
            RS_U8 chnbitaddr = 0;
            const hl::json::Value &arrChannel = rep.FindMember(ndChannel, bFind);
            if (bFind)
            {
                if (arrChannel.IsArray())
                {
                    int ch = -1;
                    int len = arrChannel.Size();

                    for (int i = 0; i != len; ++i)
                    {
                        if (arrChannel[i].IsString() && ndChannel.GetSrcValue(arrChannel[i].GetString(), ch))
                        {
                            SET_BIT(&chnbitaddr, ch);
                        }
                    }
                }
                else
                {
                    return rep.SetRespond(0, "The request data error! <" + ndChannel.ObjName() + ">");
                }
            }

            rec_input.input.chnbitaddr = (char *)&chnbitaddr;

            char name[40] = {0};
            bool bHasStartDate = false, bHasEndDate = false, bHasStartTime = false, bHasEndTime = false;

            if (rep.FindMember(ndStartDate, Transfer))
            {
                if (!stringToDate(Transfer, rec_input.input.start_time.year, rec_input.input.start_time.month, rec_input.input.start_time.day, 0))
                {
                    return rep.SetRespond(0, "Requested start date format error!");
                }

                bHasStartDate = true;
            }

            if (rep.FindMember(ndStartTime, Transfer))
            {
                if (!stringToTime(Transfer, rec_input.input.start_time.hour, rec_input.input.start_time.minute, rec_input.input.start_time.second))
                {
                    return rep.SetRespond(0, "Requested start time format error!");
                }

                bHasStartTime = true;
            }

            if (rep.FindMember(ndEndDate, Transfer))
            {
                if (!stringToDate(Transfer, rec_input.input.end_time.year, rec_input.input.end_time.month, rec_input.input.end_time.day, 0))
                {
                    return rep.SetRespond(0, "Requested end date format error!");
                }

                bHasEndDate = true;
            }

            if (rep.FindMember(ndEndTime, Transfer))
            {
                if (!stringToTime(Transfer, rec_input.input.end_time.hour, rec_input.input.end_time.minute, rec_input.input.end_time.second))
                {
                    return rep.SetRespond(0, "Requested end time format error!");
                }

                bHasEndTime = true;
            }

            if (rep.FindMember(ndKeyWord, Transfer))
            {
                rs_strncpy_s(name, sizeof(name), Transfer.c_str(), sizeof(name) - 1);
            }

            if (bHasStartDate && bHasStartTime && bHasEndDate && bHasEndTime)
            {
                RS_S32 i, ret = -1;
                output_label_t output;
                rec_input.input.data_type = 3;
                rec_input.input.search_type = RFS_FIND_BY_EVENT;
                ret = rfs_find_label_start(&rec_input.input, name);
                if (ret != 0)
                {
                    return rep.SetRespond(0, "Requested find label start error!");
                }
                ret = rfs_get_label(0, &output);
                if (ret != 0)
                {
                    rfs_find_label_stop();
                    return rep.SetRespond(0, "Requested get label start error!");
                }

                rep.AddMember(ndPrePlay, 2);
                rep.AddMember(ndPostPlay, 2);
                rep.AddMember(ndAllTagNum, output.totalNum);
                hl::json::Value arrTagInfo(hl::json::kArrayType);
                for (i = 0; i < output.totalNum; i++)
                {
                    hl::json::Value obj(hl::json::kObjectType);
                    hl::json::Value obj1(hl::json::kObjectType);
                    dateToString(Transfer, output.buf[i].time.year, output.buf[i].time.month, output.buf[i].time.day, 0);
                    rep.AddMember(ndTagDate, Transfer, &obj);
                    timeToString(Transfer, output.buf[i].time.hour, output.buf[i].time.minute, output.buf[i].time.second);
                    rep.AddMember(ndTagTime, Transfer, &obj);
                    rep.AddMember(ndChannel, output.buf[i].chn, &obj);
                    rep.AddMember(ndLabelId, output.buf[i].label_id, &obj);
                    rep.AddMember(ndRecordId, output.buf[i].record_id, &obj);
                    Transfer = output.buf[i].name;
                    rep.AddMember(ndTagName, Transfer, &obj);
                    rep.AddMember(ndTagInfo, obj, &obj1);
                    rep.AddMember(ndObjectItem, obj1, &arrTagInfo);
                }

                rep.AddMember(ndAllTagInfo, arrTagInfo);
                rfs_find_label_stop();
            }
            else
            {
                if (!bHasStartDate || !bHasStartTime)
                {
                    return rep.SetRespond(0, "Requested start date or time error!");
                }

                if (!bHasEndDate || !bHasEndTime)
                {
                    return rep.SetRespond(0, "Requested end date or time error!");
                }
            }
        }
        else if (type == ACTION_SET)
        {
            label_input_u labelIput;
            RS_U32 label_id, record_id;
            int operate, ret;
            char name[40] = {0};
            bool bFind = false;
            int s32Chn = 0;

            const hl::json::Value &arrChannel = rep.FindMember(ndChannel, bFind);
            if (bFind)
            {
                if (arrChannel.IsArray())
                {
                    int ch = -1;
                    int len = arrChannel.Size();
                    for (int i = 0; i != len; ++i)
                    {
                        if (arrChannel[i].IsString() && ndChannel.GetSrcValue(arrChannel[i].GetString(), ch))
                        {
                            s32Chn = ch;
                        }
                    }
                }
                else
                {
                    return rep.SetRespond(0, "The request data error! <" + ndChannel.ObjName() + ">");
                }
            }

            if (rep.FindMember(ndTagName, Transfer))
            {
                rs_strncpy_s(name, sizeof(name), Transfer.c_str(), sizeof(name) - 1);
            }

            if (rep.FindMember(ndLabelId, nValue))
            {
                label_id = (RS_U32)nValue;
            }

            if (rep.FindMember(ndRecordId, nValue))
            {
                record_id = (RS_U32)nValue;
            }

            if (rep.FindMember(ndOperate, nValue))
            {
                operate = nValue;
            }

            if (rep.FindMember(ndTagDate, Transfer))
            {
                if (!stringToDate(Transfer, labelIput.add.time.year, labelIput.add.time.month, labelIput.add.time.day, 0))
                {
                    return rep.SetRespond(0, "Requested TAG date format error!");
                }
            }

            if (rep.FindMember(ndTagTime, Transfer))
            {
                if (!stringToTime(Transfer, labelIput.add.time.hour, labelIput.add.time.minute, labelIput.add.time.second))
                {
                    return rep.SetRespond(0, "Requested TAG time format error!");
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            switch (operate)
            {
            case 0:
                labelIput.add.pname = name;
                labelIput.add.buf_id = 0;
                labelIput.add.buf_id = s32Chn;
                break;
            case 1:
                labelIput.del.record_id = record_id;
                labelIput.del.label_id = label_id;
                break;
            case 2:
                labelIput.modify.record_id = record_id;
                labelIput.modify.label_id = label_id;
                labelIput.modify.pname = name;
                break;
            default:
                return rep.SetRespond(0, "The request data error!");
            }
            ret = rfs_set_label(operate, &labelIput);
            if (ret < 0)
            {
                return rep.SetRespond(0, "rfs_set_label failed!");
            }
        }
    }

    void action_rangeSearchTag(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_TagSearch);
    }

    void action_getSearchTag(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_TagSearch);
    }

    void action_setSearchTag(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_TagSearch);
    }

    void action_SystemUpgradeToken(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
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

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        AutoReply rep(*v, handle, user_name, remoteip);

        string fileName;
        unsigned int fileSize;
        char upgradeHead[UPGRADE_HEAD_SIZE] = {0};
        // int requestToOld = 0;
        bool bret = false;
        bool bReqToOld = false;
        RS_S8 currentLoginuserPwd[24];
        list<int> lstUpgradeHead;

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (!UserManage::checkAdminUser(user_name.c_str()))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        if (CHK_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, SB_UPGRADE_DOING) != 0)
        {
            return rep.SetRespond(0, "Ipc device is upgrading!", "updating", 500);
        }

        string Transfer;
        ApiRangeNode<string> ndFileName("file_name", 0, MAX_FILE_NAME_LEN);
        ApiRangeNode<int> ndFileSize("file_size", 0, UPGRADE_PHYADDR_PREFIX);
        ApiArrayNode ndUpgradeHead("upgrade_head", 0, UPGRADE_HEAD_SIZE);
        ApiRangeNode<int> ndUpgradeHeadItem("", 0, 0xFF);
        ApiNode<bool> ndUpgradeOld("upgrade_old");
        ApiRangeNode<string> ndUpgradeToken("upgrade_token", 0, 32);
        ApiObjectNode ndencPwd("base_secondary_authentication");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
		ApiRangeNode<int> ndResumeTimeOut("resume_timeout", 0, 60*60);

        bool bFind = false, bFindSecondary = false;
        const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);

        if (!rep.FindMember(ndFileName, fileName) || !rep.FindMember(ndFileSize, fileSize))
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (bFind && objInfo.IsObject())
        {
            string Transfer;
            RS_S32 nValue = -1;
            bFindSecondary = true;
            if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo))
            {
                if (!authentication(rep, nValue, Transfer.c_str(), atoi(user_name.c_str()), info->remote_ip))
                {
                    return rep.SetRespond(0, "authentication failure!", "current_pwd_error");
                }
            }
            else
            {
                return rep.SetRespond(0, "The request data auth error!");
            }
        }
        else
        {
            return rep.SetRespond(0, "The request data auth error!");
        }
        bReqToOld = true;

        if (rep.FindMember(ndUpgradeHead, ndUpgradeHeadItem, lstUpgradeHead))
        {
            int i = 0;
            for (BOOST_AUTO(ptr, lstUpgradeHead.begin()); ptr != lstUpgradeHead.end() && i < UPGRADE_HEAD_SIZE; ptr++)
            {
                upgradeHead[i++] = *ptr;
            }
        }
        else
        {
            return rep.SetRespond(0, "read upgrade package head error!");
        }

        std::string errCode, errReason;
        HttpUpgrade *pHttpUpgrade = &HttpUpgrade::instance();
        bret = Upgrade::Instance()->UpgradeHeadCheck((RS_U8 *)upgradeHead, (RS_U32)sizeof(upgradeHead),
                                                            fileName.c_str(), errCode, errReason);
        if (!bret)
        {
            return rep.SetRespond(0, errReason, errCode);
        }

        
        if (!pHttpUpgrade->isTokenValid())
        {
            unsigned char tbuf[16] = {0};

            if (RAND_bytes(tbuf, 16) == 1)
            {
                DEBUG("token generation success!\n");
                boost::container::vector<unsigned char> token;
                token.insert(token.end(), tbuf, tbuf + sizeof(tbuf));
                Transfer = web::base64::byte_to_hexstr(token);

                pHttpUpgrade->setToken(Transfer.c_str(), (int)Transfer.size());
                pHttpUpgrade->setTokenValid(true);
                pHttpUpgrade->setUpgradeParam(fileSize, bReqToOld, 0);
                pHttpUpgrade->setUpgrpackName(fileName.c_str());
                pHttpUpgrade->m_desTokenTid = TimerPool::singleShot(3* 60 * 1000, std::bind(&HttpUpgrade::destroyTokenCb, pHttpUpgrade)); 

                rep.AddMember(ndUpgradeToken, Transfer);
				rep.AddMember(ndResumeTimeOut, 60*3);
                rep.AddHeadRespond("X-Upgrade-Token", Transfer);
            }
            else
            {
                
                DEBUG("token generation failed!\n");
                return rep.SetRespond(0, "generation upgrade token invalid!", "token_generation_failed", 500);
            }
        }
        else
        {
            DEBUG("upgrade token already exist!\r\n");
            Transfer = "";
            rep.AddMember(ndUpgradeToken, Transfer);
        }

        SET_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, SB_UPGRADE_DOING);
        return rep.SetRespond(1);
    }

    void action_SystemUpgrade(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_CloudUpgrade(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    }

    void action_CloudUpgrade_Detect(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_CloudUpgrade);
    }

    void action_CloudUpgrade_Upgrade(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_CloudUpgrade);
    }

	void action_getSystemUpgradeBreakpoint(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
	{
		printf("\033[1;33;47m [url=%s]<%d>\033[0m\n", __FUNCTION__, __LINE__);
		const hl::json::Value *v = &hl::json::null_value();
		hl::json::document d;
		if (info->body.size())
		{
			if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
			{
				reqDataParseFailed(handle);
				return;
			}

			v = &d;
		}

		std::string user_name = info->user;
		AutoReply rep(*v, handle);

		if (!rep.IsValid(user_name))
			return;

		ApiRangeNode<int> ndFileSize("pos", 0, UPGRADE_PHYADDR_PREFIX);
		ApiRangeNode<std::string> ndToken("token", 0, 32);

		std::string strToken;
		if(!rep.FindMember(ndToken, strToken) || !HttpUpgrade::instance().chkToken(strToken))
			return rep.SetRespond(0, "The request data error!");

		rep.AddMember(ndFileSize, static_cast<unsigned int>(web::http_upgrade::instance().getPos()));
		return rep.SetRespond(1);
	}

    void action_GetClientMac(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }
            v = &d;
        }

        string user_name = info->user;
        string ip = info->remote_ip;
        string transfer;
        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
            return;

        ApiRangeNode<string> ndMac("mac_address", 0, 35);
        ANRInfo_t stANRInfo{};
        stANRInfo.id = ip;

        if (rep.FindMember(ndMac, transfer))
        {
            stANRInfo.dev_flag = transfer;
            CDEBUG(DBG_COLOR_PURPLE, " ndMac:%s  id:%s ", stANRInfo.dev_flag.c_str(), stANRInfo.id.c_str());
            for (auto it = MainThread::Instance()->m_veANRInfo.begin(); it != MainThread::Instance()->m_veANRInfo.end(); it++)
            {
                CDEBUG(DBG_COLOR_PURPLE, "[---it->dev_flag=%s----]", it->dev_flag.c_str());
                if (0 == it->dev_flag.compare(stANRInfo.dev_flag))
                {
                    if (it->start_time != 0)
                    {
                        DateTime_t endDate = SysTimeManage::GetSysTime();
                        endDate.year -= 2000;
                        it->end_time = DateTimeToU32(&endDate);
                        CDEBUG(DBG_COLOR_PURPLE, "end_time %d  endDate:%d:%d:%d_%d:%d:%d ",
                               it->end_time, endDate.year, endDate.month, endDate.day, endDate.hour, endDate.minute, endDate.second);
                        it->id = ip;
                    }

                    
                    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                    {
                        LinkRecord::Instance()->SetSupplyNetBreakRec(s32Chn, false);
                    }
                    return rep.SetRespond(1);
                }
            }
            MainThread::Instance()->m_veANRInfo.push_back(stANRInfo);
        }
        return rep.SetRespond(1);
    }

    void action_SetANRInfo(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        DEBUG("\033[1;33;47m[url=%s]<%d>\033[0m\n", __FUNCTION__, __LINE__);
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        string user_name = info->user;
        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
            return;

        if (!d.IsObject() || !d.HasMember("data"))
        {
            return rep.SetRespond(0, "The request data error!", "param_error", 400);
        }
        ANRInfo_t stANRInfo = {};
        hl::json::Value &vldata = d["data"];
        if (vldata.HasMember("enable") && vldata["enable"].IsInt())
        {
            stANRInfo.enable = vldata["enable"].GetInt() == 0 ? false : true;
        }

        if (vldata.HasMember("device_flag") && vldata["device_flag"].IsString())
        {
            stANRInfo.dev_flag = vldata["device_flag"].GetString();
            CDEBUG(DBG_COLOR_PURPLE, "[---stANRInfo.dev_flag=%s----]", stANRInfo.dev_flag.c_str());
            for (auto it = MainThread::Instance()->m_veANRInfo.begin(); it != MainThread::Instance()->m_veANRInfo.end(); it++)
            {
                CDEBUG(DBG_COLOR_PURPLE, "[---it->dev_flag=%s----]", it->dev_flag.c_str());
                if (0 == it->dev_flag.compare(stANRInfo.dev_flag))
                {
                    it->enable = stANRInfo.enable;
                    CDEBUG(DBG_COLOR_PURPLE, "it->enable:%d", it->enable);
                }
            }
        }
        rep.SetRespond(1);
    }

    void GetDiskLastEventTime(unsigned int &starttime, unsigned int &endtime)
    {
        rec_input_t stRecInput = {0};
        rec_output_event_t output_event;
        record_time_t st_time = {0}, end_time = {0};
        DateTime_t EventStTime = {0}, EventEndTime = {0};
        rs_memset_s(&output_event, sizeof(output_event), 0, sizeof(output_event));
        RS_S32 handle;

        get_disk_time(st_time, end_time);
        stRecInput.record_type = REC_ANR;
        stRecInput.data_type = RFS_DATA_TYPE_REC;
        stRecInput.search_type = RFS_FIND_BY_EVENT;
        stRecInput.start_time = st_time;
        stRecInput.end_time = end_time;
        stRecInput.chncount = 1;
        RS_S8 chnaddr = 1;
        stRecInput.chnbitaddr = &chnaddr;
        handle = rfs_find_start(&stRecInput, &output_event);

        int num = output_event.event_nums;
        if (num > 0)
        {
            EventStTime.year = output_event.buf[num - 1].start_time.year;
            EventStTime.month = output_event.buf[num - 1].start_time.month;
            EventStTime.day = output_event.buf[num - 1].start_time.day;
            EventStTime.hour = output_event.buf[num - 1].start_time.hour;
            EventStTime.minute = output_event.buf[num - 1].start_time.minute;
            EventStTime.second = output_event.buf[num - 1].start_time.second;
            starttime = DateTimeToU32(&EventStTime);

            EventEndTime.year = output_event.buf[num - 1].end_time.year;
            EventEndTime.month = output_event.buf[num - 1].end_time.month;
            EventEndTime.day = output_event.buf[num - 1].end_time.day;
            EventEndTime.hour = output_event.buf[num - 1].end_time.hour;
            EventEndTime.minute = output_event.buf[num - 1].end_time.minute;
            EventEndTime.second = output_event.buf[num - 1].end_time.second;
            endtime = DateTimeToU32(&EventEndTime);
        }

        rfs_find_stop(handle);
    }

    void action_GetANRTimeInfo(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        DEBUG("\033[1;33;47m[url=%s]<%d>\033[0m\n", __FUNCTION__, __LINE__);
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        string user_name = info->user;
        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
            return;

        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &allocator = spcltmpDom->GetAllocator();
        if (!d.IsObject() || !d.HasMember("data"))
        {
            return rep.SetRespond(0, "The request data error!", "param_error", 400);
        }
        hl::json::Value &vldata = d["data"];

        if (vldata.HasMember("device_flag") && vldata["device_flag"].IsString())
        {
            string strdevFlag = vldata["device_flag"].GetString();
            for (auto it = MainThread::Instance()->m_veANRInfo.begin(); it != MainThread::Instance()->m_veANRInfo.end(); it++)
            {
                CDEBUG(DBG_COLOR_PURPLE, "[---it->dev_flag=%s----]", it->dev_flag.c_str());
                if (0 == it->dev_flag.compare(strdevFlag))
                {
                    if (it->enable && (it->start_time == 0 || it->end_time == 0))
                    {
                        GetDiskLastEventTime(it->start_time, it->end_time);
                    }
                    CDEBUG(DBG_COLOR_PURPLE, "start_time %d end_time %d", it->start_time, it->end_time);
                    spcltmpDom->AddMember("start_time", it->start_time, allocator);
                    spcltmpDom->AddMember("end_time", it->end_time, allocator);
                    if (it->start_time == 0 || it->end_time == 0)
                    {
                        return rep.SetRespond(0, "Time is illegal");
                    }
                }
            }
        }
        else
        {
            return rep.SetRespond(0, "The request data error!");
        }
        rep.GetData().CopyFrom(*spcltmpDom, spcltmpDom->GetAllocator());
        rep.SetRespond(1);
    }

    void action_FullLog_Download_Token(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
         
        UnixSocket_SER::Instance()->Add_sockTask(*v, handle, UnixSocket_SER::Instance()->GET_LOGUPLOAD);
        usleep(1000 * 500);

        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                info->user.clear();
                return;
            }
            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        AutoReply rep(*v, handle);
        if (!rep.IsValid(user_name))
        {
            info->user.clear();
            return;
        }
        httpoptlog::WebEventOptLog optlog(NET_CLT_MAINTAIN, atoi(user_name.c_str()), remoteip, "Developer Mode ExportDebuginfo");

        ApiObjectNode ndencPwd("base_secondary_authentication");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> nddownloadType("download_type", 0, 64);

        bool bFind = false;
        const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
        if (bFind && objInfo.IsObject())
        {
            string Transfer;
            RS_S32 nValue = -1;
            if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo))
            {
                if (!authentication(rep, nValue, Transfer.c_str(), atoi(USER_CONFIG), remoteip)) 
                {
                    info->user.clear();
                }
                else
                {
                    info->user.append("_authedWithAdmin");
                    if (rep.FindMember(nddownloadType, Transfer))
                    {
                        DEBUG("\033[1m\033[36;40m<%s>(%d)  Transfer:%d  \033[0m\n", __func__, __LINE__, Transfer.c_str());
                        info->user.append("_downloadType_");
                        info->user.append(Transfer);
                    }
                }
                return;
            }
            else
            {
                info->user.clear();
                return rep.SetRespond(0, "The request data auth error!");
            }
        }
        else
        {
            info->user.clear();
            return rep.SetRespond(0, "The request data auth error!");
        }
    }

    void action_FullLog_Download(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }

    void action_PreviewChannelControl(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        int s32Chn = 0, nValue = 0, opt_type = 0;
        unsigned int u32ChnParamBit = 0;
        ApiFixedNode<string, 2> ndOperationType("operation_type", list_of("")("privacy_protection"), list_of(0)(1));
        ApiNode<bool> ndPrivacyProtection("privacy_protection"); 

        if ((!rep.FindMember(ndChannel, s32Chn)) ||
            (s32Chn < 0) || (s32Chn >= MAX_CHN_NUM))
        {
            return rep.SetRespond(0, "The requested channel number error!");
        }

        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);

        if (type == ACTION_GET)
        {
            rep.AddMember(ndChannel, s32Chn);
            const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
            GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
#ifdef _SUPPORT_PIC_PRIVACY_
            rep.AddMember(ndPrivacyProtection, pstOsdParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch);
#endif
            rep.AddMember(ndOperationType, 0);
        }
        else if (type == ACTION_SET)
        {
            if (!rep.FindMember(ndOperationType, opt_type) || opt_type == 0)
            {
                return rep.SetRespond(0, "The requested no operation_type!");
            }

            if (opt_type == 1) 
            {
                IpcSysJsonPara::OSDParam_t OsdPram[MAX_CHN_NUM][MAX_OSD_NUM], OsdPramBp[MAX_CHN_NUM][MAX_OSD_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram);
                rs_memcpy_s(OsdPramBp, sizeof(OsdPram), OsdPram, sizeof(OsdPram));
                auto it = ApiSessionManage::instanc()->m_ManualFlag.find("privatemode");

#ifdef _SUPPORT_PIC_PRIVACY_
                if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode && rep.FindMember(ndPrivacyProtection, nValue))
                {
                    OsdPram[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch = nValue;

                    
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
                    {
                        SET_BIT_BYTE(&it->second, s32Chn);
                    }
                    else
                    {
                        CLR_BIT_BYTE(&it->second, s32Chn);
                    }
                }
#endif

                if (memcmp(OsdPram, OsdPramBp, sizeof(OsdPram)))
                {
                    SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram, u32ChnParamBit, true);
                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, OsdPramBp, OsdPram, u32ChnParamBit, false);
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_getPreviewChannelControl(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_PreviewChannelControl);
    }

    void action_setPreviewChannelControl(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_PreviewChannelControl);
    }

#ifndef __PLATFORM_NT9856X__
    void action_RegionFocus(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

		if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_PTZ))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

		ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiFixedNode<string, 1> ndBTAutofocus("region_focus", list_of("Region_Btn_Focus"), false, 0);
        ApiObjectNode ndRegion("info");
        ApiRangeNode<int> ndPosX1("x1", 0, 704);
        ApiRangeNode<int> ndPosX2("x2", 0, 704);
        ApiRangeNode<int> ndPosY1("y1", 0, 576);
        ApiRangeNode<int> ndPosY2("y2", 0, 576);
        ApiRangeNode<int> ndImgeW("image_w", 0, 704);
        ApiRangeNode<int> ndImgeH("image_h", 0, 576);
        int s32Chn = 0;
        if ((!rep.FindMember(ndChannel, s32Chn)) ||
            (s32Chn < 0) || (s32Chn >= MAX_CHN_NUM))
        {
            return rep.SetRespond(0, "The requested channel number error!");
        }
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        RegionPos_st pos;
        rs_memset_s(&pos,sizeof(pos),0,sizeof(pos));
        pos.image_w = SCREENWIDTH;
        pos.image_h = SCREENHEIGHT;

        if (type == ACTION_GET)
        {
            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                rep.AddMember(ndChannel, s32Chn);
                rep.AddMember(ndBTAutofocus,0);
                hl::json::Value objRegion(hl::json::kObjectType);
                rep.AddMember(ndPosX1, pos.start_x, &objRegion);
                rep.AddMember(ndPosY1, pos.start_y, &objRegion);
                rep.AddMember(ndPosX2, pos.end_x, &objRegion);
                rep.AddMember(ndPosY2, pos.end_y, &objRegion);
                rep.AddMember(ndImgeW, pos.image_w, &objRegion);
                rep.AddMember(ndImgeH, pos.image_h, &objRegion);
                rep.AddMember(ndRegion, objRegion);
            }
        }
        else if (type == ACTION_SET)
        {
            int nValue = 0;
            bool bFind = 0;
            RegionPos_st destpos;
            const hl::json::Value &objPosInfo = rep.FindMember(ndRegion, bFind);

            
            if (rep.FindMember(ndPosX1, nValue, &objPosInfo))
            {
                pos.start_x = nValue;
            }
            if (rep.FindMember(ndPosY1, nValue, &objPosInfo))
            {
                pos.start_y = nValue;
            }
            if (rep.FindMember(ndPosX2, nValue, &objPosInfo))
            {
                pos.end_x = nValue;
            }
            if (rep.FindMember(ndPosY2, nValue, &objPosInfo))
            {
                pos.end_y = nValue;
            }
            
            Rect_t stRectSrc = {0};
            Rect_t stRectDest = {0};
            stRectSrc.X = pos.start_x;
            stRectSrc.Y = pos.start_y;
            stRectSrc.Width = abs(pos.end_x - pos.start_x); 
            stRectSrc.Height = abs(pos.end_y - pos.start_y); 
			#if defined(__PLATFORM_NT9852X__)
            ExchangleRect(0,stRectSrc, stRectDest, RS_FALSE, RS_TRUE);
			#else
			stRectDest.X = stRectSrc.X;
			stRectDest.Y = stRectSrc.Y;
			stRectDest.Width = stRectSrc.Width;
			stRectDest.Height = stRectSrc.Height;
			#endif
            
            destpos.start_x = stRectDest.X;
            destpos.start_y = stRectDest.Y;
            destpos.end_x = stRectDest.X + stRectDest.Width;
            destpos.end_y = stRectDest.Y + stRectDest.Height;
            destpos.image_w = pos.image_w;
            destpos.image_h = pos.image_h;
            CDEBUG(DBG_COLOR_RED,"pos.start_x=%d pos.start_y=%d pos.end_x=%d pos.end_y=%d",destpos.start_x,destpos.start_y,destpos.end_x,destpos.end_y);
#if !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__) && !defined(__PLATFORM_MTK_SSC379G__) && !defined(__RS_DOME__)
            OperationAFManager::Instance()->Get(0)->RS_SetRegionPos(destpos);
#endif
        }
    }
#endif
    void action_getRegionFocus(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_RegionFocus);
    }

    void action_setRegionFocus(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_RegionFocus);
    }
	
	#if 0
	void action_blockDetect(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
		HTTP_API_CALL_DBG

        unsigned int u32CurSec = 0;
		pthread_mutex_lock(&MainThread::Instance()->blockLock);
        if(SysTimeManage::GetClockMonotonicSec(u32CurSec))
        {
            MainThread::Instance()->blockDetectLastWorkTime = u32CurSec;
        }
		pthread_mutex_unlock(&MainThread::Instance()->blockLock);
		boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
        rep->set_code((hl::http::reply::status_code_enum)200);
        std::string strJson = "{\"result\":\"success\"}";
        rep->set_content(strJson.data(), strJson.size());
        std::string str = "application/json";
        rep->set_header("Content-Type", str);
        handle(rep);
	}
	#endif

	void action_blockDetect(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
		HTTP_API_CALL_DBG
        unsigned int u32CurSec = 0;
		pthread_mutex_lock(&MainThread::Instance()->blockLock);

        MainThread::Instance()->blockDetectLastWorkTime = 0;

		pthread_mutex_unlock(&MainThread::Instance()->blockLock);
		boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
        rep->set_code((hl::http::reply::status_code_enum)200);
        std::string strJson = "{\"result\":\"success\"}";
        rep->set_content(strJson.data(), strJson.size());
        std::string str = "application/json";
        rep->set_header("Content-Type", str);
        handle(rep);
	}

	void action_blockDetectTest(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
		HTTP_API_CALL_DBG
		sleep(120);
	}
}
