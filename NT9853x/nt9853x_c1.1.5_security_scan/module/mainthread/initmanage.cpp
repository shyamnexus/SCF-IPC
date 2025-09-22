/********************************************************
  File name: initmanage.cpp
  Author:wz gx
  Date: 2014/11/28
  Description:      
********************************************************/
#define BOOST_BIND_GLOBAL_PLACEHOLDERS

#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/mii.h>
#include <linux/sockios.h>
#include <errno.h>
#include <netinet/if_ether.h>
#include <net/if_arp.h>
#include <sys/poll.h>
#include <net/if.h>
#include <sys/types.h>
#include <time.h>
#include <iostream>
#include <sstream>
#include <map>
#include <ifaddrs.h>
#include <boost/bind/bind.hpp>
#include "bcast_serv.h"
#include "usermanage.h"
#include "commondebug.h"
#include <private_protocol/net_stream.h>
#include <private_protocol/bcast_server.h>
#include "speakermanage.h"
#ifdef _SUPPORT_NOPLUGIN_
#include <fmp4/fmp4_service.h>
#include <mp4_download/service.h>
#include <rs_common/rfsframe.h>
#include <dash/dash_playback.h>
#endif
#include "lightsiren_manager.h"
#ifdef _SUPPORT_NETWORK_WIFI_56X_
#include "wifimanage.h"
#endif
#include <hl/http/server.h>
#include <web/file_service/file_service.h>
#include <web/user_manager/user_manager.h>
#if !defined(__PLATFORM_MTK_SSC335X__)
#include <http_server_custom/mjpeg_screen/mjpeg_screen.h>
#endif
#ifdef _SUPPORT_HLS_STREAM_
#include <projection_screen/projection_screen_service.h>
#endif
#include <rs_buffer/rs_buffer.h>
#include "mainthread.h"
#include "hl_manage.h"
#include "netinterface.h"
#include "ircut.h"
#ifdef _SUPPORT_CORELIB_RTSP_
#include <rtsp/server/server.h>
#endif
#include <unistd.h>
#include "net_log.h"
#include "flashmanage.h"
#include "hddmanage.h"
#include "intf_page_adapter.h"
#include "ircutmanage.h"
#include "systimemanage.h"
#include "WatchDog.h"
#include "soft_dog.h"
#include "refactory.h"
#include "alarmmanage.h"
#include "log.h"
#include "filemanage.h"
#include "recordmanage.h"
#include "ntpclient.h"
#include "dst.h"
#include "check_net.h"
#include "cmder.h"
#include "commondevfunc.h"
#include "huili.h"
#include "commonfunc.h"
#include "rs_wpa.h"
#ifdef _SUPPORT_RSP2P_
#include "rs_p2p_intf.h"
#endif
#include "fan.h"
#include "ioalarm.h"
#include "light_coupling.h"
#include "serial_check.h"
#include "tp2802.h"
#include "zoom_focus.h"
#include "devhal.h"
#include "sdkcp_manage.h"
#include "led.h"
#include "mediamanage.h"
#include "sensormanage.h"
#ifdef _SUPPORT_FTP_
#include "ftpuploader.h"
#endif
#ifdef _SUPPORT_UPNP_
#include "intf_upnp.h"
#endif
#ifdef _SUPPORT_SPECOHTTP_
#include "speco_intf.h"
#endif
#ifdef _SUPPORT_RSHTTPAPI_
#include "httpapi_intf.h"
#endif
#ifdef _SUPPORT_RS_FOCUS_
#include "intf_rsfocus.h"
#endif
#ifdef _SUPPORT_SNAP_
#include "snapfunctions.h"
#endif
#ifdef _SUPPORT_CLOUDSTORAGE_
#include "cloudcontroller.h"
#include "cloudimagesnaper.h"
#endif
#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
#include "ainetsession.h"
#include "ai_func_schedule.h"
#endif
#ifdef USE_IOSERVICE_POOL
#include "ioservice_pool.h"
#endif
#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
#include "opteemanage.h"
#endif
#ifdef _SUPPORT_DEV_AUTOTEST_
#include "autotest_netssion.h"
#endif
#ifdef _SUPPORT_RSPUSH_
#include <dev_cloud/device_operate.h>
#include "rs_push_manage.h"
#endif
#ifdef _SUPPORT_DDNS_
#include "ddns.h"
#endif
#ifdef _SUPPORT_SNMPD_
#include "snmpdparamadapter.h"
#endif
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvifparamadapter.h"
#endif

#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
#include "cloudvideomaker.h"
#endif
#ifdef _SUPPORT_SDCAPTURE_
#include "hddCapturer.h"
#endif
#ifdef _SUPPORT_MOTIONSEARCH_
#include "motionsearch.h"
#endif
#ifdef _SUPPORT_NETHDD_
#include "nasmanage.h"
#endif

#include "multicast_dev.h"
#include <multicast/proto/multicast.pb.cc>
#include "upgrade.h"
#ifdef _SUPPORT_AUDITLOG_TO_TMP_
#include "cauditlog.h"
#include "cwritelog.h"
#endif
#ifdef _SUPPORT_THERMAL_
#include "thermalfunc.h"
#include "thermalmanage.h"
#endif

#if defined(__PLATFORM_AX620__)
#include "ax_isp.h"
#endif
#ifdef _SUPPORT_STRESSTEST_
#include "stresstest.h"
#endif
#include "debugcontroller.h"
#include "json_param_manage.h"
#include <zlib.h>

#if _SUPPORT_RTMP_
#include "rtmp_ipc_av.h"
#endif

#ifdef _SUPPORT_NETWORK_GB28181_
#include <gb28181_north/gb28181_north.h>
#endif

#include "unixsocket.h"
#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
#include "privacyzone.h"
#endif

#ifdef _SUPPORT_RS_CLOUD_
#include "rs_cloud.h"
#endif

#ifdef _SUPPORT_STREAM_THUMBNAIL_
#include "thumbnailmanage.h"
#endif

#ifdef SECURE_RSBUFFER
#include "streamcipher.h"
#endif
#ifdef _SUPPORT_NETWORK_TUTKPUSH_
#include "tutk_push.h"
#endif
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
#include "pub_metadata.h"
#endif
#include "event_func_schedule.h"
#include "internal_log_manage.h"
#ifdef _SUPPORT_SYSTEM_LULLABY_
#include "lullabymanage.h"
#endif
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
#include "ledmanage.h"
#endif
#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
#include "ptzmanage_consumer.h"
#endif
#ifdef _SUPPORT_AUTO_MAINTENANCE_
#include "automaintenance.h"
#endif
#ifdef _SUPPORT_ZBAR_QRCODE_
#include "qrcode_detect.h"
#endif
#ifdef _SUPPORT_NFC_
#include "nfc_manage.h"
#endif
#include "anti_tamper.h"
#include "call_button.h"
#include "indicator_light.h"
#include "lock_relay.h"
#include "doorbell_manage.h"
#include "product_category_manage.h"
#include "pub_whitelistapi.h"
#include "disarmmanage.h"
#include "NewEventAlarm.h"
#include <random>
using namespace white_list;

std::map<unsigned int, const boost::shared_ptr<rs_buffer::sync_write>> g_syncWriterId[MAX_CHN_NUM];
std::map<unsigned int, const boost::shared_ptr<rs_buffer::asyn_read>> g_syncReaderId[MAX_CHN_NUM];

using namespace std;

int ChangeT2UP2PConfFile(const IpcSysJsonPara::P2PParam_t *pT2uPara, const char *host, int port)
{
    FILE *pSrc = NULL;
    char *pStr = NULL;
    char confpath[32];
    char uuid[64];
    char pHead[16] = {0};
    char pLast[256] = {0};
    char pTotal[1024] = {0};
	std::string strTotal;
    char pKey[256] = {0};

    char hostandport[256] = {0};

    int filesize = -1;
    struct stat statbuff;

    rs_sprintf_s(confpath, sizeof(confpath), "/tmp/T2uSvr.conf");
    rs_snprintf_s(uuid, sizeof(uuid), sizeof(uuid)-1, "uuid=%s", pT2uPara->Uid);
    rs_snprintf_s(hostandport, sizeof(hostandport), sizeof(hostandport)-1, "svraddr=%s\nsvrport=%d", host, port);

    if (stat(confpath, &statbuff) < 0)
    {
        return -1;
    }
    else
    {
        filesize = statbuff.st_size + 1;
    }
    pSrc = fopen(confpath, "r+");
    if (pSrc == NULL)
    {
        printf("func[%s] line  %d\n", __func__, __LINE__);
        return -1;
    }
    if (fread(pTotal, filesize, 1, pSrc) != 1)
    {
        printf("func[%s] line  %d\n", __func__, __LINE__);
        fclose(pSrc);
        return -1;
    }
    pTotal[filesize] = '\0';
    if ((pStr = strstr(pTotal, "uuid")) != NULL)
    {
        rs_memcpy_s(pHead, sizeof(pHead), pTotal, (pStr - pTotal));
    }
    if ((pStr = strstr(pTotal, "passwd")) != NULL)
    {
        if (strstr(pTotal, "svraddr") != NULL)
        {
            rs_memcpy_s(pLast, sizeof(pLast), pStr, (strstr(pTotal, "svraddr") - pStr));
        }
    }

    if ((pStr = strstr(pTotal, "svrkey")) != NULL)
    {
        rs_strcpy_s(pKey, sizeof(pKey), pStr);
    }

    //memset(pTotal, 0, sizeof(pTotal));
	strTotal += pHead;
	strTotal += uuid;
	strTotal += "\n";
	strTotal += pLast;
	strTotal += hostandport;
	strTotal += "\n";
	strTotal += pKey;
    /*strcat_s(pTotal, sizeof(pTotal), pHead);
	if((sizeof(pTotal) - strlen(pTotal)) > strlen(uuid))
	{
    	strcat_s(pTotal, sizeof(pTotal) - strlen(pTotal), uuid);
	}
	if((sizeof(pTotal) - strlen(pTotal)) > strlen("\n"))
	{
	    strcat_s(pTotal, sizeof(pTotal) - strlen(pTotal), "\n");
	}
	if((sizeof(pTotal) - strlen(pTotal)) > strlen(pLast))
	{
	    strcat_s(pTotal, sizeof(pTotal) - strlen(pTotal), pLast);
	}
	if((sizeof(pTotal) - strlen(pTotal)) > strlen(hostandport))
	{
	    strcat_s(pTotal, sizeof(pTotal) - strlen(pTotal), hostandport);
	}
	if((sizeof(pTotal) - strlen(pTotal)) > strlen("\n"))
	{
	    strcat_s(pTotal, sizeof(pTotal) - strlen(pTotal), "\n");
	}
	if((sizeof(pTotal) - strlen(pTotal)) > strlen(pKey))
	{
	    strcat_s(pTotal, sizeof(pTotal) - strlen(pTotal), pKey);
	}*/
    fclose(pSrc);

    pSrc = fopen(confpath, "w+");
    if (pSrc == NULL)
    {
        printf("func[%s] line  %d\n", __func__, __LINE__);
        return -1;
    }
    //if (fwrite(pTotal, strlen(pTotal), 1, pSrc) != 1)
    if (fwrite(strTotal.c_str(), strTotal.size(), 1, pSrc) != 1)
    {
        printf("func[%s] line  %d\n", __func__, __LINE__);
        fclose(pSrc);
        return -1;
    }

    if (pSrc)
    {
        fclose(pSrc);
        pSrc = NULL;
    }
    return 0;
}

static RS_S32 NetWriteLog(NET_LOG_INFO_S *plog, RSLOGH *para)
{
    MainThread *pCMainThread = (MainThread *)para;
    if (!pCMainThread)
    {
        return -1;
    }

    IpcLog_t stLog;
    rs_memset_s(&stLog, sizeof(IpcLog_t), 0, sizeof(IpcLog_t));

    switch (plog->type)
    {
    case NET_LT_CONFIG:
    {
        stLog.MainType = LOG_CONFIG;
        stLog.LogInfo.ConfigLog.result = plog->info.config.confResult;
        switch (plog->info.config.ConfigType)
        {
        case NET_CLT_SYSSET:
            stLog.SubType = CFG_SYSTEM;
            stLog.Operation = SYSTEM_MODIFY;
            break;
        case NET_CLT_OSDSET:
            stLog.SubType = CFG_LIVE;
            stLog.Operation = LIVE_MODIFY;
            break;
        case NET_CLT_USERSET:
            stLog.SubType = CFG_USER;
            stLog.Operation = USERPARA_MODIFY;
            break;
        case NET_CLT_ALARMSET:
            stLog.SubType = CFG_IOALARM;
            stLog.Operation = IOALARM_MODIFY;
            break;
        case NET_CLT_CLRSET:
            stLog.SubType = CFG_COLOR;
            stLog.Operation = COLOR_MODIFY;
            break;
        case NET_CLT_MDSET:
            stLog.SubType = CFG_MOTION;
            stLog.Operation = MOTION_MODIFY;
            break;
        case NET_CLT_COVERSET:
            stLog.SubType = CFG_PRIVACY_ZONE;
            stLog.Operation = PRIVACY_ZONE_MODIFY;
            break;
        case NET_CLT_NETSET:
            stLog.SubType = CFG_NET_SETTING;
            stLog.Operation = NET_SETTING_MODIFY;
            break;
        case NET_CLT_DDNSSET:
            stLog.SubType = CFG_DDNS;
            stLog.Operation = DDNS_MODIFY;
            break;
        case NET_CLT_TIMESET:
            stLog.SubType = CFG_DATE_TIME;
            stLog.Operation = DATE_TIME_MODIFY;
            break;
        case NET_CLT_RTSPSET:
            stLog.SubType = CFG_RTSP;
            stLog.Operation = RTSP_MODIFY;
            break;
        case NET_CLT_EMAILSET:
            stLog.SubType = CFG_EMAIL;
            stLog.Operation = EMAIL_MODIFY;
            break;
        case NET_CLT_NTPSET:
            stLog.SubType = CFG_NTP;
            stLog.Operation = NTP_MODIFY;
            break;
        case NET_CLT_CAMERASET:
            stLog.SubType = CFG_IMAGE_CONTROL;
            stLog.Operation = IMAGE_CONTROL_MODIFY;
            break;
        case NET_CLT_MOBILESTREAMSET:
            stLog.SubType = CFG_MOBILESTREAM;
            stLog.Operation = MOBILESTREAM_MODIFY;
            break;
        case NET_CLT_SUBSTREAMSET:
            stLog.SubType = CFG_SUBSTREAM;
            stLog.Operation = SUBSTREAM_MODIFY;
            break;
        case NET_CLT_MAINSTREAMSET:
            stLog.SubType = CFG_MAINSTREAM;
            stLog.Operation = MAINSTREAM_MODIFY;
            break;
        case NET_CLT_IPFILTER:
            stLog.SubType = CFG_IPFILTER;
            stLog.Operation = IPFILTER_MODIFY;
            break;
        case NET_CLT_FTPSET:
            stLog.SubType = CFG_FTP_UPLOAD;
            stLog.Operation = FTP_UPLOAD_MODIFY;
            break;
        case NET_CLT_PPPOE:
            stLog.SubType = CFG_NET_SETTING;
            stLog.Operation = NET_SETTING_MODIFY;
            break;
        case NET_CLT_GENERAL:
            return -1;
        case NET_CLT_DSTSET:
            stLog.SubType = CFG_DST;
            stLog.Operation = DST_MODIFY;
            break;
        case NET_CLT_MAINTAIN:
            stLog.SubType = CFG_MAINTAIN;
            stLog.Operation = MAINTAIN_MODIFY;
            break;
        case NET_CLT_DEFALUTEALL:
            stLog.SubType = CFG_DEFAULT;
            stLog.Operation = DEFAULT_MODIFY;
            break;
        case NET_CLT_VOICE_SET:
            stLog.SubType = CFG_AUDIO;
            stLog.Operation = AUDIO_MODIFY;
            break;
        case NET_CLT_VIDEO_BLIND:
            stLog.SubType = CFG_OD_MODIFY; // CFG_LENS_COVER;
            stLog.Operation = LENS_COVER_MODIFY;
            break;
        case NET_CLT_IPCROI:
            stLog.SubType = CFG_ROI;
            stLog.Operation = ROI_MODIFY;
            break;
        case NET_CLT_IPCIOALARM:
            stLog.SubType = CFG_IOALARM;
            stLog.Operation = IOALARM_MODIFY;
            break;
        case NET_CLT_RECSET:
            stLog.SubType = CFG_REC_PARAM;
            stLog.Operation = REC_PARAM_MODIFY;
            break;
        case NET_CLT_SCHEDULE:
            stLog.SubType = CFG_REC_SCHEDULE;
            stLog.Operation = REC_SCHEDULE_MODIDY;
            break;
        case NET_CLT_DISKSET:
            stLog.SubType = CFG_STORAGE;
            stLog.Operation = STORAGE_MODIFY;
            break;
        case NET_CLT_SOUND_ALARM:
            stLog.SubType = CFG_SD_MODIFY;
            stLog.Operation = SD_MODIFY;
            break;
        case NET_CLT_EVENTPUSHSET:
            stLog.SubType = CFG_EVENT_PUSH;
            stLog.Operation = EVENTPUSH_MODIFY;
            break;
        case NET_CLT_CAPTURE:
            stLog.SubType = CFG_CAPTRUE_MODIFY;
            stLog.Operation = CAPTRUE_MODIFY;
            break;
        case NET_CLT_DETERRENCE:
            stLog.SubType = CFG_DETERRENCE;
            stLog.Operation = DETERRENCE_MODIFY;
            break;
        case NET_CLT_INTELLIGENT:
            stLog.SubType = CFG_INTELLIGENT;
            stLog.Operation = INTELLIGENT_MODIFY;
            break;
        case NET_CLT_HTTPS:
            stLog.SubType = CFG_HTTPS;
            stLog.Operation = HTTPS_MODIFY;
            break;
        case NET_CLT_CLOUDSTORAGE:
            stLog.SubType = CFG_CLOUD_STORAGE;
            stLog.Operation = CLOUD_STORAGE_MODIFY;
            break;
        case NET_CLT_SIREN:
            stLog.SubType = CFG_SIREN;
            stLog.Operation = SIREN_MODIFY;
            break;
        case NET_CLT_CLOUDSERVICE:
            stLog.SubType = CFG_CLOUD_SERVICE;
            stLog.Operation = CLOUD_SERVICE;
            break;
        case NET_CLT_DISARMING:
            stLog.SubType = CFG_DISARMING;
            stLog.Operation = DISARMING_MODIFY;
            break;
        case NET_CLT_ACCESSCONTROL:
            stLog.SubType = CFG_ACCESSCONTROL;
            stLog.Operation = ACCESSCONTROL_MODIFY;
            break;
        default:
            return -1;
        }
        if (strstr(plog->info.config.ip, "::ffff:") != NULL)
        {
            rs_memcpy_s(stLog.LogInfo.ConfigLog.IPaddr, sizeof(stLog.LogInfo.ConfigLog.IPaddr), plog->info.config.ip + 7, strlen(plog->info.config.ip) - 7);
        }
        else
        {
            rs_memcpy_s(stLog.LogInfo.ConfigLog.IPaddr, sizeof(stLog.LogInfo.ConfigLog.IPaddr), plog->info.config.ip, sizeof(stLog.LogInfo.ConfigLog.IPaddr));
        }
        stLog.LogInfo.ConfigLog.userID = (RS_S8)UserManage::getUserIndex(plog->info.config.loginUserName);
        rs_memcpy_s(stLog.LogInfo.ConfigLog.UserName, sizeof(stLog.LogInfo.ConfigLog.UserName), plog->info.config.loginUserName, sizeof(stLog.LogInfo.ConfigLog.UserName));
        stLog.LogInfo.ConfigLog.ChnID = 0;
        Log::Instance()->SetLogInfoType(stLog.LogInfo.ConfigLog.LogInfoType, plog->info.config.client_type);
    }
    break;
    case NET_LT_ACCOUNT:
    {
        stLog.MainType = LOG_USER_LOCAL;
        stLog.LogInfo.UserLog.result = plog->info.account.optResult;
        switch (plog->info.account.AccountType)
        {
        case NET_ATLT_LOGIN:
            stLog.SubType = USER_LOGIN;
            if (plog->info.account.optResult == 0)
            {
                stLog.Operation = USER_LOGIN_SUCCESS;
            }
            else
            {
                stLog.Operation = USER_LOGIN_FAILED;
            }
            break;
        case NET_ATLT_LOGOUT:
            stLog.SubType = USER_LOGOUT;
            stLog.Operation = USER_QUIT;
            break;
        case NET_ATLT_ADD:
            stLog.SubType = USER_ADD;
            stLog.Operation = USER_MODIFIED;
            break;
        case NET_ATLT_DEL:
            stLog.SubType = USER_DEL;
            stLog.Operation = USER_MODIFIED;
            break;
        case NET_ATLT_MODIFY:
            stLog.SubType = USER_MODIFY;
            stLog.Operation = USER_MODIFIED;
            break;
        case NET_ATLT_LOCK:
            stLog.SubType = USER_LOCK;
            stLog.Operation = USER_LOGIN_LOCK;
            break;
        default:
            return -1;
        }

        if (strstr(plog->info.account.ip, "::ffff:") != NULL)
        {
            rs_memcpy_s(stLog.LogInfo.UserLog.IPaddr, sizeof(stLog.LogInfo.UserLog.IPaddr), plog->info.account.ip + 7, strlen(plog->info.account.ip) - 7);
        }
        else
        {
            rs_memcpy_s(stLog.LogInfo.UserLog.IPaddr, sizeof(stLog.LogInfo.UserLog.IPaddr), plog->info.account.ip, sizeof(stLog.LogInfo.UserLog.IPaddr));
        }

        stLog.LogInfo.UserLog.userID = (RS_S8)UserManage::getUserIndex(plog->info.account.loginUserName);
        rs_memcpy_s(stLog.LogInfo.UserLog.UserName, sizeof(stLog.LogInfo.UserLog.UserName), plog->info.account.loginUserName, sizeof(stLog.LogInfo.UserLog.UserName));
        break;
    }
    case NET_LT_RECORD:
    {
        if (plog->info.record.RecordType == NET_RLT_PLAYBACK)
        {
            stLog.MainType = LOG_RECORD;
            stLog.SubType = REC_PLAYBACK;
            stLog.Operation = RECORD_PLAYBACK;
            if (strstr(plog->info.account.ip, "::ffff:") != NULL)
            {
                rs_memcpy_s(stLog.LogInfo.RecordLog.IPaddr, sizeof(stLog.LogInfo.RecordLog.IPaddr), plog->info.account.ip + 7, strlen(plog->info.account.ip) - 7);
            }
            else
            {
                rs_memcpy_s(stLog.LogInfo.RecordLog.IPaddr, sizeof(stLog.LogInfo.RecordLog.IPaddr), plog->info.account.ip, sizeof(stLog.LogInfo.RecordLog.IPaddr));
            }
        }
        else if (plog->info.record.RecordType == NET_RLT_BACKUP)
        {
            stLog.MainType = LOG_RECORD;
            stLog.SubType = REC_BACKUP;
            stLog.Operation = RECORD_BACKUP;
            if (strstr(plog->info.account.ip, "::ffff:") != NULL)
            {
                rs_memcpy_s(stLog.LogInfo.RecordLog.IPaddr, sizeof(stLog.LogInfo.RecordLog.IPaddr), plog->info.account.ip + 7, strlen(plog->info.account.ip) - 7);
            }
            else
            {
                rs_memcpy_s(stLog.LogInfo.RecordLog.IPaddr, sizeof(stLog.LogInfo.RecordLog.IPaddr), plog->info.account.ip, sizeof(stLog.LogInfo.RecordLog.IPaddr));
            }
        }
        else
        {
            return 0;
        }
        break;
    }
    case NET_LT_STORAGE:
    {
        if (plog->info.storage.StorageType == NET_STLT_FORMAT)
        {
            stLog.MainType = LOG_STORAGE;
            stLog.SubType = STOR_FORMAT;
            stLog.Operation = STORAGE_FORMAT;
            stLog.LogInfo.StorageLog.Result = plog->info.storage.optResult;
            if (strstr(plog->info.storage.ip, "::ffff:") != NULL)
            {
                rs_memcpy_s(stLog.LogInfo.StorageLog.IPaddr, sizeof(stLog.LogInfo.StorageLog.IPaddr), plog->info.storage.ip + 7, strlen(plog->info.storage.ip) - 7);
            }
            else
            {
                rs_memcpy_s(stLog.LogInfo.StorageLog.IPaddr, sizeof(stLog.LogInfo.StorageLog.IPaddr), plog->info.storage.ip, sizeof(stLog.LogInfo.StorageLog.IPaddr));
            }
            rs_memcpy_s(stLog.LogInfo.StorageLog.UserName, sizeof(stLog.LogInfo.StorageLog.UserName), plog->info.storage.loginUserName, sizeof(stLog.LogInfo.StorageLog.UserName));
        }
    }
    break;
    case NET_LT_ALARM:
        return 0;  
        break;
    case NET_LT_SYSTEM:
        return 0;  
        break;
    default:
        return -1;
    }

    Log::Instance()->WriteLog(stLog);
    return 0;
}

static void getmodel(std::string &model, const char *producttype)
{
    model = "GU-CI-AC";
#ifdef _SDK_SC30KQ_128M_
    if (strcmp(producttype, "RS-CH356M4KGB-TF-LW28PW-M") == 0)
    {
        model += "5617E";
    }
    else if (strcmp(producttype, "RS-CH256M4CK-TF-LW36PW-M") == 0)
    {
        model += "5617T";
    }
    else if (strcmp(producttype, "RS-CH656M4RB-LW28PW-M") == 0)
    {
        model += "5617V";
    }
    else if (strcmp(producttype, "RS-CH356M4MCA-DF-W2812PW-A") == 0)
    {
        model += "5637E";
    }
    else if (strcmp(producttype, "RS-CH256M4ND-DF-W2812PW-A") == 0)
    {
        model += "5637T";
    }
    else if (strcmp(producttype, "RS-CH656M4FG-DF-W2812PW-A") == 0)
    {
        model += "5637V";
    }
    else
    {
        model = " ";
    }
#elif defined(_SDK_SC338Q_64M_)
    if (strcmp(producttype, "RS-CH348M7KGB-TF-L28PW-M") == 0)
    {
        model += "8616E";
    }
    else if (strcmp(producttype, "RS-CH248M7CK-TF-L36PW-M") == 0)
    {
        model += "8616T";
    }
    else if (strcmp(producttype, "RS-CH648M7RB-L28W-M") == 0)
    {
        model += "8616V";
    }
    else
    {
        model = " ";
    }
#endif
}

RS_S32 MainThread::WebUserOptWriteLog(RS_VOID *plog)
{
    return NetWriteLog((NET_LOG_INFO_S *)plog, (void *)this);
}

#ifdef _SUPPORT_AUTHORIZATION_
inline RS_VOID MainThread::InitAuthorization()
{
    RS_S8 s8Cmd[64] = {0};
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cp -f /mnt/passwd* %s/etc/ppp/", SYSTEM_PATH);
    Cmder::system(s8Cmd);
}
#else
inline RS_VOID MainThread::InitNonAuthorization()
{
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9856X__)
    Cmder::system("devmem 0xf0290004 32 0x00");
#elif defined(__PLATFORM_AX620__)
    Cmder::system("ax_lookat 0x0226003C -s 0x00060094");
#else
    Cmder::system("riu_w 0x0e 0x09 0x00");
#endif
}
#endif

RS_VOID MainThread::SetMinFreeBytes()
{
#if defined(_SDK_NT98525_) || defined(_SDK_SC339G_128M_)
    Cmder::system("echo 8192 > /proc/sys/vm/min_free_kbytes");
#elif defined(_SDK_SC338Q_64M_) || defined(_SDK_SC30KQ_128M_)
    Cmder::system("echo 4096 > /proc/sys/vm/min_free_kbytes");
#endif
}

void MainThread::config56xWifi()
{
    SGVector<char> device_param(sizeof(IpcSysJsonPara::RsIpcDeviceParam_t), 0x0);
    if (!FlashManage::Instance()->ReadFlash(FlashManage::MainNormalParam_E, (RS_VOID *)device_param.data(), device_param.size()))
    {
        DEBUG("param_type:[%d] read error, default all param ...", FlashManage::MainNormalParam_E);
        return;
    }

    IpcSysJsonPara::RsIpcDeviceParam_t *pstIpcDeviceParam = (IpcSysJsonPara::RsIpcDeviceParam_t *)device_param.data();
    DEBUG("test login 111111111111111 ssid = %s pass = %s", pstIpcDeviceParam->ssid_after_autotest, pstIpcDeviceParam->psk_after_autotest);
    if ((pstIpcDeviceParam->ssid_after_autotest[0] == 0) || (pstIpcDeviceParam->ssid_after_autotest[0] > 0x7f))
    {
        CDEBUG(DBG_COLOR_PURPLE, "         ，    。");
        return;
    }

     
    pIpcJParmManage().InitSysParam();

    IpcSysJsonPara::KeyParam_t stKeyParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);
    stKeyParam.SensorType = (SensorType_E)ProductType::Instance()->GetProductTypeInfo()->sensorType[0];
    stKeyParam.ChipType = (ChipType_E)ProductType::Instance()->GetProductTypeInfo()->chipType;
    stKeyParam.MainBoardType = GetMainBoardType();
    stKeyParam.DeviceTypeCode = RSIPC_DEVICE_CODE;
    RS_BOOL IsKeyParamVerChange = RS_FALSE;

    stKeyParam.SupportSdCard = pIpcJParmManage().getFuncSwitch()->RecToFileEnable;

    ReadOnlyparam_t stReadOnlyPram;
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyPram);
}

RS_VOID MainThread::InitSystem()
{
#ifdef _SUPPORT_NETWORK_WIFI_56X_
    if (pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
    {
        config56xWifi(); 
    }
#endif

#ifdef USE_IOSERVICE_POOL
    IoSThreadPool::instance();
#endif

#ifdef _SUPPORT_AUTHORIZATION_
    InitAuthorization();
#else
    InitNonAuthorization();
#endif

    InitHAL();
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
    if (pIpcJParmManage().getFuncSwitch()->LedStatuMode)
    {
        LedManage::Instance()->InitLedManage();
    }
#endif

#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
    OpteeManage::Instance()->Init();
#endif

#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
    WriteSSHHost();
#endif
    SensorManage::Instance()->ConfigSensor();
#ifdef _SUPPORT_INT_V3_
    CIntelligent::Instance()->ConfigSupportFuncType();
#endif

    InitSysParam();

#ifdef _SUPPORT_AUTO_MAINTENANCE_
    AutoMaintenance::Instance()->InitAutoMaintenance();
#endif

#if defined(SUPPORT_VE_VIRTUAL_I)
#if defined(_SDK_SC327DE_128M_)
    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] != SENSOR_SC2330 &&
        ProductType::Instance()->GetProductTypeInfo()->sensorType[0] != SENSOR_IMX307_2M)
    {
        IpcSysJsonPara::FuncSwitch_t *pstTmpFuncSwitch = const_cast<IpcSysJsonPara::FuncSwitch_t *>(pIpcJParmManage().getFuncSwitch());
        pstTmpFuncSwitch->VirtualIFrameEnable = RS_FALSE;
    }
#elif defined(__PLATFORM_NT9856X__)
    IpcSysJsonPara::FuncSwitch_t *pstTmpFuncSwitch = const_cast<IpcSysJsonPara::FuncSwitch_t *>(pIpcJParmManage().getFuncSwitch());
    pstTmpFuncSwitch->VirtualIFrameEnable = RS_FALSE;
#endif
#endif

    SysTimeManage::Init();

    if (pIpcJParmManage().getFuncSwitch()->LogEnable)
    {
#ifdef _SUPPORT_AUDITLOG_TO_TMP_
        C_AuditLog::Instance()->InitAuditLog();
#endif
        InternalLogManage::instance().Init();
    }

    InitRsBuffer();

    SdkCpManage::Instance()->Init();

    
#ifdef __PLATFORM_NT9853X__
    if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
    {
        Doorbell::DoorbellManage::Instance()->PlayPowerOnPrompt();
    }
#endif

#if defined(_SUPPORT_NETHDD_) || !defined(_SDK_FLASH_8M_)
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
    {
        InitStorageDevice();
    }
#endif

#ifdef _SUPPORT_SNAP_
    InitSnap();
#endif

#ifdef _SUPPORT_ZBAR_QRCODE_
    QrcodeDetect::Instance()->Init();
#endif

#ifndef __PLATFORM_AX620__
    if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable &&
        (pIpcJParmManage().getFuncSwitch()->FishEyeEnable == 0) &&
        (pIpcJParmManage().getFuncSwitch()->DoubleEyeEnable == 0))
    {
        InitZoomFocus();
    }
#endif

#ifdef _SUPPORT_RS_FOCUS_
    if (pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
    {
        InitZoomFocus();
    }
#endif

#if defined(__RS_DOME__)
    InitDomeManage();
#endif

    
    DisarmManage::Instance()->Init();

    LightSiren_Manager::Instance()->Init();

    CheckNet::Instance()->InitCheckNet();
    InitNetwork();
    if (CHECK_PPPOE != CheckNet::Instance()->GetCheckNetState())
    {
        CheckNet::Instance()->ModifyCheckNetState(NORMAL);
    }

#ifdef _SUPPORT_SYSTEM_LULLABY_
    
    if (pIpcJParmManage().getFuncSwitch()->SupportLullaby)
    {
        LullabyManage::Instance()->InitLullabyManage();
    }
#endif

    event_func::EventFuncSchedule::Instance()->InitEventFuncSchedule();

#ifdef _SUPPORT_RSP2P_
    CloseP2P();
    InitRSP2P();
#endif

#ifdef _SUPPORT_NETWORK_P2PPUSH_
    InitP2PHandle();
    InitP2PPush();
#endif

    SetCgiFileParam();

#ifdef _SUPPORT_FTPUPGRADE_
    const IpcSysJsonPara::FtpUpgradeParam_t *pstFtpUpgradeParam = NULL;
    GetStructPtrM(pstFtpUpgradeParam, IpcSysJsonPara::FtpUpgradeParam_t, IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
    if (pIpcJParmManage().getFuncSwitch()->FtpUpgradeEnable && pstFtpUpgradeParam->FtpAutoTestSwitch)
    {
        Upgrade::Instance()->StartCheckServerFirmwareVersion();
    }
#endif

    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable)
    {
        CheckLegitimacy_SirenData();
    }

    AlarmManage::Instance()->Init();

    
#ifdef __PLATFORM_NT9853X__
    if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
    {
        Doorbell::AntiTamper::Instance()->Init();
        Doorbell::CallButton::Instance()->Init();
        Doorbell::LockRelay::Instance()->Init();
    }
#endif

#ifdef _SUPPORT_NFC_
    NfcManage::Instance()->Init();
#endif

#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
    if (pIpcJParmManage().getFuncSwitch()->SupportPTZ)
    {
        PtzManage_Consumer::Instance()->InitPtzManage(); 
    }
#endif

#ifndef NOT_SUPPORT_CVBS
#if defined(_SDK_NT98525_) || defined(_SDK_NT98528_) || defined(_SDK_NT98529_) || defined(__PLATFORM_MTK_SSC379G__)
    const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
    GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    if (pstCamera->FlickerCtrl)
    {
        CommonDevFuncs::Instance()->configTP2802Device(true);
    }
    else
    {
        CommonDevFuncs::Instance()->configTP2802Device(false);
    }
#endif
#endif

#ifndef __PLATFORM_MTK_SSC335X__
    InitSimpleServer();
#endif

#ifdef _SUPPORT_STRESSTEST_
    Stresstest::Instance()->StressStart();
#endif


#ifdef _SUPPORT_RS_FOCUS_
    if (pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
    {
        InitFocusMode();
    }
#endif

#if defined(_SUPPORT_RTMP_)
    const IpcSysJsonPara::Rtmp_t *stRtmp_t = NULL;
    GetStructPtrM(stRtmp_t, IpcSysJsonPara::Rtmp_t, IpcSysJsonPara::TYPE_NETWORK_RTMP);
    if (stRtmp_t->rtmp_switch == 1)
    {
        DEBUG("RTMP start!\n");
        Rtmp_push_av::Instance()->startRtmp();
    }
#endif

    const IpcSysJsonPara::LogCollectParam_t *logcollectparam = NULL;
    GetStructPtrM(logcollectparam, IpcSysJsonPara::LogCollectParam_t, IpcSysJsonPara::TYPE_LOG_COLLECT);
    if (logcollectparam->logcollectenable == 1)
    {
        CDEBUG(DBG_COLOR_RED, "startSer logcollect");
        UnixSocket_SER::Instance()->startSer();
    }

#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
    if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable &&
        MediaManage::HasChnSupportCover())
    {
        PrivacyZone::Instance()->Init();
    }
#endif

#ifdef _SUPPORT_NETWORK_P2PPUSH_
    
    FILE *fp;
    char buffer[128] = {0};
    fp = popen("cat /tmp/p2pState.dat", "r");
    fgets(buffer, sizeof(buffer), fp);
    CDEBUG(DBG_COLOR_RED, "Connect cloud buffer = %s", buffer);
    pclose(fp);
    int p2pStatus = atoi(buffer);

#ifdef _SUPPORT_DEVICE_LEDSTATUS_
    if (pIpcJParmManage().getFuncSwitch()->LedStatuMode && p2pStatus == 1)
    {
        LedManage::Instance()->SetStatus(LedManage::WIFI_CONNECTED);
    }
#endif
#endif
}

RS_VOID MainThread::FeedDog()
{
    if (CreateDetachedThread(toFeedDog, this) < 0)
    {
        DEBUG("FeedDog create thread failed!\n");
    }
}

RS_BOOL MainThread::InitHAL()
{
    if (RS_TRUE == InitGPIO())
    {
        DEBUG("InitGPIO success!");
    }
    else
    {
        DEBUG("InitGPIO failed!");
    }

    
#ifdef __PLATFORM_NT9853X__
    if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
    {
        Doorbell::IndicatorLight::Instance()->Init();
        Doorbell::IndicatorLight::Instance()->Ctrl(Doorbell::IndicatorLight::ALWAYS_ON_E, Doorbell::IndicatorLight::BLUE_E);
    }
#endif

    
    unsigned char u8IrNear = 0, u8IrFar = 0, u8VisibleNear = 0, u8VisibleFar = 0;
    if (pIpcJParmManage().getFuncSwitch()->IRlightEnable &&
        pIpcJParmManage().getFuncSwitch()->LEDType)
    {
        u8IrNear = pIpcJParmManage().getFuncSwitch()->LED1ControlType ? 2 : 1;

        if (pIpcJParmManage().getFuncSwitch()->LEDType == 2)
        {
            u8IrFar = pIpcJParmManage().getFuncSwitch()->LED2ControlType ? 2 : 1;
        }
    }
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag ||
        pIpcJParmManage().getFuncSwitch()->WarmLightEnable)
    {
        if (pIpcJParmManage().getFuncSwitch()->WhiteLightControlType ||
            pIpcJParmManage().getFuncSwitch()->WarmLightControlType)
        {
            u8VisibleNear = 2;
        }
        else
        {
            u8VisibleNear = 1;
        }
    }
#if defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC379G__)
    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable &&
        (pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1))
#else
    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable ||
        (pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1))
#endif
    {
        u8VisibleFar = 2;
    }
    if (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
    {
        EnforcerLight::Instance()->Init();
    }
    IrLight::Instance()->Init(u8IrNear, u8IrFar, pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable);
    VisibleLight::Instance()->Init(u8VisibleNear, u8VisibleFar);

    
    bool bIrCutOrder = pIpcJParmManage().getFuncSwitch()->IRCutOrder ? true : false;
#if defined(__PLATFORM_NT9852X__) && !defined(__RS_DOME__)
    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] != SENSOR_SC4210 &&
        ProductType::Instance()->GetProductTypeInfo()->sensorType[0] != SENSOR_SC850SL &&
        ProductType::Instance()->GetProductTypeInfo()->sensorType[0] != SENSOR_OS08C10)
    {
        bIrCutOrder = false;
    }
#elif defined(__RS_DOME__)
#ifdef _SDK_NT98528_
    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_SC8238_4K)
    {
        bIrCutOrder = false;
    }
    else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_SC200AI)
    {
        bIrCutOrder = pIpcJParmManage().getFuncSwitch()->IRCutOrder ? false : true;
    }
#elif defined(_SDK_NT98525_)
    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_SC500AI ||
        ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_SC200AI)
    {
        bIrCutOrder = pIpcJParmManage().getFuncSwitch()->IRCutOrder ? false : true;
    }
#endif
#ifdef __PLATFORM_NT9852X__
    if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome &&
        (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusGdT5097NlenFg_6))
    {
        bIrCutOrder = pIpcJParmManage().getFuncSwitch()->IRCutOrder ? false : true;
    }
#endif
#endif
    IrCut::Instance()->Init(pIpcJParmManage().getFuncSwitch()->OneIRCutGpio, bIrCutOrder);

    if (pIpcJParmManage().getFuncSwitch()->SupportDigitalAntiShake &&
        pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct &&
        ProductType::Instance()->GetProductTypeInfo()->sensorType[0] != SENSOR_SC8238_4K &&
        ProductType::Instance()->GetProductTypeInfo()->sensorType[0] != SENSOR_OS08C10)
    {
        
        Cmder::system("insmod /lib/modules/4.19.91/hdal/kflow_dis/kflow_dis.ko");
    }

#ifndef NOT_SUPPORT_CVBS
    if (!pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
    {
        
        DEBUG("load gpioi2c_tp2803.ko");
        Cmder::system("insmod /mnt/autofocus/gpioi2c_tp2803.ko");
    }
#endif

#if defined(_SUPPORT_RS_FOCUS_) && defined(__PLATFORM_MTK_SSC379G__)
    if (pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
    {
        
        Cmder::system("insmod /mnt/autofocus/mtr_ms41968m_ssc379g.ko mtr_cfg_path=/mnt/autofocus/mtr_an41968_ssc379g_af.cfg");
    }
#endif

#if !defined(__PLATFORM_AX620__)
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        
        SpeakerManage::Instance()->Control(false);
    }

    if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum || pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
    {
        ioalarm::Instance()->Init();
    }
#endif

    if (pIpcJParmManage().getFuncSwitch()->KeyBoardEnable &&
        (pIpcJParmManage().getFuncSwitch()->AutoFocusEnable || pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable))
    {
        afkey::Instance()->Init();
    }

    CommonDevFuncs::Instance()->initTP2802Device();

     
#ifndef _SUPPORT_NFS_DEBUG_
    if (WatchDog::Instance()->open())
    {
#if defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || \
    defined(__PLATFORM_MTK_SSC327DE__)
        WatchDog::Instance()->setTimeOut(200 * 1000);
#elif defined(__PLATFORM_NT9853X__)
        WatchDog::Instance()->setTimeOut(120 * 1000);
#else
        WatchDog::Instance()->setTimeOut(60 * 1000);
#endif
    }
#endif

    if (pIpcJParmManage().getFuncSwitch()->SupportDefogFan)
    {
        defogfan::Instance()->Init();
    }
#if defined(_SDK_NT98525_) || defined(_SDK_NT98529_)
    if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
    {
        lightcoupling::Instance()->Init();
    }
#endif

#ifndef _SUPPORT_DEV_AUTOTEST_
    SoftDog::Instance()->Init();

    if (pIpcJParmManage().getFuncSwitch()->ReFactoryEnable)
    {
        ReFactory::Instance()->Init();
    }
#endif

    return RS_TRUE;
}

RS_BOOL MainThread::InitGPIO()
{
    DEBUG("OK");

#if defined(__PLATFORM_MTK_SSC339G__)
#if defined(_SDK_SC338Q_64M_) || defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_)
    if (pIpcJParmManage().getFuncSwitch()->PirEnable == RS_TRUE)
    {
        IPC_HAL_GPIO_SetDir(11, 0, 0); 
    }
#else
    if (pIpcJParmManage().getFuncSwitch()->PirEnable == RS_TRUE)
    {
        IPC_HAL_GPIO_SetDir(12, 0, 0); 
    }
#endif
#elif defined(__PLATFORM_MTK_SSC327DE__)
#ifdef _SUPPORT_NETWORK_WIFI_
    if (pIpcJParmManage().getFuncSwitch()->WirelessEnable || pIpcJParmManage().getFuncSwitch()->WifiEnable)
    {
        IPC_HAL_GPIO_SetDir(0, 0, 1); // green led
        IPC_HAL_GPIO_SetDir(1, 0, 1); // red
    }
#endif

    if (pIpcJParmManage().getFuncSwitch()->PirEnable == RS_TRUE)
    {
#ifdef _SUPPORT_NETWORK_WIFI_
        IPC_HAL_GPIO_SetDir(62, 0, 1); 
#else
        IPC_HAL_GPIO_SetDir(62, 0, 0); 
#endif
    }
#elif defined(__PLATFORM_MTK_SSC335X__)
    if (pIpcJParmManage().getFuncSwitch()->PirEnable == RS_TRUE)
    {
        IPC_HAL_GPIO_SetDir(79, 0, 0); 
    }
#endif
    return RS_TRUE;
}

#ifdef _SUPPORT_RSPUSH_
RS_VOID MainThread::keydev_reset_cb(bool b_ret)
{
    if (b_ret)
    {
        IpcSysJsonPara::KeyParam_t stKeyParam;

        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);
        stKeyParam.KeyResetUnbindFlag = 2;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam, true);
        DEBUG("OK");
    }
    else
    {
        DEBUG("Error");
    }

    return;
}
#endif

RS_BOOL MainThread::InitSysParam()
{
     
    pIpcJParmManage().InitSysParam();

    
    
#ifdef __PLATFORM_NT9853X__
    if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
    {
        SensorManage::Instance()->ConfigSensor();
#ifdef _SUPPORT_INT_V3_
        CIntelligent::Instance()->ConfigSupportFuncType();
#endif
    }
#endif

    IpcSysJsonPara::OnvifParam_t stOnvifParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam);
    IpcSysJsonPara::KeyParam_t stKeyParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);
    stKeyParam.SensorType = (SensorType_E)ProductType::Instance()->GetProductTypeInfo()->sensorType[0];
    stKeyParam.ChipType = (ChipType_E)ProductType::Instance()->GetProductTypeInfo()->chipType;
    stKeyParam.MainBoardType = GetMainBoardType();
    stKeyParam.DeviceTypeCode = RSIPC_DEVICE_CODE;
    RS_BOOL IsKeyParamVerChange = RS_FALSE;

    stKeyParam.SupportSdCard = pIpcJParmManage().getFuncSwitch()->RecToFileEnable;

    ReadOnlyparam_t stReadOnlyPram;
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyPram);

    char stringTmp[64] = {0};
    rs_sprintf_s(stringTmp, sizeof(stringTmp), "%02X:%02X:%02X:%02X:%02X:%02X",
                 (stReadOnlyPram.MacAddr[0] & 0xFF), (stReadOnlyPram.MacAddr[1] & 0xFF),
                 (stReadOnlyPram.MacAddr[2] & 0xFF), (stReadOnlyPram.MacAddr[3] & 0xFF),
                 (stReadOnlyPram.MacAddr[4] & 0xFF), (stReadOnlyPram.MacAddr[5] & 0xFF));
    rs_sprintf_s(stOnvifParam.DeviceScope.onvifScopes[12], sizeof(stOnvifParam.DeviceScope.onvifScopes[12]), "onvif://www.onvif.org/Profile/MAC/%s", stringTmp);
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam, false);

     
    if (stReadOnlyPram.product_magic == 0x41545046)
    {
        CDEBUG(DBG_COLOR_RED, "IS Update from Equipment package!!!");
        // stReadOnlyPram.product_magic = 0x544D5046;
        IpcSysJsonPara::NetGeneralParam_t netParam;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam);

        SET_BIT(&netParam.NetworkMode, DHCP);
        CLR_BIT(&netParam.NetworkMode, STATIC);

        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam, true);
    }
    if (memcmp(stKeyParam.ProductType, stReadOnlyPram.ProductType, sizeof(stReadOnlyPram.ProductType)) != 0)
    {
        rs_memcpy_s(stKeyParam.ProductType, sizeof(stKeyParam.ProductType), stReadOnlyPram.ProductType, sizeof(stKeyParam.ProductType));
    }

    if (memcmp(stKeyParam.DeviceName, stReadOnlyPram.DeviceName, sizeof(stReadOnlyPram.DeviceName)) != 0)
    {
        IsKeyParamVerChange = RS_TRUE;
        rs_memcpy_s(stKeyParam.DeviceName, sizeof(stKeyParam.DeviceName), stReadOnlyPram.DeviceName, sizeof(stKeyParam.DeviceName));
    }

    if (memcmp(stKeyParam.DeviceType, stReadOnlyPram.DeviceType, sizeof(stReadOnlyPram.DeviceType)) != 0)
    {
        rs_memcpy_s(stKeyParam.DeviceType, sizeof(stKeyParam.DeviceType), stReadOnlyPram.DeviceType, sizeof(stKeyParam.DeviceType));
    }

    if (memcmp(stKeyParam.MainBoard, stReadOnlyPram.MainBoardType, sizeof(stKeyParam.MainBoard)) != 0)
    {
        rs_memcpy_s(stKeyParam.MainBoard, sizeof(stKeyParam.MainBoard), stReadOnlyPram.MainBoardType, sizeof(stKeyParam.MainBoard));
    }

    
    {
        
        char s8UbootVer[24]{}, s8KernelVer[24]{}, s8RootfsVer[24]{};
        IPC_HAL_GET_VERSION(s8UbootVer, s8KernelVer, s8RootfsVer, RS_FALSE);

        
        if (strcmp(s8UbootVer, stKeyParam.BootVer))
        {
            IsKeyParamVerChange = RS_TRUE;
            CDEBUG(DBG_COLOR_YELLOW, "correct uboot version %s -> %s", stKeyParam.BootVer, s8UbootVer);
            rs_memset_s(stKeyParam.BootVer, sizeof(stKeyParam.BootVer), 0, sizeof(stKeyParam.BootVer));
            rs_memcpy_s(stKeyParam.BootVer, sizeof(stKeyParam.BootVer), s8UbootVer, sizeof(s8UbootVer));
        }
        if (strcmp(s8KernelVer, stKeyParam.KernelVer))
        {
            IsKeyParamVerChange = RS_TRUE;
            CDEBUG(DBG_COLOR_YELLOW, "correct kernel version %s -> %s", stKeyParam.KernelVer, s8KernelVer);
            rs_memset_s(stKeyParam.KernelVer, sizeof(stKeyParam.KernelVer), 0, sizeof(stKeyParam.KernelVer));
            rs_memcpy_s(stKeyParam.KernelVer, sizeof(stKeyParam.KernelVer), s8KernelVer, sizeof(s8KernelVer));
        }
        if (strcmp(s8RootfsVer, stKeyParam.RootfsVer))
        {
            IsKeyParamVerChange = RS_TRUE;
            CDEBUG(DBG_COLOR_YELLOW, "correct rootfs version %s -> %s", stKeyParam.RootfsVer, s8RootfsVer);
            rs_memset_s(stKeyParam.RootfsVer, sizeof(stKeyParam.RootfsVer), 0, sizeof(stKeyParam.RootfsVer));
            rs_memcpy_s(stKeyParam.RootfsVer, sizeof(stKeyParam.RootfsVer), s8RootfsVer, sizeof(s8RootfsVer));
        }

        
        {
            std::string sVersion = pIpcJParmManage().getFuncSwitch()->AppVersion;

            if (std::string::npos == sVersion.find("-"))
            {
                CDEBUG(DBG_COLOR_RED, "sVersion = %s invaild", sVersion.c_str());
            }
            else
            {
                sVersion = std::string("V") + sVersion.substr(sVersion.find_last_of("-") + 1);

                if (strcmp(sVersion.c_str(), stKeyParam.AppVer))
                {
                    IsKeyParamVerChange = RS_TRUE;
                    CDEBUG(DBG_COLOR_YELLOW, "correct app version %s -> %s", stKeyParam.AppVer, sVersion.c_str());
                    rs_memset_s(stKeyParam.AppVer, sizeof(stKeyParam.AppVer), 0, sizeof(stKeyParam.AppVer));
                    rs_memcpy_s(stKeyParam.AppVer, sizeof(stKeyParam.AppVer), sVersion.c_str(), sVersion.size());
                }
            }
        }

        
        {
            std::string sVersion = pIpcJParmManage().getFuncSwitch()->IEVersion;

            if (std::string::npos == sVersion.find("-"))
            {
                CDEBUG(DBG_COLOR_RED, "sVersion = %s invaild", sVersion.c_str());
            }
            else
            {
                sVersion = std::string("V") + sVersion.substr(sVersion.find_last_of("-") + 1);

                if (strcmp(sVersion.c_str(), stKeyParam.IEVer))
                {
                    IsKeyParamVerChange = RS_TRUE;
                    CDEBUG(DBG_COLOR_YELLOW, "correct www version %s -> %s", stKeyParam.IEVer, sVersion.c_str());
                    rs_memset_s(stKeyParam.IEVer, sizeof(stKeyParam.IEVer), 0, sizeof(stKeyParam.IEVer));
                    rs_memcpy_s(stKeyParam.IEVer, sizeof(stKeyParam.IEVer), sVersion.c_str(), sVersion.size());
                }
            }
        }

        
        if (strcmp(pIpcJParmManage().getFuncSwitch()->LogoVersion, stKeyParam.LogoVer))
        {
            IsKeyParamVerChange = RS_TRUE;
            CDEBUG(DBG_COLOR_YELLOW, "correct logo version %s -> %s", stKeyParam.LogoVer, pIpcJParmManage().getFuncSwitch()->LogoVersion);
            rs_memset_s(stKeyParam.LogoVer, sizeof(stKeyParam.LogoVer), 0, sizeof(stKeyParam.LogoVer));
            rs_memcpy_s(stKeyParam.LogoVer, sizeof(stKeyParam.LogoVer),
                        pIpcJParmManage().getFuncSwitch()->LogoVersion, sizeof(pIpcJParmManage().getFuncSwitch()->LogoVersion));
        }

        
#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
        {
            
            std::ifstream fs("/attach/attach_info.json", std::ios::binary);
            if (fs.is_open())
            {
                
                std::stringstream sData;
                sData << fs.rdbuf();

                
                hl::json::document jdInfoObj;
                jdInfoObj.Parse(sData.str().c_str());
                if ((false == jdInfoObj.IsObject()) || (false == jdInfoObj.HasMember("version")) ||
                    (false == jdInfoObj["version"].IsString()))
                {
                    CDEBUG(DBG_COLOR_RED, "jdInfoObj invaild");
                }
                else
                {
                    std::string sVersion = jdInfoObj["version"].GetString();
                    if (std::string::npos == sVersion.find("_"))
                    {
                        CDEBUG(DBG_COLOR_RED, "sVersion = %s invaild", sVersion.c_str());
                    }
                    else
                    {
                        sVersion = std::string("V") + sVersion.substr(sVersion.find_last_of("_") + 1);

                        if (strcmp(sVersion.c_str(), stKeyParam.AttachVer))
                        {
                            IsKeyParamVerChange = RS_TRUE;
                            CDEBUG(DBG_COLOR_YELLOW, "correct attach version %s -> %s", stKeyParam.AttachVer, sVersion.c_str());
                            rs_memset_s(stKeyParam.AttachVer, sizeof(stKeyParam.AttachVer), 0, sizeof(stKeyParam.AttachVer));
                            rs_memcpy_s(stKeyParam.AttachVer, sizeof(stKeyParam.AttachVer), sVersion.c_str(), sVersion.size());
                        }
                    }
                }
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "Open /attach/attach_info.json failed");
            }
        }
#endif
    }

    if (stReadOnlyPram.MacAddr[0] == 0x00 && stReadOnlyPram.MacAddr[1] == 0x11 && stReadOnlyPram.MacAddr[2] == 0x22 &&
        stReadOnlyPram.MacAddr[3] == 0x33 && stReadOnlyPram.MacAddr[4] == 0x44 && stReadOnlyPram.MacAddr[5] == 0x55) 
    {
        struct timespec t;
        clock_gettime(CLOCK_MONOTONIC, &t);
        
        unsigned char *ptime = (unsigned char *)&t.tv_nsec;

        stKeyParam.MacAddr[0] = 0x00;
        stKeyParam.MacAddr[1] = 0x23;
        stKeyParam.MacAddr[2] = 0x63;
        stKeyParam.MacAddr[3] = ptime[0]%178;
        stKeyParam.MacAddr[4] = ptime[1]%226;
        stKeyParam.MacAddr[5] = ptime[2]%234;
    }
    else
    {
        rs_memcpy_s(stKeyParam.MacAddr, 6, stReadOnlyPram.MacAddr, 6);
    }

    rs_memcpy_s(stKeyParam.ServiceID, sizeof(stKeyParam.ServiceID), stReadOnlyPram.serialNum, sizeof(stKeyParam.ServiceID));
    rs_memcpy_s(stKeyParam.ServiceIDEx, sizeof(stKeyParam.ServiceIDEx), stReadOnlyPram.SnNum, sizeof(stKeyParam.ServiceIDEx));

    DEBUG("keyParam.DeviceName=%s, DeviceType=%s, MainBoard=%s", stKeyParam.DeviceName, stKeyParam.DeviceType, stKeyParam.MainBoard);
    DEBUG("keyParam.ClientPort=%d, WebPort=%d", stKeyParam.ClientPort, stKeyParam.WebPort);

    if (0 != memcmp(stKeyParam.KeyParamFlag, "KV", 2))
    {
        rs_memcpy_s(stKeyParam.KeyParamFlag, 2, "KV", 2);
        if (stKeyParam.KeyParamVer < KeyParamVerNo)
        {
            DEBUG("KeyParamFlag and KeyParamVer is both different");

            stKeyParam.KeyParamVer = KeyParamVerNo;
            IsKeyParamVerChange = RS_TRUE;
        }
        else
        {
            stKeyParam.KeyParamVer = KeyParamVerNo;
            IsKeyParamVerChange = RS_TRUE;
        }
    }
    else
    {
        if (stKeyParam.KeyParamVer < KeyParamVerNo)
        {
            DEBUG("KeyParamVer is different");

            stKeyParam.KeyParamVer = KeyParamVerNo;
            IsKeyParamVerChange = RS_TRUE;
        }
        else if (stKeyParam.KeyParamVer > KeyParamVerNo)
        {
            IsKeyParamVerChange = RS_TRUE;
            stKeyParam.KeyParamVer = KeyParamVerNo;
        }
    }

    if (stKeyParam.CurLanguage == 0x001f)
    {
        if (pIpcJParmManage().getFuncSwitch()->LanguageMaskExtend != 0x1)
        {
            stKeyParam.CurLanguage = pIpcJParmManage().getFuncSwitch()->CurLanguage;
        }
    }
    else
    {
        if (!((1 << stKeyParam.CurLanguage) & pIpcJParmManage().getFuncSwitch()->LanguageMask))
        {
            stKeyParam.CurLanguage = pIpcJParmManage().getFuncSwitch()->CurLanguage;
        }
    }

    if (ParamEncryptType != stKeyParam.ParamType)
    {
        stKeyParam.ParamType = ParamEncryptType;
    }

    stKeyParam.IECustom = pIpcJParmManage().getFuncSwitch()->IECustomer;
    stKeyParam.CurLanguage = pIpcJParmManage().getFuncSwitch()->CurLanguage;
    stKeyParam.LanguageMask = pIpcJParmManage().getFuncSwitch()->LanguageMask;
    rs_memset_s(&stKeyParam.UpgradeAddr, sizeof(stKeyParam.UpgradeAddr), 0, sizeof(stKeyParam.UpgradeAddr));

    if (IsKeyParamVerChange)
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam, true);
    }
    else
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam, false);
    }

    if (pIpcJParmManage().getFuncSwitch()->HidenGPIOAuto == RS_TRUE)
    {
        IpcSysJsonPara::CameraParam_t stCamera[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            stCamera[i].IRCutMode = (stCamera[i].IRCutMode == 0) ? 3 : stCamera[i].IRCutMode;
        }
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera, false);

        if (pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable == RS_TRUE)
        {
            IpcSysJsonPara::CameraParam_t stCameraNight[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNight);
            for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
            {
                stCameraNight[i].IRCutMode = (stCameraNight[i].IRCutMode == 0) ? 3 : stCameraNight[i].IRCutMode;
            }
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNight, false);
        }
    }

    if (pIpcJParmManage().getFuncSwitch()->AGCSliderEnable)
    {
        const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
        GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
        if (!CHK_BIT(&pstCamera->NewParamUsedCheck, 1))
        {
            IpcSysJsonPara::CameraParam_t stCamera[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
            for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
            {
                if (stCamera[i].GainControlMode == 0)
                {
                    stCamera[i].GainControlMode = 1;
                }
                else if (stCamera[i].GainControlMode == 1)
                {
                    stCamera[i].GainControlMode = 32;
                }
                else if (stCamera[i].GainControlMode == 2)
                {
                    stCamera[i].GainControlMode = 64;
                }
                else if (stCamera[i].GainControlMode == 3)
                {
                    stCamera[i].GainControlMode = 128;
                }
                SET_BIT(&stCamera[i].NewParamUsedCheck, 1);
            }

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera, false);

            if (pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable == RS_TRUE)
            {
                IpcSysJsonPara::CameraParam_t stCameraNight[MAX_CHN_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNight);
                for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
                {
                    if (stCameraNight[i].GainControlMode == 0)
                    {
                        stCameraNight[i].GainControlMode = 0;
                    }
                    else if (stCameraNight[i].GainControlMode == 1)
                    {
                        stCameraNight[i].GainControlMode = 32;
                    }
                    else if (stCameraNight[i].GainControlMode == 2)
                    {
                        stCameraNight[i].GainControlMode = 64;
                    }
                    else if (stCameraNight[i].GainControlMode == 3)
                    {
                        stCameraNight[i].GainControlMode = 128;
                    }
                }
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNight, false);
            }
        }
    }

    if (pIpcJParmManage().getFuncSwitch()->HLCEnable)
    {
        const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
        GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
        if (pstCamera->DwdrMode && pstCamera->BackLightSwitch)
        {
            IpcSysJsonPara::CameraParam_t stCamera[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
            for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
            {
                stCamera[i].DwdrMode = 0;
                stCamera[i].BackLightSwitch = 0;
            }
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera, false);
        }
    }

    DEBUG("InitSysParam success!");

#ifdef _SUPPORT_RSPUSH_
    IpcSysJsonPara::P2PParam_t stP2PParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, stP2PParam);

    if (RS_TRUE == CheckUUIDKey())
    {
        IpcSysJsonPara::FuncSwitch_t *pstTmpFuncSwitch = const_cast<IpcSysJsonPara::FuncSwitch_t *>(pIpcJParmManage().getFuncSwitch());
#ifdef _SUPPORT_RSP2P_
        ReadOnlyparam_t stReadOnlyparam = {0};
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
        if (P2P_INVALID != GetP2pType(&stP2PParam) || (strlen((char *)stReadOnlyparam.rsIotId) > 0))
#else
        if (P2P_INVALID != GetP2pType(&stP2PParam))
#endif
        {
            pstTmpFuncSwitch->PushType = PUSH_AL;
        }
        IpcSysJsonPara::PushInfoParam_t stPushInfoParam[MAX_PUSH_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, stPushInfoParam);
        for (RS_U32 i = 0; i < MAX_PUSH_NUM; i++)
        {
            stPushInfoParam[i].pushswitch = true;
        }
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, stPushInfoParam, false);
    }

    DEBUG("keyParam.KeyResetUnbindFlag = %d", stKeyParam.KeyResetUnbindFlag);
    if (stKeyParam.KeyResetUnbindFlag == 0)
    {
        DEBUG("Init keyUnbindFlag!!! last %d", stReadOnlyPram.ResetUnbindFlag);
        if (stReadOnlyPram.ResetUnbindFlag == false)
        {
            stKeyParam.KeyResetUnbindFlag = 1;
        }
        else if (stReadOnlyPram.ResetUnbindFlag == true)
        {
            stKeyParam.KeyResetUnbindFlag = 2;
        }
    }
    else if (stKeyParam.KeyResetUnbindFlag == 1)
    {
        std::string unbingser("udmscloud.goview8.co");
#if defined(_SDK_SC335X_16M_)
        cloud_account::dev_reset_unbind(HL_STRAND_BIND(&MainThread::keydev_reset_cb, this, std::placeholders::_1), "/plugs/335_file/setting/cacert.pem", unbingser);
#else
        cloud_account::dev_reset_unbind(HL_STRAND_BIND(&MainThread::keydev_reset_cb, this, std::placeholders::_1), "/mnt/setting/cacert.pem", unbingser);
#endif
    }
#endif

     
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag || pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            stPreviewCtrl[i].FloodLightMode = SWITCH_OFF;
            stPreviewCtrl[i].AudioAlarmSwitch = SWITCH_OFF;
        }
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
    }

    return RS_TRUE;
}

#if defined(_SUPPORT_NETHDD_) || !defined(_SDK_FLASH_8M_)
RS_BOOL MainThread::InitStorageDevice()
{
    if (CreateDetachedThread(InitHdd, this) < 0)
    {
        DEBUG("InitHdd create thread failed!\n");
    }

    DEBUG("InitStorageDevice success!");
    return RS_TRUE;
}

RS_BOOL MainThread::InitRecManage()
{
    CRecordManage::Instance()->ResetHdd();

#ifdef _SUPPORT_NETHDD_
    if (pIpcJParmManage().getFuncSwitch()->NasEnable)
    {
        NasManage::Instance()->Init();
    }
#endif

#ifdef _SUPPORT_MOTIONSEARCH_
    if (pIpcJParmManage().getFuncSwitch()->MotionSearchFlag)
    {
        MotionSearch::Instance()->Init();
    }
#endif

#ifdef _SUPPORT_SDCAPTURE_
    if (pIpcJParmManage().getFuncSwitch()->SupportImageSearch)
    {
        SdCapturer::Instance()->Init();
    }
#endif
    DEBUG("InitRecManage success!");

    return RS_TRUE;
}

RS_VOID *MainThread::InitHdd(RS_VOID *para)
{
    MainThread *pthread = (MainThread *)para;
    CHddManage::Instance()->InitHddManage();
    CHddManage::Instance()->InitHddManageThread();
    pthread->InitRecManage();
    pthread->m_bInitHddFlag = RS_TRUE;
    return NULL;
}
#endif

#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__)
RS_VOID MainThread::HandleVFrameROI(int s32Chn)
{
    unsigned int u32ChnParamBit = 0;
    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);

    IpcSysJsonPara::MainStreamParam_t Smainstream[MAX_CHN_NUM];
    IpcSysJsonPara::SubStreamParam_t Ssubstream[MAX_CHN_NUM];
    IpcSysJsonPara::MobileStreamParam_t Smobilestream[MAX_CHN_NUM];

    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream);
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, Ssubstream);
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, Smobilestream);

    if (Smainstream[0].UseVideoTypePlus == 1)
    {
        RS_BOOL SwithFlag = RS_FALSE;
        for (int i = 0; i < 8; i++)
        {
            if (Smainstream[s32Chn].RoiParam[i].RoiSwitch == 1)
            {
                SwithFlag = RS_TRUE;
            }
        }
        if (SwithFlag == RS_TRUE)
        {
            RS_U8 leveltmp = Smainstream[s32Chn].RoiParam[0].ROILevel;
            Smainstream[s32Chn].RoiParam[0].ROILevel = (leveltmp + 1 > 6) ? 1 : leveltmp + 1;

            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream, u32ChnParamBit, false);

            Smainstream[s32Chn].RoiParam[0].ROILevel = leveltmp;
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream, u32ChnParamBit, false);
        }
    }

    if (Ssubstream[s32Chn].UseVideoTypePlus == 1)
    {
        RS_BOOL SwithFlag = RS_FALSE;
        for (int i = 0; i < 8; i++)
        {
            if (Ssubstream[s32Chn].RoiParam[i].RoiSwitch == 1)
            {
                SwithFlag = RS_TRUE;
            }
        }
        if (SwithFlag == RS_TRUE)
        {
            RS_U8 leveltmp = Ssubstream[s32Chn].RoiParam[0].ROILevel;
            Ssubstream[s32Chn].RoiParam[0].ROILevel = (leveltmp + 1 > 6) ? 1 : leveltmp + 1;

            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, Ssubstream, u32ChnParamBit, false);

            Ssubstream[s32Chn].RoiParam[0].ROILevel = leveltmp;
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, Ssubstream, u32ChnParamBit, false);
        }
    }

    if (Smobilestream[s32Chn].UseVideoTypePlus == 1)
    {
        RS_BOOL SwithFlag = RS_FALSE;
        for (int i = 0; i < 8; i++)
        {
            if (Smobilestream[s32Chn].RoiParam[i].RoiSwitch == 1)
            {
                SwithFlag = RS_TRUE;
            }
        }
        if (SwithFlag == RS_TRUE)
        {
            RS_U8 leveltmp = Smobilestream[s32Chn].RoiParam[0].ROILevel;
            Smobilestream[s32Chn].RoiParam[0].ROILevel = (leveltmp + 1 > 6) ? 1 : leveltmp + 1;

            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, Smobilestream, u32ChnParamBit, false);

            Smobilestream[s32Chn].RoiParam[0].ROILevel = leveltmp;
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, Smobilestream, u32ChnParamBit, false);
        }
    }
}
#endif

RS_BOOL MainThread::InitNetwork()
{
#if !defined(_SUPPORT_NFS_DEBUG_)
    InitNetConnection();
#endif

#ifdef _SUPPORT_NETWORK_WIFI_
    if (pIpcJParmManage().getFuncSwitch()->WirelessEnable || pIpcJParmManage().getFuncSwitch()->WifiEnable)
    {
        InitWirelessNetWork();
    }
#endif

#ifdef _SUPPORT_NETWORK_WIFI_56X_
    if (pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
    {
        WifiManage::Instance()->InitWifiManage();
    }
#endif

#ifdef _SUPPORT_UPNP_
    if (pIpcJParmManage().getFuncSwitch()->UpnpEnable == RS_TRUE)
    {
        Intf_UPnP::Instance()->startUpnpDiscover();
    }
#endif

    if (pIpcJParmManage().getFuncSwitch()->NtpEnable) 
    {
        InitNtp();
    }
    InitHttpServer(); 
    net_interface::OutputBandwidthControl::Init();
    sleep(1);
    multicast_server::dev::start(); 

    if (pIpcJParmManage().getFuncSwitch()->RtspEnable)
    {
        InitRtsp();
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
        pub_common::cfgMeta::init(MAX_CHN_NUM);
#endif
    }
#ifdef _SUPPORT_URMETHTTP_
    if (pIpcJParmManage().getFuncSwitch()->UrmetHttpEnable)
    {
        InitUrmetHttp();
    }
#endif
#ifdef _SUPPORT_SPECOHTTP_
    if (pIpcJParmManage().getFuncSwitch()->SpecoEnable)
    {
        InitSpeco();
    }
#endif
#ifdef _SUPPORT_LILINHTTP_
    if (pIpcJParmManage().getFuncSwitch()->LilinEnable)
    {
        InitLilin();
    }
#endif
#ifdef _SUPPORT_HKPROTOCOL_
    if (pIpcJParmManage().getFuncSwitch()->HkProtocolEnable)
    {
        InitHkProtocol();
        InitHkNetDetect();
    }
#endif
#ifdef _SUPPORT_UPNP_
    if (pIpcJParmManage().getFuncSwitch()->UpnpEnable)
    {
        Intf_UPnP::Instance()->startUpnpServer();
    }
#endif
#ifdef _SUPPORT_DDNS_
    if (pIpcJParmManage().getFuncSwitch()->DdnsEnable)
    {
        InitDdns();
    }
#endif
#if !defined(_SDK_FLASH_8M_) && !defined(__PLATFORM_MTK_SSC335X__)
    if (pIpcJParmManage().getFuncSwitch()->IPFilterFlag)
    {
        InitIpFilter();
    }
#endif
#ifdef _SUPPORT_FTP_
    if (pIpcJParmManage().getFuncSwitch()->FtpEnable)
    {
        InitFtp();
    }
#endif
#ifdef _SUPPORT_SNMPD_
    if (pIpcJParmManage().getFuncSwitch()->SnmpEnable)
    {
        InitSnmpd();
    }
#endif

#ifdef _SUPPORT_IPEYE_
    if (pIpcJParmManage().getFuncSwitch()->IPEYEEnable)
    {
        InitIpEyeServer();
    }
#endif

#ifdef _SUPPORT_CLOUDSTORAGE_
    if (pIpcJParmManage().getFuncSwitch()->DropBoxEnable)
    {
        InitCloudStorage(); /* have to be after snapmanager */
    }
#endif

#ifdef _SUPPORT_NETWORK_GB28181_
    InitGb28181();
#endif

#ifdef _SUPPORT_EVENTPUSH_
    AlarmeventPush::Instance()->Start();
#endif
#ifdef _SUPPORT_NETWORK_IEEE8021X_
    Ieee8021xCtl();
#endif

#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
		const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
		GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
		if (strlen(pstConsumerInfo->user_email) || pstConsumerInfo->cloud_switch)
		{ 
			RsCloud::Instance()->Start();
		}
	}
#endif

    if (CreateDetachedThread(InitBroadcastOnvif, this) < 0) 
    {
        DEBUG("InitBroadcastOnvif create thread failed!");
        return RS_FALSE;
    }

    return RS_TRUE;
}

#ifdef _SUPPORT_NETWORK_WIFI_
RS_VOID MainThread::InitWirelessNetWork()
{
    m_pCRsWpaCtrlAdapter = RsWpaCtrlAdapter::Instance();
    if (RS_FALSE == m_pCRsWpaCtrlAdapter->InitWifiDrive())
    {
        DEBUG("init ko error ...");
        return;
    }

    sleep(1);

    m_pCRsWpaCtrlAdapter->ConfigWifi();
    return;
}
#endif

string StringHandling(const char *source)
{
    if (NULL == source)
    {
        return string();
    }
    string rsStr(source);
    string dstSrc;
    for (int i = 0; i < rsStr.size(); i++)
    {
        SGUcs2 ch = rsStr.at(i);
        if (ch == ';' || ch == '|' || ch == ' ' || ch == '[' || ch == ']' ||
            ch == '{' || ch == '}' || ch == '>' || ch == '<' || ch == '"' ||
            ch == '(' || ch == ')' || ch == '`' || ch == '\\' || ch == '\'' ||
            ch == '/')
        {
            dstSrc.append("\\");
        }
        else if (ch == '&')
        {
            continue;
        }
        dstSrc.push_back(rsStr.at(i));
    }
    CDEBUG(DBG_COLOR_RED, "str is %s", dstSrc.c_str());
    return dstSrc;
}

#ifdef _SUPPORT_NETWORK_IEEE8021X_
RS_VOID MainThread::Ieee8021xCtl(RS_BOOL restart)
{
    if (restart)
    {
        rs_common::wpa::stop();
        Cmder::system("killall -9 wpa_supplicant");
    }

    struct rs_common::wpa::para para{};
    const IpcSysJsonPara::NEW_IEEE8021XParam_t *pstIeee8021xParam = NULL;
    GetStructPtrM(pstIeee8021xParam, IpcSysJsonPara::NEW_IEEE8021XParam_t, IpcSysJsonPara::TYPE_IEEE8021X);

    para.eapol_ver = pstIeee8021xParam->eapol_version;

    switch (pstIeee8021xParam->auth_methods)
    {
    case 0:
    {
        para.auth = (unsigned int)rs_common::wpa::auth::eap_md5;
        para.username = std::string(pstIeee8021xParam->user_name);
        para.password = std::string(pstIeee8021xParam->password);

        rs_common::wpa::start((unsigned int)rs_common::wpa::method::wired_with_ac, para);
    }
    break;
    case 1:
    {
        para.auth = (unsigned int)rs_common::wpa::auth::eap_mschapV2;
        para.username = std::string(pstIeee8021xParam->user_name);
        para.password = std::string(pstIeee8021xParam->password);

        rs_common::wpa::start((unsigned int)rs_common::wpa::method::wired_with_ac, para);
    }
    break;
    case 2:
    {
        para.auth = (unsigned int)rs_common::wpa::auth::eap_leap;
        para.username = std::string(pstIeee8021xParam->user_name);
        para.password = std::string(pstIeee8021xParam->password);

        rs_common::wpa::start((unsigned int)rs_common::wpa::method::wired_with_ac, para);
    }
    break;
    case 3:
    {
        para.auth = (unsigned int)rs_common::wpa::auth::eap_peap;
        para.username = std::string(pstIeee8021xParam->user_name);
        para.password = std::string(pstIeee8021xParam->password);
        para.ca_cert = IEEE8021x_CACERT_PATH;

        rs_common::wpa::start((unsigned int)rs_common::wpa::method::wired_with_ac, para);

        if (pstIeee8021xParam->ca_cert.https_custom_size[0])
        {
            std::fstream f_ca_pem("/etc/ppp/ca.pem", std::ios::out | std::ios::binary | std::ios::trunc);
            f_ca_pem.write(pstIeee8021xParam->ca_cert.https_custom_certificate, pstIeee8021xParam->ca_cert.https_custom_size[0]);
        }
        else
        {
            remove("/etc/ppp/ca.pem");
        }
    }
    break;
    case 4:
    {
        para.auth = (unsigned int)rs_common::wpa::auth::eap_ttls;
        para.username = std::string(pstIeee8021xParam->user_name);
        para.password = std::string(pstIeee8021xParam->password);
        para.ca_cert = IEEE8021x_CACERT_PATH;

        rs_common::wpa::start((unsigned int)rs_common::wpa::method::wired_with_ac, para);

        if (pstIeee8021xParam->ca_cert.https_custom_size[0])
        {
            std::fstream f_ca_pem("/etc/ppp/ca.pem", std::ios::out | std::ios::binary | std::ios::trunc);
            f_ca_pem.write(pstIeee8021xParam->ca_cert.https_custom_certificate, pstIeee8021xParam->ca_cert.https_custom_size[0]);
        }
        else
        {
            remove("/etc/ppp/ca.pem");
        }
    }
    break;
    case 5:
    {
        para.auth = (unsigned int)rs_common::wpa::auth::eap_tls;
        para.username = std::string(pstIeee8021xParam->user_name);
        para.ca_cert = IEEE8021x_CACERT_PATH;
        para.client_cert = IEEE8021x_CLIENTCERT_PATH;
        para.client_key = IEEE8021x_CLIENTKEY_PATH;
        para.client_key_passwd = std::string(pstIeee8021xParam->private_key_password);

        rs_common::wpa::start((unsigned int)rs_common::wpa::method::wired_with_ac, para);

        if (pstIeee8021xParam->ca_cert.https_custom_size[0])
        {
            std::fstream f_ca_pem("/etc/ppp/ca.pem", std::ios::out | std::ios::binary | std::ios::trunc);
            std::vector<char> ca_pem_data(align_up<unsigned long int>(pstIeee8021xParam->ca_cert.https_custom_size[0], 64), 0);
            unsigned long int u64UncomprSize = pstIeee8021xParam->ca_cert.https_custom_size[0];

            f_ca_pem.write(pstIeee8021xParam->ca_cert.https_custom_certificate, pstIeee8021xParam->ca_cert.https_custom_size[0]);
        }
        else
        {
            remove("/etc/ppp/ca.pem");
        }

        if (pstIeee8021xParam->client_cert.https_custom_size[0])
        {
            std::fstream f_user_pem("/etc/ppp/user.pem", std::ios::out | std::ios::binary | std::ios::trunc);
            std::vector<char> client_cert_data(align_up<unsigned long int>(pstIeee8021xParam->client_cert.https_custom_size[0], 64), 0);
            unsigned long int u64UncomprSize = client_cert_data.size();
            f_user_pem.write(pstIeee8021xParam->client_cert.https_custom_certificate, pstIeee8021xParam->client_cert.https_custom_size[0]);
        }
        else
        {
            remove("/etc/ppp/user.pem");
        }

        if (pstIeee8021xParam->private_key.https_custom_size[0])
        {
            std::fstream f_user_prv("/etc/ppp/user.prv", std::ios::out | std::ios::binary | std::ios::trunc);
            std::vector<char> private_key_data(align_up<unsigned long int>(pstIeee8021xParam->private_key.https_custom_size[0], 64), 0);
            unsigned long int u64UncomprSize = private_key_data.size();

            f_user_prv.write(pstIeee8021xParam->private_key.https_custom_certificate, pstIeee8021xParam->private_key.https_custom_size[0]);
        }
        else
        {
            remove("/etc/ppp/user.prv");
        }
    }
    break;
    default:
    {
        rs_common::wpa::stop();
    }
    break;
    }

    if (!pstIeee8021xParam->ieee8021x_switch)
    {
        rs_common::wpa::stop();
    }
    else
    {
        Cmder::system("/mnt/wpa_supplicant -B -i eth0 -c /var/run/wpa.cfg -D wired &");
    }
}
#endif

#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
RS_VOID MainThread::WriteSSHHost()
{
    int detectFileFd = -1;
    unsigned int size;
    detectFileFd = open("/etc/ssh/ssh_host_ed25519_key", O_WRONLY | O_CREAT, S_IRWXU);
	if(detectFileFd < 0)
	{
		printf("open file failed\n");
		return;
	}

    const char *pRawData = OpteeManage::Instance()->GetRawDataPtr(OpteeManage::OPENSSH_PRIVATE_KEY_E, &size);

    write(detectFileFd, pRawData, size);

    close(detectFileFd);

    Cmder::system("chmod 0600 /etc/ssh/ssh_host_ed25519_key");
    return;
}
#endif

RS_BOOL MainThread::InitNetConnection(RS_BOOL bReconnect, RS_BOOL bIpv4Change, RS_BOOL bIpv6Change, RS_BOOL bWifiChange)
{
    RS_S8 s8Cmd[128];
    const IpcSysJsonPara::NetGeneralParam_t *pstNetGeneral = NULL;
    GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

    IpcSysJsonPara::Ipv6setting_t strIpv6Param;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, strIpv6Param);

    if (bReconnect == RS_FALSE)
    {
        rs_memset_s(s8Cmd, 128, 0, 128);
#if defined(__PLATFORM_AX620__)
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "/etc/init.d/S40network stop");
#else
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 down", SYS_SBIN_PATH);
#endif
        Cmder::system(s8Cmd);
        sleep(1);

        const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
        GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

        rs_memset_s(s8Cmd, 128, 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 hw ether %02x:%02x:%02x:%02x:%02x:%02x", SYS_SBIN_PATH,
                     (pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF),
                     (pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF),
                     (pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));

        Cmder::system(s8Cmd);
        sleep(1);
        rs_memset_s(s8Cmd, 128, 0, 128);
#if defined(__PLATFORM_AX620__)
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "/etc/init.d/S40network start");
#else
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 up", SYS_SBIN_PATH);
#endif
        Cmder::system(s8Cmd);
        sleep(2);
    }

    {
        rs_memset_s(s8Cmd, 128, 0, 128);
#ifdef _SUPPORT_NETWORK_WIFI_56X_
        if (pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
        {
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 down", SYS_SBIN_PATH);
        }
        else
        {
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 up", SYS_SBIN_PATH);
        }
#else
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 up", SYS_SBIN_PATH);
#endif
        Cmder::system(s8Cmd);

        sleep(1);
        rs_memset_s(s8Cmd, 128, 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig  eth0 %d.%d.%d.%d netmask %d.%d.%d.%d", SYS_SBIN_PATH,
                     pstNetGeneral->IPAddr[0],
                     pstNetGeneral->IPAddr[1],
                     pstNetGeneral->IPAddr[2],
                     pstNetGeneral->IPAddr[3],
                     pstNetGeneral->Netmask[0],
                     pstNetGeneral->Netmask[1],
                     pstNetGeneral->Netmask[2],
                     pstNetGeneral->Netmask[3]);
        Cmder::system(s8Cmd);

        rs_memset_s(s8Cmd, 128, 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/route add default gw %d.%d.%d.%d", SYS_SBIN_PATH,
                     pstNetGeneral->Gateway[0],
                     pstNetGeneral->Gateway[1],
                     pstNetGeneral->Gateway[2],
                     pstNetGeneral->Gateway[3]);
        Cmder::system(s8Cmd);

        if ((pstNetGeneral->Dns1[0] > 0) && (pstNetGeneral->Dns1[0] < 240))
        {
            rs_memset_s(s8Cmd, 128, 0, 128);
#if defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_MTK_SSC327DE__) || defined(__PLATFORM_MTK_SSC339G__) || \
    defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_NT9852X__)
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo nameserver %d.%d.%d.%d > /etc/resolv.conf",
                         pstNetGeneral->Dns1[0],
                         pstNetGeneral->Dns1[1],
                         pstNetGeneral->Dns1[2],
                         pstNetGeneral->Dns1[3]);
#else
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo nameserver %d.%d.%d.%d > /etc/ppp/resolv.conf",
                         pstNetGeneral->Dns1[0],
                         pstNetGeneral->Dns1[1],
                         pstNetGeneral->Dns1[2],
                         pstNetGeneral->Dns1[3]);
#endif
            Cmder::system(s8Cmd);
        }

        if ((pstNetGeneral->Dns2[0] > 0) && (pstNetGeneral->Dns2[0] < 240))
        {
            rs_memset_s(s8Cmd, 128, 0, 128);
#if defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_MTK_SSC327DE__) || defined(__PLATFORM_MTK_SSC339G__) || \
    defined(__PLATFORM_MTK_SSC335X__)
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo nameserver %d.%d.%d.%d >> /etc/resolv.conf",
                         pstNetGeneral->Dns2[0],
                         pstNetGeneral->Dns2[1],
                         pstNetGeneral->Dns2[2],
                         pstNetGeneral->Dns2[3]);
#else
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo nameserver %d.%d.%d.%d >> /etc/ppp/resolv.conf",
                         pstNetGeneral->Dns2[0],
                         pstNetGeneral->Dns2[1],
                         pstNetGeneral->Dns2[2],
                         pstNetGeneral->Dns2[3]);
#endif
            Cmder::system(s8Cmd);
        }

        if (strlen(strIpv6Param.ipv6_dns1_addr) != 0)
        {
            rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
            rs_snprintf_s(s8Cmd, sizeof(s8Cmd), sizeof(s8Cmd) - 1, "echo nameserver %s >> /etc/resolv.conf", strIpv6Param.ipv6_dns1_addr);
            Cmder::system(s8Cmd);
        }
        else
        {
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s", "echo nameserver 2001:4860:4860::8888 >> /etc/resolv.conf");
            Cmder::system(s8Cmd);
        }
        if (strlen(strIpv6Param.ipv6_dns2_addr) != 0)
        {
            rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
            rs_snprintf_s(s8Cmd, sizeof(s8Cmd), sizeof(s8Cmd) - 1, "echo nameserver %s >> /etc/resolv.conf", strIpv6Param.ipv6_dns2_addr);
            Cmder::system(s8Cmd);
        }
        else
        {
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s", "echo nameserver 2001:4860:4860::8844 >> /etc/resolv.conf");
            Cmder::system(s8Cmd);
        }
    }

     
    if ((bReconnect == RS_TRUE) && (m_NetBreak == -1))
    {
        m_NetBreak = getNetLinkState();
    }

#if defined(_UI_5_0_)
    if (CHK_BIT(&pstNetGeneral->NetworkMode, DHCP) && (bIpv4Change || bWifiChange))
    {
        for (int idx = 0; idx < 10; idx++)
        {
            m_NetBreak = getNetLinkState();
            if (1 == m_NetBreak)
            {
                break;
            }
            mSleep(500);
        }

        if ((bReconnect == RS_FALSE) || (m_NetBreak == 1))
        {
            CheckNet::Instance()->PushDhcpCmdQueue("eth0_dhcp_restart");
        }
    }

    if (CHK_BIT(&pstNetGeneral->NetworkMode, WIFI))
    {
#ifdef _SUPPORT_NETWORK_WIFI_
        if (m_pCRsWpaCtrlAdapter /* && (m_isWifiConfigJoin == RS_FALSE)*/)
        {
            const IpcSysJsonPara::NewWifiParam_t *pstWIFI = NULL;
            GetStructPtrM(pstWIFI, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);

            if (strlen(pstWIFI->ssid) == 0)
            {
                m_pCRsWpaCtrlAdapter->Connect(pstWIFI->ssid, pstWIFI->pwd, "WPA-PSK", m_pCRsWpaCtrlAdapter->GetWifiInitStatus());
            }
            else
            {
                switch (pstWIFI->encryptType)
                {
                case 0:
                default:
                    m_pCRsWpaCtrlAdapter->Connect(pstWIFI->ssid, pstWIFI->pwd, "NONE", m_pCRsWpaCtrlAdapter->GetWifiInitStatus());
                    break;
                case 2:
                    m_pCRsWpaCtrlAdapter->Connect(pstWIFI->ssid, pstWIFI->pwd, "WPA-PSK", m_pCRsWpaCtrlAdapter->GetWifiInitStatus());
                    break;
                case 3:
                    m_pCRsWpaCtrlAdapter->Connect(pstWIFI->ssid, pstWIFI->pwd, "WPA2-PSK", m_pCRsWpaCtrlAdapter->GetWifiInitStatus());
                    break;
                }
            }
        }
#endif
    }

    if (CHK_BIT(&pstNetGeneral->NetworkMode, PPPOE))
    {
        rs_memset_s(s8Cmd, 128, 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "killall -9 adsl-connect;killall -9 pppd;killall -9 pppoe &");
        Cmder::system(s8Cmd);
        sleep(1);

        if ((bReconnect == RS_FALSE) || (m_NetBreak == 1))
        {
            rs_memset_s(s8Cmd, 128, 0, 128);
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "/usr/sbin/adsl-config eth0 %s %s",
                         StringHandling(pstNetGeneral->PPPOEuser).c_str(),
                         StringHandling(pstNetGeneral->Password).c_str());
            Cmder::system(s8Cmd);
            Cmder::system("/sbin/ifconfig eth0 up mtu 1500");
            Cmder::system("/usr/sbin/adsl-start &");
            if (CHK_BIT(&pstNetGeneral->NetworkMode, WIFI))
            {
                RS_U8 u8GateWay[4] = {0};
                if (-1 != GetGateWayFromFile(u8GateWay, "wlan0"))
                {
                    RS_S8 u8GateWayStr[32] = {0};
                    rs_sprintf_s(u8GateWayStr, sizeof(u8GateWayStr), "%u.%u.%u.%u", u8GateWay[0], u8GateWay[1], u8GateWay[2], u8GateWay[3]);
                    rs_memset_s(s8Cmd, 128, 0, 128);
                    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/route del default gw %s", SYS_SBIN_PATH, u8GateWayStr);
                    Cmder::system(s8Cmd);
                }
            }
            CheckNet::Instance()->ModifyCheckNetState(CHECK_PPPOE);
        }
    }
#ifndef __PLATFORM_MTK_SSC335X__
    if (bReconnect == RS_FALSE)
    {
        if (pIpcJParmManage().getFuncSwitch()->IPV6Enable)
        {
            InitIpv6Set();
        }
    }

    if (CHK_BIT(&pstNetGeneral->NetworkMode, DHCPV6) && bIpv6Change)
    {
        char tbuff[256] = {0};

        rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/dhcpcd -x", SYS_DHV6_PATH);
        Cmder::system(s8Cmd);
        usleep(200);
        Initipv6Addr();

        if ((bReconnect == RS_FALSE) || (m_NetBreak == 1))
        {
            rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, 128);
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/dhcpcd -i eth0 -6 -f %s/dhcpv6.conf -c %s/udhcpcv6.script &", SYS_DHV6_PATH, SYS_DHV6_PATH, SYS_DHV6_PATH);

            Cmder::system(s8Cmd);
        }
    }
#endif
#else // not _UI_5_0_
    switch (pstNetGeneral->NetworkMode)
    {
    case DHCP:
    {
        rs_memset_s(s8Cmd, 128, 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "killall -9 udhcpc");
        Cmder::system(s8Cmd);
        sleep(1);
        rs_memset_s(s8Cmd, 128, 0, 128);
#if defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_MTK_SSC327DE__) || defined(__PLATFORM_MTK_SSC339G__) || \
    defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_MTK_SSC369G__)
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/udhcpc -i eth0 -s /etc/init.d/udhcpc.script &", SYS_SBIN_PATH);
#else
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/udhcpc -i eth0 -s /mnt/udhcpc.script &", SYS_SBIN_PATH);
#endif
        Cmder::system(s8Cmd);
    }
    break;
    case PPPOE:
    {
        rs_memset_s(s8Cmd, 128, 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "killall -9 adsl-connect;killall -9 pppd;killall -9 pppoe &");
        Cmder::system(s8Cmd);
        sleep(1);
        rs_memset_s(s8Cmd, 128, 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "/usr/sbin/adsl-config eth0 %s %s",
                     StringHandling(pstNetGeneral->PPPOEuser).c_str(),
                     StringHandling(pstNetGeneral->Password).c_str());
        Cmder::system(s8Cmd);
        Cmder::system("/sbin/ifconfig eth0 up mtu 1500");
        Cmder::system("/usr/sbin/adsl-start &");
    }
    break;
    case WIFI:
    {
#ifdef _SUPPORT_NETWORK_WIFI_
        if (m_pCRsWpaCtrlAdapter /* && (m_isWifiConfigJoin == RS_FALSE)*/)
        {
            const IpcSysJsonPara::NewWifiParam_t *pstWIFI = NULL;
            GetStructPtrM(pstWIFI, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);

            if (strlen(pstWIFI->ssid) == 0)
            {
                m_pCRsWpaCtrlAdapter->Connect(pstWIFI->ssid, pstWIFI->pwd, "WPA-PSK", m_pCRsWpaCtrlAdapter->GetWifiInitStatus());
            }
            else
            {
                switch (pstWIFI->encryptType)
                {
                case 0:
                default:
                    m_pCRsWpaCtrlAdapter->Connect(pstWIFI->ssid, pstWIFI->pwd, "NONE", m_pCRsWpaCtrlAdapter->GetWifiInitStatus());
                    break;
                case 2:
                    m_pCRsWpaCtrlAdapter->Connect(pstWIFI->ssid, pstWIFI->pwd, "WPA-PSK", m_pCRsWpaCtrlAdapter->GetWifiInitStatus());
                    break;
                case 3:
                    m_pCRsWpaCtrlAdapter->Connect(pstWIFI->ssid, pstWIFI->pwd, "WPA2-PSK", m_pCRsWpaCtrlAdapter->GetWifiInitStatus());
                    break;
                }
            }
        }
#endif
    }
    break;
    default:
        break;
    }
#endif

    rs_memset_s(s8Cmd, 128, 0, 128);
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig", SYS_SBIN_PATH);
    Cmder::system(s8Cmd);

    rs_memset_s(s8Cmd, 128, 0, 128);
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/route add -net 224.0.0.0 netmask 224.0.0.0 eth0", SYS_SBIN_PATH);
    Cmder::system(s8Cmd);

    DEBUG("InitNetConnection success!");

    if (pIpcJParmManage().getFuncSwitch()->LogEnable)
    {
        IpcLog_t stLog{};
        rs_memset_s(&stLog, sizeof(IpcLog_t), 0, sizeof(IpcLog_t));
        stLog.MainType = LOG_NETWORK;
        stLog.SubType = NET_UP;
        stLog.Operation = NETWORK_UP;
        Log::Instance()->WriteLog(stLog);
    }
    return RS_TRUE;
}

#ifdef _SUPPORT_RSPUSH_
RS_BOOL MainThread::CheckUUIDKey()
{
    ReadOnlyparam_t stReadOnlyPram;
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyPram);

    RS_BOOL bVaild = RS_TRUE;
    if (stReadOnlyPram.UUID[0] == 0 || stReadOnlyPram.PrivateKey[0] == 0)
    {
        // DEBUG("param error ...");
        return RS_FALSE;
    }

    for (int i = 0; i < 64; i++)
    {
        if (stReadOnlyPram.UUID[i] != 255)
        {
            break;
        }
        if (i == 63)
        {
            bVaild = RS_FALSE;
        }
    }

    for (int i = 0; i < 2048; i++)
    {
        if (stReadOnlyPram.PrivateKey[i] != 255)
        {
            break;
        }
        if (i == 2047)
        {
            bVaild = RS_FALSE;
        }
    }

    return bVaild;
}
#endif

#ifdef _SUPPORT_FTP_
RS_BOOL MainThread::InitFtp()
{
    const IpcSysJsonPara::NewFtpParam_t *pstFtpParam = NULL;
    GetStructPtrM(pstFtpParam, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
    FtpSet_t stFtpParam{};

    rs_memcpy_s(stFtpParam.FtpLoginName, sizeof(stFtpParam.FtpLoginName), pstFtpParam->FtpLoginName, sizeof(pstFtpParam->FtpLoginName));
    rs_memcpy_s(stFtpParam.FtpLoginPwd, sizeof(stFtpParam.FtpLoginPwd), pstFtpParam->FtpLoginPwd, sizeof(pstFtpParam->FtpLoginPwd));
    rs_memcpy_s(stFtpParam.FtpIpAddr, sizeof(stFtpParam.FtpIpAddr), pstFtpParam->FtpServer, sizeof(stFtpParam.FtpIpAddr));
    rs_memcpy_s(stFtpParam.PicFilePath, sizeof(stFtpParam.PicFilePath), pstFtpParam->FilePath, sizeof(RS_S8) * 96);
    stFtpParam.EnableFtp = pstFtpParam->FtpSwitch;
    stFtpParam.FtpPort = pstFtpParam->FtpPort;
    stFtpParam.FtpType = pstFtpParam->FtpMode;
#ifdef _SUPPORT_VIDEO_UPLOAD_
    stFtpParam.MaxPackInterval = pstFtpParam->TimeInterval;
#endif

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        
#ifdef _SUPPORT_THERMAL_
        if (s32Chn == 1)
        {
            stFtpParam.PicResolution[s32Chn] = RES_720P;
        }
        else
#endif
        {
#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC335X__) || defined(_SDK_SC338Q_64M_)
            stFtpParam.PicResolution[s32Chn] = RES_720P;
#else
            stFtpParam.PicResolution[s32Chn] = RES_1080P;
#endif
        }
    }

    FtpUploader::Init(stFtpParam, pIpcJParmManage().getFuncSwitch()->NTSCFormat);

    DEBUG("InitFtp success!");
    return RS_TRUE;
}
#endif

#ifdef _SUPPORT_DDNS_
RS_BOOL MainThread::InitDdns()
{
    Ddns::Instance()->InitDdns();

    DEBUG("InitDdns success!");
    return RS_TRUE;
}
#endif

#ifdef _SUPPORT_CLOUDSTORAGE_
RS_BOOL MainThread::InitCloudStorage()
{
    CloudController::initCloudControl();
#if defined(_SUPPORT_VIDEO_UPLOAD_)
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
    {
        CloudVideoMaker::instance()->start();
    }
#endif
    return RS_TRUE;
}
#endif

#ifdef _SUPPORT_URMETHTTP_
RS_BOOL MainThread::InitUrmetHttp()
{
    m_pUrmetHttp = new UrmetHttp(this);
    m_pUrmetHttp->InitUrmetHttp();
    DEBUG("InitUrmetHttp success!");
    return RS_TRUE;
}
#endif
#ifndef _SUPPORT_CORELIB_RTSP_
static RS_S32 rtsp_auth_calback(const Rtsp_AuthCbArgs_t *args, RS_VOID *userData)
{
    IpcSysJsonPara::RtspParam_t *stUserInfo = (IpcSysJsonPara::RtspParam_t *)userData;

    if (stUserInfo->CheckFlag == 0 || stUserInfo->AnonymousLogin == 1)
    {
        return 0;
    }

    const IpcSysJsonPara::UserParam_t *pstUserParam = NULL;
    GetStructPtrM(pstUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);

    for (RS_S32 i = 0; i < MAX_USER_NUM; i++)
    {
        RS_S8 md5Pwd[128] = {0};

        if (!strcmp(pstUserParam[i].UserName, args->uname) && pstUserParam[i].UserSwitch)
        {
            RTSP_MD5AuthBuild(args, pstUserParam[i].UserName, pstUserParam[i].Password, md5Pwd);
            if (pstUserParam[0].FirstLoginFlag == 0 && !strcmp(md5Pwd, args->pwd))
            {
                if (i == 0)
                {
                    return 0;
                }
                else
                {
                    if (pstUserParam[i].RtspRight == 1)
                    {
                        return 0;
                    }
                    else
                    {
                        return -1;
                    }
                }
            }
            else
            {
                return -1;
            }
        }
    }

    return -2;
}

RS_VOID *MainThread::RestartRtspThread(RS_VOID *pPara)
{
    prctl(PR_SET_NAME, (unsigned long)"RestartRtspThread", 0, 0, 0);

    MainThread *pMainThread = (MainThread *)pPara;

    RtspServParam rtspParam;
    rs_memset_s(&rtspParam, sizeof(RtspServParam), 0, sizeof(RtspServParam));

    const IpcSysJsonPara::RtspParam_t *pstRtsp = NULL;
    GetStructPtrM(pstRtsp, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);

    rtspParam.rtspPort = pstRtsp->RtspPort;
    rtspParam.pDevIntf = NULL; 

    if (pIpcJParmManage().getFuncSwitch()->UseElectricityPlateform)
    {
        rtspParam.AuthFlag = 0;
    }
    else
    {
        rtspParam.AuthFlag = pstRtsp->RTSPAuthType;
    }

    rtspParam.auth_cb = rtsp_auth_calback;
    rtspParam.userData = (void *)pstRtsp;

    if (pstRtsp->CheckFlag == 1 && pstRtsp->AnonymousLogin == 0)
    {
        rtspParam.AuthFlag = 1;
    }
    else
    {
        rtspParam.AuthFlag = 0;
    }

    rtspParam.mtkJpegFlag = 1;

    rtspParam.useHKUrlFlag = pIpcJParmManage().getFuncSwitch()->HkProtocolEnable;

    RTSP_ThrStop();
    sleep(5);

    if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
    {
        RTSP_ThrStart(&rtspParam, 4);
    }
    else
    {
        RTSP_ThrStart(&rtspParam, 1);
        hl::ipchg_notify::register_server(HL_STRAND_BIND(&CheckEmailIpCallback, std::placeholders::_1));
    }

    DEBUG("RestartRtsp success!");

    return NULL;
}
#endif

static bool get_need_auth_cb()
{
    const IpcSysJsonPara::RtspParam_t *pstRtsp = NULL;
    GetStructPtrM(pstRtsp, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
    if (pstRtsp->RtspSwitch && pstRtsp->AnonymousLogin)
    {
        DEBUG("Rtsp no need password!");
        return false;
    }
    else
    {
        DEBUG("Rtsp need password!");
        return true;
    }
}

static bool get_poe_need_auth_cb(std::string user_agent, std::string path)
{
    if (pIpcJParmManage().getFuncSwitch()->HkProtocolEnable && strstr(user_agent.c_str(), "HIKVISION") && strstr(path.c_str(), "av_stream"))
    {
        return false;
    }
    else
    {
        return true;
    }
}

static string get_metadata_init_cb()
{
    string sendmessage;
    RS_S8 send[256] = {0};
    RS_S8 date[32] = {0};
    DateTime_t dateTime = SysTimeManage::GetSysTime();
    struct tm utcTime, tmpTime;
    rs_memset_s(&utcTime, sizeof(utcTime), 0, sizeof(utcTime));
    rs_memset_s(&tmpTime, sizeof(tmpTime), 0, sizeof(tmpTime));
    tmpTime.tm_year = dateTime.year - 1900;
    tmpTime.tm_mon = dateTime.month - 1;
    tmpTime.tm_mday = dateTime.day;
    tmpTime.tm_hour = dateTime.hour;
    tmpTime.tm_min = dateTime.minute;
    tmpTime.tm_sec = dateTime.second;
    time_t tmpUtc = mktime(&tmpTime);
    const IpcSysJsonPara::DstParam_t *pstDstParam = NULL;
    GetStructPtrM(pstDstParam, IpcSysJsonPara::DstParam_t, IpcSysJsonPara::TYPE_SYSTEM_DST);
    if (pstDstParam->DstSwitch)
    {
        tmpUtc -= pstDstParam->OffSet ? 2 * 60 * 60 : 60 * 60;
    }
    gmtime_r(&tmpUtc, &utcTime);

#if 0
	rs_sprintf_s(date, sizeof(date), "%04d-%02d-%02dT%02d:%02d:%02dZ", utcTime.tm_year + 1900, utcTime.tm_mon + 1, utcTime.tm_mday,utcTime.tm_hour, utcTime.tm_min, utcTime.tm_sec);

	sendmessage = "<?xml version=\"1.0\" encoding=\"UTF-8\"?><tt:MetadataStream xmlns:tt=\"http://www.onvif.org/ver10/schema\" xmlns:wsnt=\"http://docs.oasis-open.org/wsn/b-2\" xmlns:tnss1=\"http://http://www.onvif.org/ver10/topics\">";
	sendmessage += "<tt:Event><wsnt:NotificationMessage><wsnt:Topic Dialect=\"http://www.onvif.org/ver10/tev/topicExpression/ConcreteSet\">";
	sendmessage += "tns1:MOTION</wsnt:Topic>";
	rs_sprintf_s(send, sizeof(send), "<wsnt:Message><tt:Message UtcTime=\"%s\" PropertyOperation=\"Initialized\">", date);
	sendmessage += send;
	sendmessage += "<tt:Source><tt:SimpleItem Name=\"VideoSourceConfigurationToken\" Value=\"VideoSourceToken\"/>";
	sendmessage += "<tt:SimpleItem Name=\"VideoAnalyticsConfigurationToken\" Value=\"VideoAnalyticsToken\"/><tt:SimpleItem Name=\"Rule\" Value=\"MyMotionDetectorRule\"/></tt:Source>";
	sendmessage += "<tt:Data><tt:SimpleItem Name=\"IsMotion\" Value=\"false\"/></tt:Data></tt:Message></wsnt:Message></wsnt:NotificationMessage></tt:Event></tt:MetadataStream>";
#else
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    sendmessage = pub_common::cfgMeta::metadata_init_event(utcTime);
#endif
#endif
    return sendmessage;
}

static bool get_multi_open_cb()
{
    const IpcSysJsonPara::MulticastParam_t *pstMulticastParam = NULL;
    GetStructPtrM(pstMulticastParam, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);

    if (pstMulticastParam->MulticastSwitch)
        return true;
    else
        return false;
}

RS_BOOL MainThread::InitRtsp(RS_BOOL bReInit)
{
#ifdef _SUPPORT_CORELIB_RTSP_
    const IpcSysJsonPara::RtspParam_t *pstRtsp = NULL;
    GetStructPtrM(pstRtsp, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
    const IpcSysJsonPara::NetGeneralParam_t *pNetGenParam = NULL;
    GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

    rtsp::server::param_t info;
    info.max_channel = MAX_CHN_NUM;
    info.max_stream = 3;
    info.max_connection = 10;
    info.timeout = 60;
    info.is_internal = false;
    info.port = pstRtsp->RtspPort;
    info.over_http_port = pNetGenParam->u16httpsPortEx;
    info.need_auth_cb = get_need_auth_cb;
    info.poe_need_auth_cb = get_poe_need_auth_cb;
    info.metadata_init_cb = get_metadata_init_cb;
    info.multi_is_open_cb = get_multi_open_cb;
    rtsp::server::start(info);

    if (pstRtsp->RtspSwitch == SWITCH_OFF)
    {
        rtsp::server::stop();
    }
#else
    const IpcSysJsonPara::RtspParam_t *pstRtsp = NULL;
    GetStructPtrM(pstRtsp, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
    if (pstRtsp->RtspSwitch == SWITCH_ON)
    {
        RtspServParam rtspParam;
        rs_memset_s(&rtspParam, sizeof(RtspServParam), 0, sizeof(RtspServParam));
        rtspParam.rtspPort = pstRtsp->RtspPort;
        rtspParam.pDevIntf = NULL; 
        if (pIpcJParmManage().getFuncSwitch()->UseElectricityPlateform)
        {
            rtspParam.AuthFlag = 0;
        }
        else
        {
            rtspParam.AuthFlag = pstRtsp->RTSPAuthType;
        }
        rtspParam.auth_cb = rtsp_auth_calback;
        rtspParam.userData = (void *)pstRtsp;

        if (pstRtsp->CheckFlag == 1 && pstRtsp->AnonymousLogin == 0)
        {
            rtspParam.AuthFlag = 1;
        }
        else
        {
            rtspParam.AuthFlag = 0;
        }

        rtspParam.mtkJpegFlag = 1;

        rtspParam.useHKUrlFlag = pIpcJParmManage().getFuncSwitch()->HkProtocolEnable;

        if (bReInit)
        {
            RTSP_ThrStop();
        }

        if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
        {
            RTSP_ThrStart(&rtspParam, 4);
        }
        else
        {
            RTSP_ThrStart(&rtspParam, MAX_CHN_NUM);
        }

        DEBUG("RTSP thread start!");
    }
    DEBUG("InitRtsp success!");
#endif
    return RS_TRUE;
}

RS_VOID MainThread::DeInitRtsp()
{
#if !defined(_SUPPORT_CORELIB_RTSP_)
    RTSP_ThrStop();
#else
    rtsp::server::stop();
#endif
    DEBUG("DeInitRtsp success!");
}

RS_BOOL MainThread::InitHttp()
{
    DEBUG("OK");
    bool t_enable_http_to_https = false;
    bool t_http_switch = true;
    bool t_https_switch = false;

    
    RS_U32 session_time = 5 * 60;

    std::map<std::string, web::user_manager::info> user_info_cfg;

#ifndef _SDK_FLASH_8M_
    if (pIpcJParmManage().getFuncSwitch()->HttpsEnable)
    {
        t_https_switch = true;
    }
#endif
    if (pIpcJParmManage().getFuncSwitch()->HttpsEnable)
    {
        t_http_switch = false;
    }
    const IpcSysJsonPara::NetGeneralParam_t *pNetGenParam = NULL;
    GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    const IpcSysJsonPara::HttpsParam_t *pstHttpsParam = NULL;
    GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);

    hl::http::server::config_opt topt(t_enable_http_to_https,
                                      t_http_switch, pNetGenParam->WebPort,
                                      t_https_switch, pstHttpsParam->HttpsPort);
#if defined(_SDK_SC327DE_128M_)
    topt.is_serial_tls_handshake = true;
    topt.serial_time_ms = 20;
    web::__detail::low_cpu() = true;
#endif
    hl::http::server::config(topt);
    hl_manage::instance().m_topt = topt;

    for (int i = 0; i < MAX_USER_NUM; i++)
    {
        char id[32] = {0};

        rs_snprintf_s(id, sizeof(id), sizeof(id) - 1, "%d", i);
        std::string uid = id;
        web::user_manager::info IPCinfo(uid, session_time, 0); 
        user_info_cfg.insert(pair<string, web::user_manager::info>(uid, IPCinfo));
    }

#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
		std::string uid(to_string(CLOUD_USER_INDEX));
		web::user_manager::info IPCinfo(uid, session_time, 0);
		user_info_cfg.insert(pair<string, web::user_manager::info>(uid, IPCinfo));
	}
	#endif

    web::user_manager::set_user_info(user_info_cfg);

    // Cmder::system("killall -9 apiBlockDetect_dog.sh;killall -9 blockDetect");

    // string cmdStr = "/mnt/apiBlockDetect_dog.sh " + std::to_string(pNetGenParam->WebPort) + " &";
    
    return RS_TRUE;
}

#ifndef _SDK_FLASH_8M_
RS_BOOL MainThread::DeInitHttps()
{
    DEBUG("OK");
    bool t_enable_http_to_https = false;
    bool t_http_switch = false;
    bool t_https_switch = false;

    const IpcSysJsonPara::NetGeneralParam_t *pNetGenParam = NULL;
    GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    const IpcSysJsonPara::HttpsParam_t *pstHttpsParam = NULL;
    GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
    hl::http::server::config_opt topt(t_enable_http_to_https,
                                      t_http_switch, pNetGenParam->WebPort,
                                      t_https_switch, pstHttpsParam->HttpsPort);
#if defined(_SDK_SC327DE_128M_)
    topt.is_serial_tls_handshake = true;
    topt.serial_time_ms = 20;
#endif
    hl::http::server::config(topt);

    return RS_TRUE;
}

RS_BOOL MainThread::StartHttps()
{
    hl::http::server::config_opt &m_topt = hl_manage::instance().m_topt;
    DEBUG("OK");
    bool t_https_switch = true;
    const IpcSysJsonPara::HttpsParam_t *pstHttpsParam = NULL;
    GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
    hl::http::server::config_opt topt(m_topt.enable_http_to_https,
                                      false, m_topt.http_port,
                                      t_https_switch, pstHttpsParam->HttpsPort);
#if defined(_SDK_SC327DE_128M_)
    topt.is_serial_tls_handshake = true;
    topt.serial_time_ms = 20;
#endif
    hl::http::server::config(topt);
    DEBUG("\033[1;31;40m<%s>(%d)==== enable_http_to_https = %d, http_switch = %d, http_port = %d, https_switch = %d, https_port = %d \033[0m\n", __func__, __LINE__,
          topt.enable_http_to_https, topt.http_switch, topt.http_port, topt.https_switch, pstHttpsParam->HttpsPort);

    private_protocol::server().start(topt.http_switch, topt.http_port, t_https_switch, pstHttpsParam->HttpsPort);
    m_topt = topt;
    return RS_TRUE;
}

RS_BOOL MainThread::StopHttps()
{
    hl::http::server::config_opt &m_topt = hl_manage::instance().m_topt;
    DEBUG("OK");
    bool t_https_switch = false;
    hl::http::server::config_opt topt(m_topt.enable_http_to_https,
                                      m_topt.http_switch, m_topt.http_port,
                                      t_https_switch, m_topt.https_port);
    hl::http::server::config(topt);
    DEBUG("\033[1;31;40m<%s>(%d)==== enable_http_to_https = %d, http_switch = %d, http_port = %d, https_switch = %d, https_port = %d \033[0m\n", __func__, __LINE__,
          topt.enable_http_to_https, topt.http_switch, topt.http_port, t_https_switch, topt.https_port);

    private_protocol::server().stop(RS_FALSE, RS_TRUE);
    // hl_onvif::server::instance().stop(m_topt.https_port);
    m_topt = topt;
    return RS_TRUE;
}

RS_BOOL MainThread::StartHttp()
{
    hl::http::server::config_opt &m_topt = hl_manage::instance().m_topt;
    DEBUG("OK");
    bool t_http_switch = true;
    const IpcSysJsonPara::NetGeneralParam_t *pNetGenParam = NULL;
    GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    hl::http::server::config_opt topt(m_topt.enable_http_to_https,
                                      t_http_switch, pNetGenParam->WebPort,
                                      m_topt.https_switch, m_topt.https_port);
#if defined(_SDK_SC327DE_128M_)
    topt.is_serial_tls_handshake = true;
    topt.serial_time_ms = 20;
#endif
    hl::http::server::config(topt);
    DEBUG("\033[1;31;40m<%s>(%d)==== enable_http_to_https = %d, http_switch = %d, http_port = %d, https_switch = %d, https_port = %d \033[0m\n", __func__, __LINE__,
          topt.enable_http_to_https, topt.http_switch, pNetGenParam->WebPort, topt.https_switch, topt.https_port);

    private_protocol::server().start(t_http_switch, pNetGenParam->WebPort, topt.https_switch, topt.https_port);
    m_topt = topt;

    Cmder::system("killall -9 apiBlockDetect_dog.sh;killall -9 blockDetect");

    string cmdStr = "/mnt/apiBlockDetect_dog.sh " + std::to_string(pNetGenParam->WebPort) + " &";
    Cmder::system(cmdStr.c_str()); 
    return RS_TRUE;
}

RS_BOOL MainThread::StopHttp()
{
    hl::http::server::config_opt &m_topt = hl_manage::instance().m_topt;
    DEBUG("OK");
    bool t_http_switch = false;
    hl::http::server::config_opt topt(m_topt.enable_http_to_https,
                                      t_http_switch, m_topt.http_port,
                                      m_topt.https_switch, m_topt.https_port);
    hl::http::server::config(topt);
    DEBUG("\033[1;31;40m<%s>(%d)==== enable_http_to_https = %d, http_switch = %d, http_port = %d, https_switch = %d, https_port = %d \033[0m\n", __func__, __LINE__,
          topt.enable_http_to_https, topt.http_switch, topt.http_port, topt.https_switch, topt.https_port);

    private_protocol::server().stop(RS_TRUE, RS_FALSE);
#ifdef _SUPPORT_NETWORK_ONVIF_
    hl_onvif::server::instance().stop(m_topt.http_port);
#endif
    m_topt = topt;
    return RS_TRUE;
}

#endif

#ifdef _SUPPORT_SNMPD_
RS_BOOL MainThread::InitSnmpd()
{
    SnmpdParamAdapter::Instance()->InitSnmpd();
    DEBUG("InitSnmpd success!");
    return RS_TRUE;
}
#endif

#ifdef _SUPPORT_NETWORK_ONVIF_
RS_BOOL MainThread::InitOnvif()
{
    OnvifParamAdpter::Instance()->InitOnvifServer();

    return RS_TRUE;
}
#endif

#ifdef _SUPPORT_SNAP_
RS_BOOL MainThread::InitSnap()
{
     
    SnapManager::Init(SnapJpeg, GetMaxChnNum(), 4 * MAX_SNAP_FILE_SIZE * GetMaxChnNum());

#if defined(CLOUDSTORAGEV2)
    CloudImageSnaper::Init();
#endif

    return RS_TRUE;
}
#endif

RS_BOOL MainThread::InitNtp()
{
    NtpThread::Instance()->Init();
    DEBUG("InitNtp success!");
    return RS_FALSE;
}

static RS_VOID SetPriv(RS_VOID *pLog)
{
    if (!pLog)
    {
        return;
    }

     
    IpcLog_t *pstIpcLog = (IpcLog_t *)pLog;
    pstIpcLog->Level = 0;
}

#ifndef __PLATFORM_MTK_SSC335X__
RS_BOOL MainThread::InitSimpleServer()
{
    m_simpleserver = SimpleServer::SERVER::Instance();
    return RS_TRUE;
}
#endif
#ifdef _SUPPORT_NETWORK_P2PPUSH_
RS_BOOL MainThread::InitP2PHandle()
{
#if (defined(__PLATFORM_MTK_SSC327DE__) && defined(_SUPPORT_NETWORK_WIFI_))
    if (((pIpcJParmManage().getFuncSwitch()->WirelessEnable == RS_FALSE) || (pIpcJParmManage().getFuncSwitch()->WifiEnable == RS_FALSE)) ||
        (m_pCRsWpaCtrlAdapter != nullptr && !m_pCRsWpaCtrlAdapter->GetAPModeInitStatus()))
#endif
    {
        static RS_BOOL binitalP2P = RS_FALSE;
        if (binitalP2P == RS_FALSE)
        {
            binitalP2P = RS_TRUE;
            return InitP2P();
        }
    }
    return RS_FALSE;
}

RS_BOOL MainThread::InitP2P()
{
    IpcSysJsonPara::Rsp2pFlashParam_t pstP2pFlashParam = {0};
#if defined(__PLATFORM_MTK_SSC327DE__)
#ifdef _SUPPORT_RSP2P_
    ReadOnlyparam_t stReadOnlyparam = {0};
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
    if (IsRsP2pVaild())
    {
        CDEBUG(DBG_COLOR_RED, "P2P", "RSp2p is exist............q");
        return RS_FALSE;
    }
#endif
#endif

    if (!FlashManage::Instance()->ReadFlash(FlashManage::P2PParam_E, &pstP2pFlashParam, sizeof(IpcSysJsonPara::Rsp2pFlashParam_t)))
    {
        DEBUG("read p2p id Failed!");
        exit(0);
    }

    if (IsInvalidchar(pstP2pFlashParam.P2PParamSet.Uid, sizeof(pstP2pFlashParam.P2PParamSet.Uid)))
    {
        DEBUG("p2p id error!");
        return RS_FALSE;
    }

    if (strlen(pstP2pFlashParam.P2PParamSet.Uid) > (sizeof(pstP2pFlashParam.P2PParamSet.Uid) - 1))
    {
        pstP2pFlashParam.P2PParamSet.Uid[sizeof(pstP2pFlashParam.P2PParamSet.Uid) - 1] = '\0';
    }

    DEBUG("Uid<%s>", pstP2pFlashParam.P2PParamSet.Uid);

    GetP2pType(&pstP2pFlashParam.P2PParamSet);

    if ((m_P2pType == P2P_INVALID) || (m_P2pType != P2P_RST_TUTK && strlen(pstP2pFlashParam.P2PParamSet.Uid) != 17 &&
                                       strlen(pstP2pFlashParam.P2PParamSet.Uid) != 20 && strlen(pstP2pFlashParam.P2PParamSet.Uid) != 16))
    {
        DEBUG("*invalid p2p id!*");
        rs_memset_s(pstP2pFlashParam.P2PParamSet.Uid, sizeof(pstP2pFlashParam.P2PParamSet.Uid), 0, sizeof(pstP2pFlashParam.P2PParamSet.Uid));
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, pstP2pFlashParam.P2PParamSet, false);

    RS_S8 cmd[128] = {0};
    if (m_P2pType == P2P_TUTK)
    {
         
        if (strlen(pstP2pFlashParam.P2PParamSet.Uid) != 0)
        {
            const IpcSysJsonPara::SysGeneralParam_t *pstSysGeneralParam = NULL;
            GetStructPtrM(pstSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
            if (pstSysGeneralParam->P2PSwitch == 1 || pstSysGeneralParam->P2PSwitch == 0)
            {
#if defined(_SDK_SC335X_16M_)
                rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./P2PTunnelServer_dog.sh %s &", pstP2pFlashParam.P2PParamSet.Uid);
#else
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./P2PTunnelServer_dog.sh %s &", pstP2pFlashParam.P2PParamSet.Uid);
#endif
                Cmder::system(cmd);
            }
        }
        else
        {
            DEBUG("p2p id error!");
            return RS_FALSE;
        }
    }
    else if (m_P2pType == P2P_RST_TUTK)
    {
        IpcSysJsonPara::FuncSwitch_t *pstTmpFuncSwitch = const_cast<IpcSysJsonPara::FuncSwitch_t *>(pIpcJParmManage().getFuncSwitch());
        pstTmpFuncSwitch->PushType = PUSH_TUTK_NEW;
         
        if (strlen(pstP2pFlashParam.P2PParamSet.Uid) != 0)
        {
#if defined(_SDK_SC335X_16M_)
            rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./P2PTunnelServer_dog.sh %s &", pstP2pFlashParam.P2PParamSet.Uid + 3);
#else
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./P2PTunnelServer_dog.sh %s &", pstP2pFlashParam.P2PParamSet.Uid + 3);
#endif
            Cmder::system(cmd);
        }
        else
        {
            DEBUG("p2p id error!");
            return RS_FALSE;
        }
    }
    else if (m_P2pType == P2P_T2U || m_P2pType == P2P_SECUREYE_T2U)
    {
        if (CreateDetachedThread(GetP2PStateThread, this) < 0)
        {
            DEBUG("create thread failed");
            exit(0);
        }
    }
    else
    {
        DEBUG("nothing to do with this p2p type");
    }

    DEBUG("InitP2p success! P2P type:%d", m_P2pType);

#ifdef USE_IOSERVICE_POOL
    StartTimer_P2pReload();
#else
    if (CreateDetachedThread(P2PReloadThreadEntry, this) < 0)
    {
        DEBUG("create P2PReloadThreadEntry failed");
        exit(0);
    }
#endif
    return RS_TRUE;
}
#endif

#ifdef _SUPPORT_NETWORK_P2PPUSH_
void MainThread::destroyP2p()
{
    if (P2P_TUTK == MainThread::Instance()->m_P2pType)
    {
#if defined(_SDK_SC335X_16M_)
        Cmder::system("cd /plugs/335_file;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#else
        Cmder::system("cd /mnt;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#endif
    }
    else if (P2P_RST_TUTK == MainThread::Instance()->m_P2pType)
    {
        RS_S8 cmd[128] = {0};

#if defined(_SDK_SC335X_16M_)
        rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#else
        rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#endif
        Cmder::system(cmd);
    }
    else if (P2P_T2U == MainThread::Instance()->m_P2pType || P2P_SECUREYE_T2U == MainThread::Instance()->m_P2pType)
    {
#if defined(_SDK_SC335X_16M_)
        Cmder::system("cd /plugs/335_file;killall -9 T2uSvr_dog.sh;killall -9 T2uSvr");
#else
        Cmder::system("cd /mnt;killall -9 T2uSvr_dog.sh;killall -9 T2uSvr");
#endif
    }
    sleep(1);
}
#endif

#ifdef _SUPPORT_RSP2P_
RS_BOOL MainThread::InitRSP2P()
{
    const IpcSysJsonPara::SysGeneralParam_t *pstSysGeneralParam = NULL;
    GetStructPtrM(pstSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
    if (pstSysGeneralParam->P2PSwitch == 1 || pstSysGeneralParam->P2PSwitch == 0)
    {
        ReadOnlyparam_t stReadOnlyparam = {0};
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);

        if (IsRsP2pVaild())
        {
#ifdef _SUPPORT_NETWORK_P2PPUSH_
#if defined(__PLATFORM_MTK_SSC327DE__)
            destroyP2p();
#endif
#endif
            app_agent::app_agent_server_start();
#ifndef _SUPPORT_RSP2P_PROCESS_MODE_
            Cmder::system("cd /mnt; ./Agent &");
#endif
            return RS_TRUE;
        }
    }

    return RS_FALSE;
}
#endif

#if !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__)
void pSetParamCallBack(void *stpAutoFocusInfo, AF_PARAM_STATE_E flag, int channel)
{
    if (stpAutoFocusInfo == NULL)
    {
        return;
    }

    unsigned int u32ChnParamBit = 0;
    SET_BIT_UNINT(&u32ChnParamBit, channel);

    switch (flag)
    {
    case AF_SET_PARAM:
    {
        IpcSysJsonPara::AUTO_FOCUS_INFO_T stAutoFocusInfo[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusInfo);
        rs_memcpy_s(&stAutoFocusInfo[channel], sizeof(IpcSysJsonPara::AUTO_FOCUS_INFO_T),
                    (IpcSysJsonPara::AUTO_FOCUS_INFO_T *)stpAutoFocusInfo, sizeof(IpcSysJsonPara::AUTO_FOCUS_INFO_T));
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusInfo, u32ChnParamBit, true);
    }
    break;
    case AF_GET_PARAM:
    {
        IpcSysJsonPara::AUTO_FOCUS_INFO_T stAutoFocusInfo[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusInfo);
        rs_memcpy_s((IpcSysJsonPara::AUTO_FOCUS_INFO_T *)stpAutoFocusInfo, sizeof(IpcSysJsonPara::AUTO_FOCUS_INFO_T),
                    &stAutoFocusInfo[channel], sizeof(IpcSysJsonPara::AUTO_FOCUS_INFO_T));
    }
    break;
    case AF_SET_CALIB_PARAM:
    {
        ReadOnlyparam_t ReadOnlyparam = {0};
        IpcSysJsonPara::AUTO_FOCUS_INFO_T *pAutoFocusInfo = (IpcSysJsonPara::AUTO_FOCUS_INFO_T *)stpAutoFocusInfo;
        if (pIpcJParmManage().readonly_param()->ReadBackupParam(&ReadOnlyparam))
        {
            ReadOnlyparam.CalibValue.NewZoomFocusShift = pAutoFocusInfo->NewZoomFocusShift;
            ReadOnlyparam.CalibValue.CalibShiftPostion = pAutoFocusInfo->CalibShiftPostion;
            ReadOnlyparam.ChnsCalibValue[channel].NewZoomFocusShift = pAutoFocusInfo->NewZoomFocusShift;
            ReadOnlyparam.ChnsCalibValue[channel].CalibShiftPostion = pAutoFocusInfo->CalibShiftPostion;
            pIpcJParmManage().readonly_param()->WriteBackupParam(&ReadOnlyparam);
        }

        IpcSysJsonPara::AUTO_FOCUS_INFO_T stAutoFocusInfo[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusInfo);
        rs_memcpy_s(&stAutoFocusInfo[channel], sizeof(IpcSysJsonPara::AUTO_FOCUS_INFO_T),
                    (IpcSysJsonPara::AUTO_FOCUS_INFO_T *)stpAutoFocusInfo, sizeof(IpcSysJsonPara::AUTO_FOCUS_INFO_T));
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusInfo, u32ChnParamBit, true);
    }
    break;
    }
}
#endif

void pSetReportCallBack(int s32state, int s32ZoomPos, int s32FocusPos, int s32PadNum, int s32ZoomStepMode, int s32FocusStepMode, int channel)
{
    if (s32state && (MainThread::Instance()->m_focusState[channel] != (RS_BOOL)s32state))
    {
        AlarmManage::Instance()->ReleaseAlarm(ALARM_OD, channel);
        CIntelligent::Instance()->ControlIntForImageChange(channel, E_INT_CONTROL_OD, false);
        AlarmManage::Instance()->ReleaseAlarm(ALARM_MOTION, channel);
        CIntelligent::Instance()->ControlIntForImageChange(channel, E_INT_CONTROL_MD, false);
    }
    else
    {
        if (s32state == 0)
        {
            IpcSysJsonPara::ODParam_t *pODParam = NULL;
            GetStructPtrM(pODParam, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
            CIntelligent::Instance()->ControlIntForImageChange(channel, E_INT_CONTROL_OD, pODParam[channel].ODSwitch);
            IpcSysJsonPara::MotionParam_t *pMDParam = NULL;
            GetStructPtrM(pMDParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
            CIntelligent::Instance()->ControlIntForImageChange(channel, E_INT_CONTROL_MD, pMDParam[channel].MotionSwitch);
        }
    }

    MainThread::Instance()->m_focusState[channel] = (RS_BOOL)s32state;

    ALARM_INFO_S stAlarmInfo{};
    stAlarmInfo.AlarmType = AUTOFOCUS_INFOR_E;
    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
    stAlarmInfo.AutoFocusAlarm.ChannelMask = (1 << channel);
    stAlarmInfo.AutoFocusAlarm.autoFocusState = s32state;
    stAlarmInfo.AutoFocusAlarm.curZoomValue = s32ZoomPos;
    stAlarmInfo.AutoFocusAlarm.curFocusValue = s32FocusPos;
    stAlarmInfo.AutoFocusAlarm.ShiftRange = s32PadNum;
    stAlarmInfo.AutoFocusAlarm.zoomStep = s32ZoomStepMode;
    stAlarmInfo.AutoFocusAlarm.focusStep = s32FocusStepMode;
    stAlarmInfo.AutoFocusAlarm.StructSize = sizeof(AUTOFOCUS_CONTROL);
    std::shared_ptr<newAlarmBase> AlarmInfo = std::make_shared<newAlarmEvent>(PTZINFO, std::make_shared<ALARM_INFO_S>(stAlarmInfo));
    newEventManage::instance().addAlarm(SUBS_PTZ_INFO, PTZINFO, AlarmInfo);
}

bool pSetSwitchAeCallBack(bool bSwitchFlag, int channel)
{
#ifdef __PLATFORM_NT9852X__
    return true;
#else
    return false;
#endif
}

#ifdef _SUPPORT_RS_FOCUS_
RS_S32 RSFocusParamCallBack(RSFOCUS_PARAM_STATE_E flag, RS_VOID *pData)
{
    if (pData == NULL)
    {
        return -1;
    }

    switch (flag)
    {
    case RSFOCUS_GET_PARAM:
    {
        RSFOCUS_INFO_S *pRSFocusInfo = (RSFOCUS_INFO_S *)pData;
        ReadOnlyparam_t stReadOnlyparam;
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
        pRSFocusInfo->calibrateDistance = (RS_FOCUS_DISTANCE_E)stReadOnlyparam.AfParmFlag;
        rs_memcpy_s(pRSFocusInfo->curveDate, sizeof(pRSFocusInfo->curveDate), stReadOnlyparam.FocusPoint.focus, sizeof(pRSFocusInfo->curveDate));
    }
    case RSFOCUS_UPDATE_DISTANCE_PARAM:
    {
        RSFOCUS_INFO_S *pRSFocusInfo = (RSFOCUS_INFO_S *)pData;
        ReadOnlyparam_t stReadOnlyparam;
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
        stReadOnlyparam.AfParmFlag = pRSFocusInfo->calibrateDistance;
        if (pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyparam) == RS_FALSE)
        {
            DEBUG("Write ReadOnlyparam failed");
            return -1;
        }
    }
    case RSFOCUS_SAVE_CALIB_PARAM:
    {
        RSFOCUS_INFO_S *pRSFocusInfo = (RSFOCUS_INFO_S *)pData;
        ReadOnlyparam_t stReadOnlyparam;
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
        rs_memcpy_s(stReadOnlyparam.FocusPoint.focus, sizeof(pRSFocusInfo->curveDate), pRSFocusInfo->curveDate, sizeof(pRSFocusInfo->curveDate));
        stReadOnlyparam.AfParmFlag = pRSFocusInfo->calibrateDistance;
        if (pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyparam) == RS_FALSE)
        {
            DEBUG("Write ReadOnlyparam failed");
            return -1;
        }
    }
    break;
    }
    return 0;
}
#endif

static RS_VOID InitFinishCb(int finish)
{
    DEBUG("\033[1;33m [%s]<%d>[lwk][--finish=%d-----]\033[0;39m\n", __func__, __LINE__, finish);
    CIntfDomeManage::MarkNotifyFuncToRsFcus(finish == RS_TRUE ? true : false);
#if defined(_SUPPORT_RS_FOCUS_) && defined(__PLATFORM_MTK_SSC379G__)
    MainThread::Instance()->m_bInitRsfocusState = (finish == RS_TRUE ? RS_TRUE : RS_FALSE);
#endif
}

RS_S32 MainThread::InitZoomFocus()
{
    DEBUG("OK");

#if !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__)
    if (pIpcJParmManage().getFuncSwitch()->SupportRSFocus == RS_FALSE)
    {
        DEBUG("DF init");
#if defined(__PLATFORM_NT9852X__)
        Cmder::system("insmod /mnt/autofocus/mtr_ms41908m_novatek.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_novatek_df.cfg");
#elif defined(__PLATFORM_NT9853X__)
        Cmder::system("insmod /mnt/autofocus/mtr_ms41908m_ns02302.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_ns02302.cfg");
#elif defined(__PLATFORM_MTK_SSC339G__)
        Cmder::system("insmod /mnt/autofocus/mtr_ms41908m_ms339.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_ms339.cfg");
#elif defined(__PLATFORM_MTK_SSC327DE__)
        Cmder::system("insmod /mnt/autofocus/mtr_ms41908m.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_ms327.cfg");
#elif defined(__PLATFORM_MTK_SSC335X__)
        Cmder::system("insmod /mnt/autofocus/mtr_ms41908m.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_ms335.cfg");
#elif defined(__PLATFORM_MTK_SSC379G__)
        Cmder::system("insmod /mnt/autofocus/mtr_ms41968m_ssc379g.ko mtr_cfg_path=/mnt/autofocus/mtr_an41968_ssc379g.cfg");
#elif defined(__PLATFORM_MTK_SSC369G__)
        Cmder::system("insmod /mnt/autofocus/mtr_ms41908m_0.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_ms369_0.cfg");
        Cmder::system("insmod /mnt/autofocus/mtr_ms41908m_1.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_ms369_1.cfg");
        Cmder::system("insmod /mnt/autofocus/mtr_ms41908m_2.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_ms369_2.cfg");
        Cmder::system("insmod /mnt/autofocus/mtr_ms41908m_3.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_ms369_3.cfg");
#endif

        OperationAFManager::Instance()->Init(GetMaxChnNum());

        for (int ch = 0; ch < GetMaxChnNum(); ++ch)
        {
            OperationAF *pOperationAF = OperationAFManager::Instance()->Get(ch);
            AF_LENS_TYPE_E AF_LENS = (AF_LENS_TYPE_E)ProductType::Instance()->GetProductTypeInfo()->AFLensType;
            Af_Fuction pFuction{};
            if (AF_LENS == AF_LENS_30031)
            {
                pFuction.FocusTailoring[0] = 350;
            }
            pFuction.RestoreMaxEnable = pIpcJParmManage().getFuncSwitch()->DFRestoreMaxFlag ? true : false;
            pFuction.NewAFDriverEnable = pIpcJParmManage().getFuncSwitch()->IsNewAFDriverFlag ? true : false;

            DEBUG("[CH%d] LenType = %d, FocusTailoring[0] = %u, RestoreMaxEnable = %d, NewAFDriverEnable = %d",
                  ch + 1, AF_LENS, pFuction.FocusTailoring[0], pFuction.RestoreMaxEnable, pFuction.NewAFDriverEnable);

            pOperationAF->Rs_SetAutoFocusSys(AF_INIT, pFuction, AF_LENS);
            pOperationAF->Rs_SetAutoFocusCallBack(pSetParamCallBack, pSetReportCallBack, pSetSwitchAeCallBack);

            m_bZoomInit[ch] = true;
        }

         
#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC339G__) ||   \
    defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_NT9852X__) || \
    defined(__PLATFORM_NT9853X__)
        if (pIpcJParmManage().getFuncSwitch()->KeyBoardEnable)
        {
            pthread_t AlgId;
            pthread_attr_t AlgAttr;
            pthread_attr_init(&AlgAttr);

            pthread_attr_setdetachstate(&AlgAttr, PTHREAD_CREATE_DETACHED);

            if (0 != pthread_create(&AlgId, &AlgAttr, RS_KeyBoard_Thread, NULL))
            {
                pthread_attr_destroy(&AlgAttr);
                return RS_FALSE;
            }

            pthread_attr_destroy(&AlgAttr);
        }
#endif
    }
    else
    {
        
        DEBUG("RSFocus init");
#if defined(_SUPPORT_RS_FOCUS_)
#if defined(__PLATFORM_NT9852X__)
        Cmder::system("insmod /mnt/autofocus/mtr_ms41908m_novatek.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_novatek_af.cfg");
#endif
        CIntfRSFocus *pInftRSfocus = CIntfRSFocus::Instance();
        pInftRSfocus->RS_RegisterCallBack(RSFocusParamCallBack);
        RS_FOCUS_LEN_E eLenType = RS_FOCUS_LEN_INVALID;
        if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusF027ZlenFg_3)
        {
            eLenType = RS_FOCUS_LEN_F027Z;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusF028WlenFg_1)
        {
            eLenType = RS_FOCUS_LEN_F028W;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusF162ZlenFg_2)
        {
            eLenType = RS_FOCUS_LEN_F162Z;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmdfYt30028FblenFg_4)
        {
            eLenType = RS_FOCUS_LEN_DF_YT30028FB;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmdfYt30033FblenFg_5)
        {
            eLenType = RS_FOCUS_LEN_DF_YT30033FB;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusGdT5097NlenFg_6)
        {
            eLenType = RS_FOCUS_LEN_T5097N;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusYT50020lenFg_7)
        {
            eLenType = RS_FOCUS_LEN_YT50020;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusF143TlenFg_8)
        {
            eLenType = RS_FOCUS_LEN_F143T;
        }
        else
        {
            DEBUG("invalid Lens type");
        }

         
#if defined(__PLATFORM_AX620__)
        eLenType = RS_FOCUS_LEN_YT50020;
        DEBUG(DBG_MAIN, "AX Lens type YT50020");
#endif

        pInftRSfocus->Init(eLenType, &InitFinishCb);
#endif
    }
#endif
    return RS_TRUE;
}

#ifdef __RS_DOME__
RS_VOID MainThread::InspectAutoTrack(bool needSetTrackPoint)
{
    
    const IpcSysJsonPara::PDFDCCParam_t *pstPDParam = NULL;
    GetStructPtrM(pstPDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);
    const IpcSysJsonPara::DomeParam_t *pstDomeParam = NULL;
    GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);

    IpcSysJsonPara::DomeParam_t stDomeParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);

    if (pstDomeParam->stDomeTrackParam.u8PDTrackSwitch == 1 && pstPDParam->ChnSwitch == 1)
    {

        stDomeParam.stDomeTrackParam.u8AutoTrackSwitch = 1;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);

        CIntfDomeManage::Instance()->CtrAutoTrackMode(0, needSetTrackPoint);
        CIntfDomeManage::Instance()->SetSelfAdaptModeEnable(RS_TRUE); 
    }
    else
    {
        stDomeParam.stDomeTrackParam.u8AutoTrackSwitch = 0;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);

        CIntfDomeManage::Instance()->CtrCancelTrackMode();
        CIntfDomeManage::Instance()->SetSelfAdaptModeEnable(RS_FALSE); 
    }
}
#endif

#ifdef _SUPPORT_RS_FOCUS_
RS_S32 MainThread::InitFocusMode()
{
#if defined(__PLATFORM_AX620__)
    CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_SEMI_AUTO); 
#else
    const IpcSysJsonPara::Ptz_Set_t *pstPtzSet = NULL;
    GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);
    RS_S32 FocusMode = pstPtzSet->UnitPtzFocus[0].FocusMode;
    
    // CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_AUTO);
    
    switch (FocusMode)
    {
    case 0:
        CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_AUTO);
        break;
    case 1:
        CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_SEMI_AUTO);
        break;
    case 2:
        CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_NO_FOCUS);
        break;
    default:
        DEBUG("param error");
        break;
    }
#endif
    return RS_TRUE;
}
RS_VOID MainThread::SetFocusMode(RS_S32 FocusMode)
{
    
    // CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_AUTO);
    
    DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
    switch (FocusMode)
    {
    case 0:
        CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_QUICKUSE_AUTOFOCUS, &PtzCtrlInfo); 
        CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_AUTO);
        break;
    case 1:
        CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_SEMI_AUTO);
        break;
    case 2:
        CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_NO_FOCUS);
        break;
    default:
        DEBUG("param error");
        break;
    }
}
#endif

#ifdef _SUPPORT_NETWORK_P2PPUSH_
RS_S32 MainThread::SaveP2pParam(IpcSysJsonPara::P2PParam_t *pP2Param)
{
    if (!pP2Param || (0 == pIpcJParmManage().getFuncSwitch()->P2pType))
    {
        DEBUG("param error");
        return -1;
    }

    IpcSysJsonPara::Rsp2pFlashParam_t pstP2pFlashParam = {0};
    FlashManage::Instance()->ReadFlash(FlashManage::P2PParam_E, &pstP2pFlashParam, sizeof(pstP2pFlashParam));
    rs_memcpy_s(&pstP2pFlashParam.P2PParamSet, sizeof(IpcSysJsonPara::P2PParam_t), pP2Param, sizeof(IpcSysJsonPara::P2PParam_t));

    GetP2pType(pP2Param);
    DEBUG("*---p2ptype:[%d]--Uid:[%s]--Uid_len:[%d]-*", m_P2pType, pP2Param->Uid, strlen(pP2Param->Uid));

    if (strlen(pP2Param->Uid) == 0) 
    {
        Cmder::system("cd /mnt;./kill_P2P.sh &");
    }

    const IpcSysJsonPara::SysGeneralParam_t *pstSysGeneralParam = NULL;
    GetStructPtrM(pstSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
    if (pstSysGeneralParam->P2PSwitch == 1 || pstSysGeneralParam->P2PSwitch == 0)
    {
#ifdef _SUPPORT_RSP2P_
        ReadOnlyparam_t stReadOnlyparam = {0};
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
        if (IsRsP2pVaild())
        {
            RS_S8 cmd[128] = {0};
            Cmder::system("cd /mnt;./kill_P2P.sh &");
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;killall -9 Agent");
            Cmder::system(cmd);
            if (IsRsP2pVaild())
            {
                app_agent::app_agent_server_start();
#ifndef _SUPPORT_RSP2P_PROCESS_MODE_
                Cmder::system("cd /mnt; ./Agent &");
#endif
            }
        }
        else
        {
            RS_S8 cmd[128] = {0};
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;killall -9 Agent");
            Cmder::system(cmd);
        }
#endif

        if (m_P2pType == P2P_TUTK)
        {
            Cmder::system("cd /mnt;./kill_P2P.sh &");
            Cmder::system("cd /mnt;./kill_P2P.sh &");
            sleep(2);
            RS_S8 cmd[128] = {0};

#if defined(_SDK_SC335X_16M_)
            rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;/mnt/P2PTunnelServer_dog.sh %s &", pP2Param->Uid);
#else
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;/mnt/P2PTunnelServer_dog.sh %s &", pP2Param->Uid);
#endif
            Cmder::system(cmd);
        }
        else if (m_P2pType == P2P_RST_TUTK)
        {
            Cmder::system("cd /mnt;./kill_P2P.sh &");
            sleep(2);
            RS_S8 cmd[128] = {0};
#if defined(_SDK_SC335X_16M_)
            rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;/mnt/P2PTunnelServer_dog.sh %s &", pP2Param->Uid + 3);
#else
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;/mnt/P2PTunnelServer_dog.sh %s &", pP2Param->Uid + 3);
#endif
            Cmder::system(cmd);
            RS_S8 port[8] = "80";
            RS_S8 host[32] = "push.iotcplatform.com";
            RS_S8 P2pUid[32] = {0};
            rs_strcpy_s(P2pUid, sizeof(P2pUid), pP2Param->Uid + 3);
            DEBUG("port:%s", port);
            DEBUG("host:%s", host);
            DEBUG("P2pUid:%s", P2pUid);
            const IpcSysJsonPara::PushMsgParam_t *pstPushMsgParam = NULL;
            GetStructPtrM(pstPushMsgParam, IpcSysJsonPara::PushMsgParam_t, IpcSysJsonPara::TYPE_PUSHMSGPARAM);
            RS_U64 tNotification = pstPushMsgParam->pushNotification * 60;
        }
        else if (m_P2pType == P2P_T2U)
        {
            RS_S8 cmd[128] = {0};
            Cmder::system("cd /mnt;./kill_P2P.sh &");
            sleep(2);
            std::string T2Udomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_HZ_VV_P2P_DOAMIN);
#if defined(_SDK_SC335X_16M_)
            rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./T2uSvr_dog.sh %s %s 8000 &", pP2Param->Uid, T2Udomain.c_str());
#elif defined(__PLATFORM_NT9856X__)
            Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
            ChangeT2UP2PConfFile(pP2Param, T2Udomain.c_str(), 8000);
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh %s %s 8000 &", pP2Param->Uid, T2Udomain.c_str());
#endif

            Cmder::system(cmd);
        }
        else if (m_P2pType == P2P_SECUREYE_T2U)
        {
            RS_S8 cmd[128] = {0};
            Cmder::system("cd /mnt;./kill_P2P.sh &");
            sleep(2);
            if (strncmp(pP2Param->Uid, "SAT", strlen("SAT")) == 0)
            {
#if defined(_SDK_SC335X_16M_)
                rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./T2uSvr_dog.sh %s sap2p.goview8.co 8000 &", pP2Param->Uid);
#elif defined(__PLATFORM_NT9856X__)
                Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                ChangeT2UP2PConfFile(pP2Param, "sap2p.goview8.co", 8000);
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh %s sap2p.goview8.co 8000 &", pP2Param->Uid);
#endif
            }
            else if (strncmp(pP2Param->Uid, "RDS", strlen("RDS")) == 0)
            {
#if defined(_SDK_SC335X_16M_)
                rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./T2uSvr_dog.sh %s cloud.antinco.vn 8000 &", pP2Param->Uid);
#elif defined(__PLATFORM_NT9856X__)
                Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                ChangeT2UP2PConfFile(pP2Param, "cloud.antinco.vn", 8000);
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh %s cloud.antinco.vn 8000 &", pP2Param->Uid);
#endif
            }
            else
            {
                std::string strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_SELF_VV_P2P_DOAMIN);
#if defined(_SDK_SC335X_16M_)
                rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./T2uSvr_dog.sh %s %s 8000 &", pP2Param->Uid, strdomain.c_str());
#elif defined(__PLATFORM_NT9856X__)
                Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                ChangeT2UP2PConfFile(pP2Param, strdomain.c_str(), 8000);
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh %s %s 8000 &", pP2Param->Uid, strdomain.c_str());
#endif
            }
            Cmder::system(cmd);
        }
        else
        {
            Cmder::system("cd /mnt;./kill_P2P.sh &");
            DEBUG("type error");
            return -1;
        }
    }

    return 0;
}
#endif

static RS_S32 DelAddrParam(char *ptr, char *localaddr)
{
    char *strPtr = ptr;
    char *straddr = localaddr;
    char *ptrS = NULL, *ptrE = NULL;
    char addr[64] = {0};
    char cmd[128] = {0};

    if (strPtr == NULL)
    {
        return -1;
    }

    while (1)
    {
        ptrS = strstr(strPtr, "inet6 addr: ");
        if (ptrS != NULL)
        {
            ptrS += strlen("inet6 addr: ");
            ptrE = strstr(strPtr, " Scope:");
            if (ptrE != NULL)
            {
                rs_memset_s(addr, sizeof(addr), 0, sizeof(addr));
                rs_memcpy_s(addr, sizeof(addr), ptrS, (ptrE - ptrS));
                if ((strstr(ptrE, "Link") != NULL && strstr(straddr, "fe80") != NULL) || (strstr(ptrE, "Global") != NULL)) 
                {
                    rs_snprintf_s(cmd, sizeof(cmd), sizeof(cmd) - 1, "ifconfig eth0 del %s", addr);
                    DEBUG("\033[1m\033[31;43m<%s>(%d)  cmd:%s  \033[0m\n", __func__, __LINE__, cmd);
                }
                
                Cmder::system(cmd);
                strPtr = ptrE + strlen(" Scope:");
            }
            else
            {
                return -1;
            }
        }
        else
        {
            return -1;
        }
    }
}

#ifndef __PLATFORM_MTK_SSC335X__
static char g_ipv6GW[64] = "\0";
RS_BOOL MainThread::InitIpv6Set()
{
    const IpcSysJsonPara::Ipv6setting_t *stIpv6ParamSet = NULL;
    GetStructPtrM(stIpv6ParamSet, IpcSysJsonPara::Ipv6setting_t, IpcSysJsonPara::TYPE_NETWORK_IPV6);
    SetIPV6Addr(stIpv6ParamSet);
    return RS_TRUE;
}

RS_S32 MainThread::SetIPV6Addr(const IpcSysJsonPara::Ipv6setting_t *addr)
{
    FILE *pfDocFd = NULL;
    RS_S8 s8DocPath[] = "/tmp/ipv6addr.txt";
    RS_S8 s8StrTmp[512], s8Cmd[128], localaddr[40];
    rs_memset_s(s8Cmd, 128, 0, 128);
    rs_memset_s(s8StrTmp, 512, 0, 512);
    rs_memset_s(localaddr, 40, 0, 40);
    rs_memcpy_s(localaddr, sizeof(localaddr), addr->Local_ipv6_addr, strlen(addr->Local_ipv6_addr));
    if (strlen(addr->Local_ipv6_addr) >= strlen("0::0:0:0:0/0"))
    {
        bool isDelAddrParam = false;
        for (int times = 0; times < 4; times++)
        {
            
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 | grep \"inet6 addr:\" > %s", SYS_SBIN_PATH, s8DocPath);
            Cmder::system(s8Cmd);

            pfDocFd = fopen(s8DocPath, "r");
            if (NULL == pfDocFd)
            {
                CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
                return 0;
            }

            Cmder::system("cat /tmp/ipv6addr.txt");
            
            while (NULL != fgets(s8StrTmp, 512, pfDocFd))
            {
                DelAddrParam(s8StrTmp, localaddr);
                isDelAddrParam = true;
            }

            if (isDelAddrParam)
            {
                break;
            }

            fclose(pfDocFd);
            usleep(500 * 1000);
        }

        
        rs_memset_s(s8Cmd, 128, 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "ip -6 addr add %s/%d dev eth0", addr->Local_ipv6_addr, addr->prefixlen);
        Cmder::system(s8Cmd);
    }

    
    if (strcmp(g_ipv6GW, addr->Global_ipv6_addr) != 0)
    {
        if (g_ipv6GW[0] != '\0')
        {
            rs_memset_s(s8Cmd, 128, 0, 128);
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "/sbin/route -A inet6 del %s dev eth0", g_ipv6GW);
            Cmder::system(s8Cmd);
        }

        
        rs_memset_s(s8Cmd, 128, 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "/sbin/route -A inet6 add %s dev eth0", addr->Global_ipv6_addr);
        Cmder::system(s8Cmd);
        rs_strcpy_s(g_ipv6GW, sizeof(g_ipv6GW), addr->Global_ipv6_addr);
    }

    return 0;
}

RS_S32 MainThread::GetIPV6Addr(char *ipaddr, int bufSize)
{
	if(!ipaddr || bufSize <= 0)
	{
		return -1;
	}
    FILE *pfDocFd = NULL;
    RS_S8 s8DocPath[] = "/tmp/ipv6addr.txt";
    RS_S8 s8StrTmp[513], s8Cmd[128], *ptrS = NULL, *ptrE = NULL;

    rs_memset_s(s8Cmd, 128, 0, 128);
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 | grep \"inet6 addr:\" > %s", SYS_SBIN_PATH, s8DocPath);
    Cmder::system(s8Cmd);

    pfDocFd = fopen(s8DocPath, "r");
    if (NULL == pfDocFd)
    {
        CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
        return -1;
    }

    if (NULL != fgets(s8StrTmp, 512, pfDocFd))
    {
        s8StrTmp[512] = '\0';
        ptrS = strstr(s8StrTmp, "inet6 addr:");
        if (ptrS != NULL)
        {
            ptrS += strlen("inet6 addr: ");
            ptrE = strstr(s8StrTmp, "Scope:");
            if (ptrE != NULL && ((ptrE - ptrS) > 0) && (bufSize > (ptrE - ptrS)))
            {
                rs_memcpy_s(ipaddr, bufSize, ptrS, (ptrE - ptrS));
            }
            else
            {
                fclose(pfDocFd);
                return -1;
            }
        }
        else
        {
            fclose(pfDocFd);
            return -1;
        }
    }
    else
    {
        fclose(pfDocFd);
        return -1;
    }

    fclose(pfDocFd);
    return 0;
}

RS_S32 MainThread::GetIPV6GlobalAddr(char *ipaddr, int bufSize)
{
	if(!ipaddr || bufSize <= 0)
	{
		return -1;
	}
	
    FILE *pfDocFd = NULL;
    RS_S8 s8DocPath[] = "/tmp/ipv6addr.txt";
    RS_S8 s8StrTmp[513], s8Cmd[128], *ptrS = NULL, *ptrE = NULL;

    rs_memset_s(s8Cmd, 128, 0, 128);
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 | grep \"inet6 addr:\" | grep \"Global\" > %s", SYS_SBIN_PATH, s8DocPath);
    Cmder::system(s8Cmd);

    pfDocFd = fopen(s8DocPath, "r");
    if (NULL == pfDocFd)
    {
        CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
        return -1;
    }

    if (NULL != fgets(s8StrTmp, 512, pfDocFd))
    {
        s8StrTmp[512] = '\0';
        ptrS = strstr(s8StrTmp, "inet6 addr:");
        if (ptrS != NULL)
        {
            ptrS += strlen("inet6 addr: ");
            ptrE = strstr(s8StrTmp, "Scope:");
            if (ptrE != NULL && ((ptrE - ptrS) > 0) && (bufSize > (ptrE - ptrS)))
            {
                rs_memcpy_s(ipaddr, bufSize, ptrS, (ptrE - ptrS));
            }
            else
            {
                fclose(pfDocFd);
                return -1;
            }
        }
        else
        {
            fclose(pfDocFd);
            return -1;
        }
    }
    else
    {
        fclose(pfDocFd);
        return -1;
    }

    fclose(pfDocFd);
    return 0;
}

RS_S32 MainThread::Delipv6Addr(char *addr, int prelength)
{
    char s8Cmd[128] = {0};
    if (prelength == 0)
    {
        rs_snprintf_s(s8Cmd, sizeof(s8Cmd), sizeof(s8Cmd) - 1, "%s/ifconfig eth0 del %s", SYS_SBIN_PATH, addr);
        Cmder::system(s8Cmd);
        mSleep(200);
    }
    else
    {
        rs_snprintf_s(s8Cmd, sizeof(s8Cmd), sizeof(s8Cmd) - 1, "%s/ifconfig eth0 del %s/%d", SYS_SBIN_PATH, addr, prelength);
        Cmder::system(s8Cmd);
        mSleep(200);
    }
    DEBUG("<%s>", s8Cmd);
    return 0;
}

RS_S32 MainThread::GetIPV6Addr_NEW(IpcSysJsonPara::Ipv6setting_t *addr, bool type)
{
    FILE *pfDocFd = NULL;
    RS_S8 s8DocPath[] = "/tmp/ipv6addr.txt";
    RS_S8 s8StrTmp[512] = {0}, s8Cmd[128] = {0}, globaladdrbp[40] = {0}, txtaddr[40] = {0}, *ptrS = NULL, *ptrE = NULL, *ptrC = NULL;
    int prefixlenbp = 0;
    bool haveMixpre = false, haveipv6 = false;
    rs_strncpy_s(globaladdrbp, sizeof(globaladdrbp), addr->Global_ipv6_addr, strlen(addr->Global_ipv6_addr));
    prefixlenbp = addr->prefixlen;

    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 | grep \"inet6 addr:\" | grep \"Global\" > %s", SYS_SBIN_PATH, s8DocPath);
    Cmder::system(s8Cmd);

    pfDocFd = fopen(s8DocPath, "r");
    while (!feof(pfDocFd))
    {
        fgets(s8StrTmp, 512, pfDocFd);
        ptrS = strstr(s8StrTmp, "inet6 addr: ");
        if (ptrS != NULL)
        {
            ptrS += strlen("inet6 addr: ");
            ptrE = strstr(ptrS, "Scope:");
            ptrC = strstr(s8StrTmp, "/");
            if (ptrE != NULL)
            {
                rs_memset_s(txtaddr, sizeof(txtaddr), 0, sizeof(txtaddr));
                rs_memcpy_s(txtaddr, sizeof(txtaddr), ptrS, (ptrC - ptrS));
                DEBUG("\033[1m\033[31;43m<%s>(%d)  -----------------Global_ipv6_addr:%s----------  \033[0m\n", __func__, __LINE__, addr->Global_ipv6_addr);
                if (strncmp(txtaddr, addr->Global_ipv6_addr, sizeof(addr->Global_ipv6_addr)) != 0) 
                {
                    rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
                    rs_memset_s(addr->Global_ipv6_addr, sizeof(addr->Global_ipv6_addr), 0, sizeof(addr->Global_ipv6_addr));
                    rs_memcpy_s(addr->Global_ipv6_addr, sizeof(addr->Global_ipv6_addr), ptrS, (ptrC - ptrS));
                    DEBUG("\033[1m\033[31;43m<%s>(%d)  -----------------txtaddr:%s----------  \033[0m\n", __func__, __LINE__, txtaddr);
                    if (strstr(ptrS, "/128") != NULL)
                    {
                        addr->prefixlen = 128;
                        haveMixpre = 0;
                        haveipv6 = 1;
                        continue;
                    }
                    else
                    {
                        char num[8] = {0};
                        char *ptrBegin = strstr(ptrS, "/");
                        ptrBegin += 1; 
                        char *ptrEnd = strstr(ptrBegin, " ");
                        rs_memcpy_s(num, sizeof(num), ptrBegin, (ptrEnd - ptrBegin));
                        // prefixlen = atoi(ptrEnd-ptrBegin);
                        DEBUG("prefixlen =%s", num);
                        addr->prefixlen = atoi(num);
                        haveMixpre = 1;
                        haveipv6 = 1;
                        DEBUG("\033[1m\033[31;43m<%s>(%d)  -----------------del IPV6----------  \033[0m\n", __func__, __LINE__);
                        rs_snprintf_s(s8Cmd, sizeof(s8Cmd), sizeof(s8Cmd) - 1, "ifconfig eth0 del %s/%d", globaladdrbp, prefixlenbp);
                        Cmder::system(s8Cmd);
                        fclose(pfDocFd);
                        break;
                    }
                }
            }
            else
            {
                fclose(pfDocFd);
                return -1;
            }
        }
        else
        {
            fclose(pfDocFd);
            if (haveipv6)
            {
                DEBUG("\033[1m\033[31;43m<%s>(%d)  -----------------del IPV6----------  \033[0m\n", __func__, __LINE__);
                rs_snprintf_s(s8Cmd, sizeof(s8Cmd), sizeof(s8Cmd) - 1, "ifconfig eth0 del %s/%d", globaladdrbp, prefixlenbp);
                Cmder::system(s8Cmd);
                return 0;
            }
            else
            {
                return -1;
            }
        }
    }

    return 0;
}
#endif

void MainThread::GetIpv4DnsAddr(unsigned char *buf1, unsigned int buf1_sz, unsigned char *buf2, unsigned int buf2_sz)
{
    FILE *pfDocFd;
    int buf_use = RS_TRUE;
    U32 u32dns = 0;
    char dnsbuf[10][40] = {0};
    char s8Cmd[64] = "cat /etc/resolv.conf";
    rs_memset_s(buf1, buf1_sz, 0, buf1_sz);
    rs_memset_s(buf2, buf2_sz, 0, buf2_sz);

    if (buf1_sz < 4 || buf2_sz < 4)
    {
        DEBUG("buf1:%d, buf2:%d buf1_sz>=4 or buf2_sz>=4\n", buf1_sz, buf2_sz);
        return;
    }

    pfDocFd = popen(s8Cmd, "r");
    if (!pfDocFd) return;
   
    char temp[40]; 
    int i;
    for (i = 0; i < 10 && fgets(temp, sizeof(temp), pfDocFd) != NULL; i++) {
        sscanf_s(temp, "%39s", dnsbuf[i],sizeof(dnsbuf[i]));
    }

    for (int i = 0; i < 10; i++)
    {
        std::string checkstr = dnsbuf[i];
        if (strstr(dnsbuf[i], ".") && IsIpString(checkstr))
        {
            if (buf_use)
            {
                u32dns = inet_addr(dnsbuf[i]);
                buf1[0] = u32dns & 0xff;
                buf1[1] = (u32dns >> 8) & 0xff;
                buf1[2] = (u32dns >> 16) & 0xff;
                buf1[3] = (u32dns >> 24) & 0xff;
                buf_use = RS_FALSE;
            }
            else
            {
                u32dns = inet_addr(dnsbuf[i]);
                buf2[0] = u32dns & 0xff;
                buf2[1] = (u32dns >> 8) & 0xff;
                buf2[2] = (u32dns >> 16) & 0xff;
                buf2[3] = (u32dns >> 24) & 0xff;
            }
        }
    }

    pclose(pfDocFd);
    return;
}

void MainThread::GetIpv6DnsAddr(unsigned char *buf1, unsigned int buf1_sz, unsigned char *buf2, unsigned int buf2_sz)
{
    FILE *pfDocFd;
    int buf_use = RS_TRUE;
    U32 u32dns = 0;
    char dnsbuf[10][40] = {0};
    char s8Cmd[64] = "cat /etc/resolv.conf";
    rs_memset_s(buf1, buf1_sz, 0, buf1_sz);
    rs_memset_s(buf2, buf2_sz, 0, buf2_sz);

    pfDocFd = popen(s8Cmd, "r");
	if (!pfDocFd) return;

    char temp[40]; 
    int i;
    for (i = 0; i < 10 && fgets(temp, sizeof(temp), pfDocFd) != NULL; i++) {
        sscanf_s(temp, "%39s", dnsbuf[i],sizeof(dnsbuf[i]));
    }

    for (int i = 0; i < 10; i++)
    {
        if (strstr(dnsbuf[i], ":"))
        {
            if (buf_use)
            {
                rs_memcpy_s((char *)buf1, buf1_sz, dnsbuf[i], buf1_sz);
                buf_use = RS_FALSE;
            }
            else
            {
                rs_memcpy_s((char *)buf2, buf2_sz, dnsbuf[i], buf2_sz);
            }
        }
    }

    pclose(pfDocFd);
    return;
}

void MainThread::SetIpv6Dns(RS_S8 *dns_addr)
{
    if (strlen(dns_addr) != 0)
    {
        RS_S8 s8Cmd[128];
        rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo nameserver %s >> /etc/resolv.conf", dns_addr);
        Cmder::system(s8Cmd);
    }
}
void MainThread::SetIpv4Dns(RS_BOOL type)
{
    FILE *pfDocFd;
    char dnsbuf[10][40] = {0};
    char s8Cmd[128] = {0};
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s", "cat /etc/resolv.conf");
    pfDocFd = popen(s8Cmd, "r");
	if (!pfDocFd) return;

    char temp[40]; 
    int i;
    for (i = 0; i < 10 && fgets(temp, sizeof(temp), pfDocFd) != NULL; i++) {
        sscanf_s(temp, "%39s", dnsbuf[i],sizeof(dnsbuf[i]));
    }

    DEBUG("dnsbuf = %s %s %s %s %s %s %s %s %s %s\n",
          dnsbuf[0], dnsbuf[1], dnsbuf[2], dnsbuf[3], dnsbuf[4], dnsbuf[5], dnsbuf[6], dnsbuf[7], dnsbuf[8], dnsbuf[9]);
    if (type)
    {
        rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s", "echo "
                                                 " > /etc/resolv.conf");
        Cmder::system(s8Cmd);
    }
    for (int i = 0; i < 9; i++)
    {
        if (strstr(dnsbuf[i], "nameserver") && (strstr(dnsbuf[i + 1], ":") == NULL))
        {
            SetIpv6Dns(dnsbuf[i + 1]);
        }
    }

    pclose(pfDocFd);
    return;
}

#ifndef __PLATFORM_MTK_SSC335X__
void MainThread::Initipv6Addr(const IpcSysJsonPara::Ipv6setting_t *pstIpv6ParamSet)
{
    char g_Ipv6addr[64] = {0};
    char s8Cmd[128] = {0};

    if (pstIpv6ParamSet == NULL)
    {
        GetStructPtrM(pstIpv6ParamSet, IpcSysJsonPara::Ipv6setting_t, IpcSysJsonPara::TYPE_NETWORK_IPV6);
    }

    while (GetIPV6GlobalAddr(g_Ipv6addr, sizeof(g_Ipv6addr)) == 0)
    {
        Delipv6Addr(g_Ipv6addr);
        rs_memset_s(g_Ipv6addr, sizeof(g_Ipv6addr), 0, sizeof(g_Ipv6addr));
    }
}
#endif

RS_S32 MainThread::getNetLinkState()
{
    RS_S32 skfd;
    struct ifreq ifr;
    rs_memset_s(&ifr, sizeof(ifr), 0, sizeof(ifr));
    rs_strcpy_s(ifr.ifr_name, sizeof(ifr.ifr_name), "eth0");
    if ((skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        DEBUG("socket:%s", strerror(errno));
        return -1;
    }

    if (ioctl(skfd, SIOCGMIIPHY, &ifr) < 0)
    {
        DEBUG("ioctl:%s", strerror(errno));
        close(skfd);
        return -1;
    }
    mii_ioctl_data *md = (mii_ioctl_data *)&ifr.ifr_data;
    md->reg_num = 0x01;

    if (ioctl(skfd, SIOCGMIIREG, &ifr) < 0)
    {
        DEBUG("ioctl:%s", strerror(errno));
        close(skfd);
        return -1;
    }

    close(skfd);
    return ((md->val_out & BMSR_LSTATUS) >> 2);
}

RS_S32 MainThread::getDeviceMacInfo(RS_U8 *pu8mac, const RS_S8 *tif)
{
    RS_S32 s32RetValue = 0;
    RS_S32 fd = -1;

    struct ifreq ifr;

    if (NULL == pu8mac || NULL == tif)
    {
        return -1;
    }

    /* if dev name is too long, just report error. */
    if (strlen(tif) > IFNAMSIZ)
    {
        return -2;
    }

    rs_strcpy_s(ifr.ifr_name, sizeof(ifr.ifr_name), tif);
    if ((fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        return -3;
    }

    if (ioctl(fd, SIOCGIFHWADDR, &ifr, sizeof(ifr)) < 0)
    {
        s32RetValue = -4;
    }
    else
    {
        rs_memcpy_s(pu8mac, ETH_ALEN, (RS_U8 *)&(ifr.ifr_hwaddr.sa_data[0]), ETH_ALEN);
    }

    close(fd);
    return s32RetValue;
}

static RS_U64 monotonic_us()
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000000ULL + tv.tv_usec;
}

 
static RS_S32 arpping(RS_U8 *test_ip, RS_U8 *from_ip, RS_U8 *from_mac, const RS_S8 *test_interface)
{
    RS_S32 timeout_ms, const_int_1 = 1, flags;
    
    struct pollfd pfd[1];
    RS_S32 s = 0;
    // s = pfd[0].fd;       /* socket */
    RS_S32 rv = 0;        /* "no reply received" yet */
    struct sockaddr addr; /* for interface name */
    arpMsg_t arp, recvArp;

    /*  scoket.                   arp .
          PF_PACKET   .socket   SOCK_PACKET.	*/

    s = socket(PF_PACKET, SOCK_PACKET, htons(ETH_P_ARP));
    if (s == -1)
    {
        DEBUG("can not create raw socket\n");
        return -1;
    }

    if (setsockopt(s, SOL_SOCKET, SO_BROADCAST, &const_int_1, sizeof(const_int_1)) == -1)
    {
        DEBUG("cannot enable bcast on raw socket\n");
        goto ret;
    }

    flags = fcntl(s, F_GETFL, 0);
    if (0 != fcntl(s, F_SETFL, flags | O_NONBLOCK))
    {
        return -1;
    }

    
    /* send arp request */
    rs_memset_s(&arp, sizeof(arp), 0, sizeof(arp));
    rs_memset_s(arp.h_dest, 6, 0xff, 6);       /* MAC DA */
    rs_memcpy_s(arp.h_source, 6, from_mac, 6); /* MAC SA */
    arp.h_proto = htons(ETH_P_ARP);            /* protocol type (Ethernet) */
    arp.htype = htons(ARPHRD_ETHER);           /* hardware type */
    arp.ptype = htons(ETH_P_IP);               /* protocol type (ARP message) */
    arp.hlen = 6;                              /* hardware address length */
    arp.plen = 4;                              /* protocol address length */
    arp.operation = htons(ARPOP_REQUEST);      /* ARP op code */
    rs_memcpy_s(arp.sHaddr, 6, from_mac, 6);   /* source hardware address */

    
    if (memcmp(test_ip, from_ip, 4) != 0)
    {
        rs_memcpy_s(arp.sInaddr, sizeof(arp.sInaddr), from_ip, sizeof(arp.sInaddr)); /* source IP address */
    }

    /* tHaddr is zero-fiiled */                                                  /* target hardware address */
    rs_memcpy_s(arp.tInaddr, sizeof(arp.tInaddr), test_ip, sizeof(arp.tInaddr)); /* target IP address */
    // rs_memset_s(&addr, 0, sizeof(addr));

    rs_memcpy_s(addr.sa_data, sizeof(addr.sa_data), test_interface, sizeof(addr.sa_data));

    
    if (sendto(s, &arp, sizeof(arp), 0, &addr, sizeof(addr)) < 0)
    {
        // just returning 1 "no reply received" misleads it.
        DEBUG("sendto error:%s  \n\n", strerror(errno));
        goto ret;
    }

    
    timeout_ms = 1000;

    do
    {
        RS_S32 r;
        RS_U64 prevTime = monotonic_us();

        pfd[0].events = POLLIN;
        /*      poll     ，       ，
                   ppoll ，    。*/

        r = poll(pfd, 1, timeout_ms);
        if (r < 0)
        {
            break;
        }
        else
        {
            
            r = read(s, &recvArp, sizeof(recvArp));
            if (r < 0)
            {
                usleep(80 * 1000);
            }
            else
            {
                /*        ，  ip         ip,
                                   。*/
                if (r >= 0x2a && recvArp.operation == htons(ARPOP_REPLY))
                {
                    if (memcmp(test_ip, recvArp.sInaddr, sizeof(recvArp.sInaddr)) == 0)
                    {
                        
                        rv = 1;
                        break;
                    }
                }
            }
        }

        timeout_ms -= ((RS_U64)monotonic_us() - prevTime) / 1000;
    } while (timeout_ms > 0);

ret:
    close(s);
    return rv;
}

RS_S32 MainThread::checkIPConflict(RS_S8 *pstr, const RS_S8 *tif)
{
    const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
    GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
    const IpcSysJsonPara::NetGeneralParam_t *pstNetGeneral = NULL;
    GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    RS_U8 u8Mac[6] = {0}, u8Check[4] = {0}, u8Test[4] = {0};

    if (0 > GetMacAddress(tif, u8Mac))
    {
        rs_memcpy_s(u8Mac, sizeof(u8Mac), pstKeyParam->MacAddr, sizeof(pstKeyParam->MacAddr));
    }

    if (0 > GetIpAndNetMask(u8Check, NULL, tif))
    {
        rs_memcpy_s(u8Check, sizeof(u8Check), pstNetGeneral->IPAddr, sizeof(u8Check));
    }

    if (NULL == pstr)
    {
        rs_memcpy_s(u8Test, sizeof(u8Test), u8Check, sizeof(u8Test));
    }
    else
    {
        IpSeparateFuction(u8Test, pstr);
    }

    return arpping(u8Test, u8Check, u8Mac, tif);
}

RS_S32 MainThread::CheckIPExist(string dstip)
{
    char buf[512] = {0};
    string cmd = "ping " + dstip + " -w 1";
    string result;
    FILE *fp;
    fp = popen(cmd.c_str(), "r");
    if (fp == NULL)
    {
        return -1;
    }
    while (fgets(buf, sizeof(buf), fp))
    {
        result += buf;
    }
    pclose(fp);

    if (result.find("0 packets received") != std::string::npos)
    {
        return -1;
    }
    return 0;
}

RS_S32 MainThread::SetNetParamter(IpcSysJsonPara::NetGeneralParam_t *pOldParam, IpcSysJsonPara::NetGeneralParam_t *pNewParam)
{
    DEBUG("OK");
    ALARM_INFO_S stAlarmInfo;

    rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
    stAlarmInfo.AlarmType = DEVSTATUS_REPORT_E;
    stAlarmInfo.RebootResCode = REBOOT_CODE_SET_NETWORK;

    RS_BOOL bIpv4Change = RS_FALSE;
    RS_BOOL bIpv6Change = RS_FALSE;
    RS_BOOL bWifiChange = RS_FALSE;

    if (pOldParam != NULL)
    {
        rs_memcpy_s(&m_OldNetParam, sizeof(IpcSysJsonPara::NetGeneralParam_t), pOldParam, sizeof(IpcSysJsonPara::NetGeneralParam_t));
    }

    if (pNewParam != NULL)
    {
        rs_memcpy_s(&m_NewNetParam, sizeof(IpcSysJsonPara::NetGeneralParam_t), pNewParam, sizeof(IpcSysJsonPara::NetGeneralParam_t));
    }

    if (0 == memcmp(&m_OldNetParam, &m_NewNetParam, sizeof(IpcSysJsonPara::NetGeneralParam_t)) && !CHK_BIT_SHORT(&m_IPChangeFlag, 3) /*https*/
        && !CHK_BIT_SHORT(&m_IPChangeFlag, 2) /*rtsp*/)
    {
        DEBUG("SetNetParamter is same, don't handle!");
        return 0;
    }

    if (CHK_BIT_SHORT(&m_IPChangeFlag, 4))
    {
        LoginUserInfo::instance().GoAwayAllHttpUser("network_changed");
    }

    if (CHK_BIT_SHORT(&m_IPChangeFlag, 3))
    {
        LoginUserInfo::instance().GoAwayAllHttpsUser("network_changed");
    }

     
    if (m_NewNetParam.ClientPort != m_OldNetParam.ClientPort)
    {
        DEBUG("ReBoot*[%s]*<%d>* media ports are modified and need to be restarted\n", __func__, __LINE__);
        newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
        DelayRebootSystem(3);
        return 0;
    }

#if defined(_UI_5_0_)
    if (CHK_BIT(&m_OldNetParam.NetworkMode, PPPOE) != CHK_BIT(&m_NewNetParam.NetworkMode, PPPOE))
#else
    if (m_OldNetParam.NetworkMode != m_NewNetParam.NetworkMode)
#endif
    {
        DEBUG("ReBoot*[%s]*<%d>* Network mode is modified to pppoe and needs to be restarted\n", __func__, __LINE__);
        newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
        DelayRebootSystem(3);
        return 0;
    }

#if defined(_UI_5_0_)
    if (CHK_BIT(&m_NewNetParam.NetworkMode, PPPOE))
#else
    if (m_NewNetParam.NetworkMode == PPPOE)
#endif
    {
        if (0 != strncmp(m_NewNetParam.PPPOEuser, m_OldNetParam.PPPOEuser, sizeof(m_NewNetParam.PPPOEuser)) ||
            0 != strncmp(m_NewNetParam.Password, m_OldNetParam.Password, sizeof(m_NewNetParam.Password)))
        {
            DEBUG("ReBoot*[%s]*<%d>* Changing username and password in pppoe mode requires a reboot\n", __func__, __LINE__);
            newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
            DelayRebootSystem(3);
            return 0;
        }
    }

     
#ifdef _SUPPORT_UPNP_
    /*	          ，  upnp  ；             ，  upnp  ，
 
    */
    Intf_UPnP::Instance()->stopUpnpServer();
    Intf_UPnP::Instance()->stopUpnpDiscover();

    for (int i = 0; i < 25; i++)
    {
        RS_U16 tempport[4] = {0, 0, 0, 0};

        if (1 == m_OldNetParam.NewUseUPNP[0])
        {
            tempport[0] = Intf_UPnP::Instance()->checkExternWebPort();
        }

        if (1 == m_OldNetParam.NewUseUPNP[1])
        {
            tempport[1] = Intf_UPnP::Instance()->checkExternClientPort();
        }

        if (1 == m_OldNetParam.NewUseUPNP[2])
        {
            tempport[2] = Intf_UPnP::Instance()->checkExternHttpsPort();
        }

        if (1 == m_OldNetParam.NewUseUPNP[3])
        {
            tempport[3] = Intf_UPnP::Instance()->checkExternRtspPort();
        }

        DEBUG("PortEx: Client=%d(%d)(%d), Web=%d(%d)(%d), https=%d(%d)(%d), Rtsp=%d(%d)(%d)",
              Intf_UPnP::Instance()->checkExternClientPort(), m_OldNetParam.NewUseUPNP[1], tempport[1],
              Intf_UPnP::Instance()->checkExternWebPort(), m_OldNetParam.NewUseUPNP[0], tempport[0],
              Intf_UPnP::Instance()->checkExternHttpsPort(), m_OldNetParam.NewUseUPNP[2], tempport[2],
              Intf_UPnP::Instance()->checkExternRtspPort(), m_OldNetParam.NewUseUPNP[3], tempport[3]);

        if (0 == tempport[0] && 0 == tempport[1] && 0 == tempport[2] &&
            0 == tempport[3])
        {
            break;
        }

        usleep(100 * 1000);
    }
#endif

    if (m_NewNetParam.NetworkMode != m_OldNetParam.NetworkMode)
    {
        RS_S8 s8Cmd[128] = {0};

#if defined(_UI_5_0_)
        if (CHK_BIT(&m_OldNetParam.NetworkMode, PPPOE) && !CHK_BIT(&m_NewNetParam.NetworkMode, PPPOE))
        {
            rs_memset_s(s8Cmd, 128, 0, 128);
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "killall -9 adsl-connect;killall -9 pppd;killall -9 pppoe &");
            Cmder::system(s8Cmd);
            usleep(100 * 1000);
        }

        if (CHK_BIT(&m_OldNetParam.NetworkMode, WIFI) && !CHK_BIT(&m_NewNetParam.NetworkMode, WIFI))
        {
#ifdef _SUPPORT_NETWORK_WIFI_
            if (m_pCRsWpaCtrlAdapter)
            {
                m_pCRsWpaCtrlAdapter->StopWpaModule();
            }

            usleep(100 * 1000);
#endif
        }
        if (CHK_BIT(&m_OldNetParam.NetworkMode, DHCP) && !CHK_BIT(&m_NewNetParam.NetworkMode, DHCP))
        {
            rs_memset_s(s8Cmd, 128, 0, 128);
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "killall -9 udhcpc");
            Cmder::system(s8Cmd);
            usleep(100 * 1000);
        }

        if (CHK_BIT(&m_OldNetParam.NetworkMode, DHCPV6) && !CHK_BIT(&m_NewNetParam.NetworkMode, DHCPV6))
        {
#if 1
            memset(s8Cmd, 0, 128);
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/dhcpcd -x", SYS_DHV6_PATH);
            
            Cmder::system(s8Cmd);
#endif
            usleep(100 * 1000);
        }
#else
        if (m_OldNetParam.NetworkMode == PPPOE)
        {
            rs_memset_s(s8Cmd, 128, 0, 128);
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "killall adsl-connect; killall pppd; killall pppoe &");
            Cmder::system(s8Cmd);
            usleep(100 * 1000);
        }
        else if (m_OldNetParam.NetworkMode == WIFI)
        {
#ifdef _SUPPORT_NETWORK_WIFI_
            if (m_pCRsWpaCtrlAdapter)
            {
                m_pCRsWpaCtrlAdapter->StopWpaModule();
            }
            usleep(100 * 1000);
#endif
        }
        else if (m_OldNetParam.NetworkMode == DHCP)
        {
            rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, 128);
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "killall -9 udhcpc");
            Cmder::system(s8Cmd);
            usleep(100 * 1000);
        }
        else if (m_OldNetParam.NetworkMode == DHCPV6)
        {
            rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, 128);
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/dhcpcd -x", SYS_DHV6_PATH);
            Cmder::system(s8Cmd);
            usleep(100 * 1000);
        }
#endif
    }

    if ((CHK_BIT(&m_OldNetParam.NetworkMode, DHCP) != CHK_BIT(&m_NewNetParam.NetworkMode, DHCP)) || (CHK_BIT(&m_OldNetParam.NetworkMode, PPPOE) != CHK_BIT(&m_NewNetParam.NetworkMode, PPPOE)))
    {
        DEBUG("ipv4 statu is changing\n");
        bIpv4Change = RS_TRUE;
    }

    if (CHK_BIT(&m_OldNetParam.NetworkMode, DHCPV6) != CHK_BIT(&m_NewNetParam.NetworkMode, DHCPV6))
    {
        DEBUG("ipv6 statu is changing\n");
        bIpv6Change = RS_TRUE;
    }

    if (CHK_BIT(&m_OldNetParam.NetworkMode, WIFI) != CHK_BIT(&m_NewNetParam.NetworkMode, WIFI))
    {
        DEBUG("WIFI statu is changing\n");
        bWifiChange = RS_TRUE;
    }

     
    InitNetConnection(RS_TRUE, bIpv4Change, bIpv6Change, bWifiChange);
    sleep(1);

    if (CHK_BIT_SHORT(&m_IPChangeFlag, 2))
    { // rtsp port change
        DeInitRtsp();
        sleep(3);
        InitRtsp(RS_FALSE);
    }

    if (CHK_BIT_SHORT(&m_IPChangeFlag, 3))
    { // https prot change
        StopHttps();
        sleep(1);
        StartHttps();
    }

    if (CHK_BIT_SHORT(&m_IPChangeFlag, 4))
    { // http prot change
        StopHttp();
        sleep(1);
        StartHttp();
    }

     
#ifdef _SUPPORT_UPNP_
    if (pIpcJParmManage().getFuncSwitch()->UpnpEnable)
    {
        if (m_NewNetParam.UseUPNP || (m_NewNetParam.u8UPnPAuto != m_OldNetParam.u8UPnPAuto))
        {
            Intf_UPnP::Instance()->startUpnpServer();
        }

        Intf_UPnP::Instance()->startUpnpDiscover();
        // sleep(2);
    }
#endif

    return 0;
}

RS_VOID *MainThread::SetNetParamterThread(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"SetNetParamterThread", 0, 0, 0);
    DEBUG("OK");
    MainThread *pCMainThread = (MainThread *)para;
    sleep(3);

    if (pCMainThread->m_IPChangeFlag != RS_FALSE)
    {
        pCMainThread->SetNetParamter(NULL, NULL);
        pCMainThread->m_IPChangeFlag = RS_FALSE;
    }

    return NULL;
}

RS_S32 MainThread::DelaySetNetParamter(IpcSysJsonPara::NetGeneralParam_t *pOldParam, IpcSysJsonPara::NetGeneralParam_t *pNewParam)
{
    if (0 != memcmp(pNewParam, pOldParam, sizeof(IpcSysJsonPara::NetGeneralParam_t)))
    {
        rs_memcpy_s(&m_OldNetParam, sizeof(IpcSysJsonPara::NetGeneralParam_t), pOldParam, sizeof(IpcSysJsonPara::NetGeneralParam_t));
        rs_memcpy_s(&m_NewNetParam, sizeof(IpcSysJsonPara::NetGeneralParam_t), pNewParam, sizeof(IpcSysJsonPara::NetGeneralParam_t));
    }

    if (pNewParam->WebPort != pOldParam->WebPort)
    {
        StopHttp();
        SET_BIT_SHORT(&m_IPChangeFlag, 4);
    }

    if (0 != memcmp(pNewParam, pOldParam, sizeof(IpcSysJsonPara::NetGeneralParam_t)))
    {
        SET_BIT_SHORT(&m_IPChangeFlag, 1);
    }

    CreateDetachedThread(SetNetParamterThread, this);
    return 0;
}

#ifdef _SUPPORT_NETWORK_WIFI_
RS_VOID *MainThread::setWifimodeThread(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"setWifimodeThread", 0, 0, 0);
    sleep(1);
    DEBUG("OK");
    MainThread *pCMainThread = (MainThread *)para;
    const IpcSysJsonPara::NewWifiParam_t *pstWifiParam = NULL;
    GetStructPtrM(pstWifiParam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
    RS_S8 encryptType[32] = {0};
    if (pstWifiParam->encryptType == 2)
    {
        rs_strcpy_s(encryptType, sizeof(encryptType), "WPA-PSK");
    }
    else if (pstWifiParam->encryptType == 3)
    {
        rs_strcpy_s(encryptType, sizeof(encryptType), "WPA2-PSK");
    }
    else if (pstWifiParam->encryptType == 0)
    {
        rs_strcpy_s(encryptType, sizeof(encryptType), "NONE");
    }
    else
    {

        DEBUG("No support WifiEncryptType :%s", encryptType);
        return NULL;
    }
    if (pCMainThread->m_pCRsWpaCtrlAdapter->Connect(pstWifiParam->ssid, pstWifiParam->pwd, encryptType, RS_FALSE) != RS_FALSE)
    {
        DEBUG("\033[1;33;40m<%s>=(%d)==========================STA WiFi connection OK!!! \033[0m\n", __func__, __LINE__);
        return NULL;
    }
    else
    {
        
        pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
        DEBUG("\033[1;33;40m<%s>=(%d)========================STA WiFi connection failed!!! \033[0m\n", __func__, __LINE__);
        return NULL;
    }
}

RS_S32 MainThread::setAPwifitoSTA(RS_VOID)
{
    DEBUG("Start to set Wifi to STA\n");
    CreateDetachedThread(setWifimodeThread, this);
    return 0;
}
#endif
#if 0
 
RS_VOID *MainThread::CheckNetStateThread(RS_VOID *para)
{
	prctl(PR_SET_NAME, (unsigned long)"CheckNetStateThread", 0,0,0);

	MainThread * pCMainThread = (MainThread *)para;
	sleep(15);

#ifdef _SUPPORT_NETWORK_WIFI_
    const NewWifiParam_t* pstWifiParam = pCMainThread->pIpcJParmManage().GetStructPtr<NewWifiParam_t>(TYPE_NETWORK_WIFI_NEW);
    RS_U8 u8WlanIPAddr[4] = {0};
    RS_U8 u8WlanNetMask[4] = {0};
    RS_U8 u8EthIPAddr[4] = {0};
    RS_U8 u8EthNetMask[4] = {0};
    RS_S8 s8WlanIpStr[32] = {0};
#endif

	while(1)
	{
		pCMainThread->m_NetBreak = pCMainThread->getNetLinkState();
		pCMainThread->m_IpPusable = pCMainThread->checkIPConflict();

#ifdef _SUPPORT_NETWORK_WIFI_
        if(pCMainThread->m_pCRsWpaCtrlAdapter && (pCMainThread->m_pCRsWpaCtrlAdapter->GetWifiInitStatus() == RS_TRUE) && \
            (pstWifiParam->wifiSwitch == 1))
        {
            rs_memset_s(u8WlanIPAddr, 4, 0, 4);
            rs_memset_s(u8WlanNetMask, 4, 0, 4);
            rs_memset_s(u8EthIPAddr, 4, 0, 4);
            rs_memset_s(u8EthNetMask, 4, 0, 4);
            rs_memset_s(s8WlanIpStr, 32, 0, 32);

            GetIpAndNetMask(u8WlanIPAddr, u8WlanNetMask, "wlan0");
            GetIpAndNetMask(u8EthIPAddr, u8EthNetMask, "eth0");

#if 0
            DEBUG("\e[1;31m [ETH] netbreak<%d> \e[0m", pCMainThread->m_NetBreak);
            DEBUG("\e[1;31m [ETH] IpPusable<%d> \e[0m", pCMainThread->m_IpPusable);
            DEBUG("\e[1;33m [ETH] ipaddr<%u.%u.%u.%u>: %#x netmask<%u.%u.%u.%u>: %#x\e[0m", \
                                        u8EthIPAddr[0], u8EthIPAddr[1], u8EthIPAddr[2], u8EthIPAddr[3], \
                                        inet_addr(inet_ntoa(*(struct in_addr *)&u8EthIPAddr)), \
                                        u8EthNetMask[0], u8EthNetMask[1], u8EthNetMask[2], u8EthNetMask[3], \
                                        inet_addr(inet_ntoa(*(struct in_addr *)&u8EthNetMask)));

            DEBUG("\e[1;31m [WLAN] IpPusable<%d> \e[0m", pCMainThread->m_Wlan0IpPusable);
            DEBUG("\e[1;35m [WLAN] ipaddr<%u.%u.%u.%u>: %#x netmask<%u.%u.%u.%u>: %#x\e[0m", \
                                        u8WlanIPAddr[0], u8WlanIPAddr[1], u8WlanIPAddr[2], u8WlanIPAddr[3], \
                                        inet_addr(inet_ntoa(*(struct in_addr *)&u8WlanIPAddr)), \
                                        u8WlanNetMask[0], u8WlanNetMask[1], u8WlanNetMask[2], u8WlanNetMask[3], \
                                        inet_addr(inet_ntoa(*(struct in_addr *)&u8WlanNetMask)));
#endif
            rs_sprintf_s(s8WlanIpStr, sizeof(s8WlanIpStr), "%d.%d.%d.%d", u8WlanIPAddr[0], u8WlanIPAddr[1], u8WlanIPAddr[2], u8WlanIPAddr[3]);
            if(((pCMainThread->m_NetBreak == 1) && \
                (inet_addr(inet_ntoa(*(struct in_addr *)&u8EthNetMask)) && inet_addr(inet_ntoa(*(struct in_addr *)&u8WlanNetMask))) && \
                ip_addr_netcmp(inet_addr(inet_ntoa(*(struct in_addr *)&u8EthIPAddr)), \
                inet_addr(inet_ntoa(*(struct in_addr *)&u8WlanIPAddr)), \
                ((inet_addr(inet_ntoa(*(struct in_addr *)&u8EthNetMask)) < inet_addr(inet_ntoa(*(struct in_addr *)&u8WlanNetMask))) ? \
                inet_addr(inet_ntoa(*(struct in_addr *)&u8EthNetMask)) : inet_addr(inet_ntoa(*(struct in_addr *)&u8WlanNetMask)))))
                /*pCMainThread->checkIPConflict(NULL, "wlan0")*/)
            {
                pCMainThread->m_Wlan0IpPusable = 1;

#if 0
				//#ifdef _SUPPORT_NETWORK_WIFI_
				do
				{
					RS_U8 wlanGateWay[4] = {0};
					RS_S8 wlanGateWayStr[32] = {0};
					if(-1 != GetGateWayFromFile(wlanGateWay, "wlan0"))
					{
						rs_sprintf_s(wlanGateWayStr, "%u.%u.%u.%u", wlanGateWay[0], wlanGateWay[1], wlanGateWay[2], wlanGateWay[3]);
						DEBUG("WIFI_gateway[%s]", wlanGateWayStr);
					}

					RS_U8 eth0GateWay[4] = {0};
					RS_S8 eth0GateWayStr[32] = {0};
					if(-1 != GetGateWayFromFile(eth0GateWay, "eth0"))
					{
						rs_sprintf_s(eth0GateWayStr, "%u.%u.%u.%u", eth0GateWay[0], eth0GateWay[1], eth0GateWay[2], eth0GateWay[3]);
						DEBUG("eth0_gateway[%s]", eth0GateWayStr);
					}

					if((eth0GateWayStr == 0) || (wlanGateWayStr == 0))
							break;
					
					if(strcmp(eth0GateWayStr, wlanGateWayStr) == 0)
					{
						pCMainThread->m_pCRsWpaCtrlAdapter->StopWpaModule();
					}
				}while(0);
#endif
			}
            else
            {
                pCMainThread->m_Wlan0IpPusable = 0;
            }
        }
        else
        {
            pCMainThread->m_Wlan0IpPusable = 0;
        }

        if(pCMainThread->m_pCRsWpaCtrlAdapter && ((pCMainThread->m_NetBreak == 0)/* || (pCMainThread->m_IpPusable == 1)*/) && \
            ((pstWifiParam->wifiSwitch == 0) || (pCMainThread->m_stRemoteWifiStatus.RetVal == 0) || (pCMainThread->m_Wlan0IpPusable == 1)))
        {
        	CObjectLock objLock(&pCMainThread->m_pCRsWpaCtrlAdapter->m_cLightStatustLock);
        	SET_BIT(&pCMainThread->m_pCRsWpaCtrlAdapter->m_u8NetLightWorkStatus[0], NLWS_WLAN_ERROR);
        }
        else if(pCMainThread->m_pCRsWpaCtrlAdapter)
        {
            CObjectLock objLock(&pCMainThread->m_pCRsWpaCtrlAdapter->m_cLightStatustLock);
            CLR_BIT(&pCMainThread->m_pCRsWpaCtrlAdapter->m_u8NetLightWorkStatus[0], NLWS_WLAN_ERROR);
        }
#endif
		sleep(3);
	}

	return NULL;
}
#endif
#if 0
RS_BOOL MainThread::InitCheckNet()
{
	if (CreateDetachedThread(CheckNetStateThread, this) < 0)
	{
		DEBUG("create check net state thread failed");
		return RS_FALSE;
	}
	return RS_TRUE;
}
#endif
#ifdef _SUPPORT_NETWORK_P2PPUSH_
RS_S32 MainThread::GetP2pType(IpcSysJsonPara::P2PParam_t *pParam)
{
    if (!pParam)
    {
        return m_P2pType;
    }

     
    RS_BOOL isanum = RS_TRUE;
    for (RS_U32 i = 0; i < strlen(pParam->Uid); i++)
    {
        if (!(isalnum(pParam->Uid[i])))
        {
            isanum = RS_FALSE;
            break;
        }
    }

    if (strncmp(pParam->Uid, "CHA", strlen("CHA")) == 0)
    {
        m_P2pType = P2P_T2U;
    }
    else if (strncmp(pParam->Uid, "ai", strlen("ai")) == 0)
    {
        m_P2pType = P2P_LANG_TAO;
    }
    else if ((strncmp(pParam->Uid, "RSV", strlen("RSV")) == 0 ||
              strncmp(pParam->Uid, "SAT", strlen("SAT")) == 0 ||
              strncmp(pParam->Uid, "RDS", strlen("RDS")) == 0) &&
             isanum && (strlen(pParam->Uid) == 17 || strlen(pParam->Uid) == 16))
    {
        m_P2pType = P2P_SECUREYE_T2U;
    }
    else if (strncmp(pParam->Uid, "RST", strlen("RST")) == 0)
    {
        m_P2pType = P2P_RST_TUTK;
    }
    else if (strncmp(pParam->Uid, "CHA", strlen("CHA")) != 0 && strncmp(pParam->Uid, "ai", strlen("ai")) != 0 &&
             strncmp(pParam->Uid, "RSV", strlen("RSV")) != 0 && strlen(pParam->Uid) >= 3 && isanum)
    {
        m_P2pType = P2P_TUTK;
    }
    else if (strlen(pParam->Uid) >= 3)
    {
        m_P2pType = P2P_TUTK;
    }
    else
    {
        m_P2pType = P2P_INVALID;
    }

    return (RS_S32)m_P2pType;
}

RS_S32 MainThread::GetP2PConnectState()
{
    RS_S8 host[128] = {0};
    RS_S8 port[8] = {0};
    RS_S32 nsec = 5;  
    RS_S32 sockfd = -1;
    RS_S32 n;
    struct addrinfo hints, *res, *ressave = NULL;
    RS_S32 flags = 0, error;
    socklen_t len;
    fd_set rset, wset;
    struct timeval tval;

    rs_memset_s(&hints, sizeof(struct addrinfo), 0, sizeof(struct addrinfo));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (P2P_T2U == m_P2pType)
    {
        std::string T2Udomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_HZ_VV_P2P_DOAMIN);
        rs_sprintf_s(host, sizeof(host), T2Udomain.c_str());

        rs_sprintf_s(port, sizeof(port), "8000");
    }
    else if (P2P_SECUREYE_T2U == m_P2pType)
    {
        const IpcSysJsonPara::P2PParam_t *pstP2pParam = NULL;
        GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
        if (strncmp(pstP2pParam->Uid, "SAT", strlen("SAT")) == 0)
        {
            rs_sprintf_s(host, sizeof(host), "sap2p.goview8.co");
        }
        else if (strncmp(pstP2pParam->Uid, "RDS", strlen("RDS")) == 0)
        {
            rs_sprintf_s(host, sizeof(host), "cloud.antinco.vn");
        }
        else
        {
            std::string strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_SELF_VV_P2P_DOAMIN);
            rs_sprintf_s(host, sizeof(host), strdomain.c_str());
        }
        rs_sprintf_s(port, sizeof(port), "8000");
    }
    else
    {
        DEBUG("---GetP2PConnectState not T2U!-------\n");
        return -1;
    }

    if ((n = getaddrinfo(host, port, &hints, &res)) != 0)
    {
        DEBUG("getaddrinfo error %s, %s: %s\n", host, port, gai_strerror(n));
        return -1;
    }

    ressave = res;
    do
    {
        sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (sockfd < 0)
            continue;

        flags = fcntl(sockfd, F_GETFL, 0);
        fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);

        if ((n = connect(sockfd, res->ai_addr, res->ai_addrlen)) < 0)
        {
            if (errno != EINPROGRESS)
            {
                DEBUG("Connect error: %s, %s, %s\n", host, port, strerror(errno));
                close(sockfd);
                sockfd = -1;
                goto done;
            }
        }

        if (n == 0)
            goto done; /* connect completed immediately */

        FD_ZERO(&rset);
        FD_SET(sockfd, &rset);
        wset = rset;
        tval.tv_sec = nsec;
        tval.tv_usec = 0;

        if ((n = select(sockfd + 1, &rset, &wset, NULL, nsec ? &tval : NULL)) == 0)
        {
             
            close(sockfd);
            continue;
        }
        else if (n > 0)
        {
            if (FD_ISSET(sockfd, &rset) || FD_ISSET(sockfd, &wset))
            {
                len = sizeof(error);
                if (getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &error, &len) < 0)
                {
                    close(sockfd);
                    sockfd = -1;
                    goto done;
                }
                DEBUG("Select error: %s, %s, %d\n", host, port, error);
                if (error && error != 111)  
                {
                    DEBUG("Select error: %s, %s, %s\n", host, port, strerror(error));
                    close(sockfd);
                    sockfd = -1;
                    goto done;
                }
            }

            break;
        }
        else
        {
            close(sockfd);
            sockfd = -1;
            goto done;
        }
        close(sockfd); /* ignore this one */
    } while ((res = res->ai_next) != NULL);

done:
    if (res == NULL)
    {
        DEBUG("Connect error: %s, %s, %s\n", host, port, strerror(errno));
        sockfd = -1;
    }

    fcntl(sockfd, F_SETFL, flags);
    freeaddrinfo(ressave);

    DEBUG("sockfd is --------------- %d\n", sockfd);
    return sockfd;
}

RS_VOID *MainThread::GetP2PStateThread(RS_VOID *pPara)
{
    prctl(PR_SET_NAME, (unsigned long)"GetP2PStateThread", 0, 0, 0);

    MainThread *pCMainThread = (MainThread *)pPara;

    RS_S8 cmd[128] = {0};
    const IpcSysJsonPara::P2PParam_t *pstP2pParam = NULL;
    GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
    const IpcSysJsonPara::SysGeneralParam_t *pstSysGeneralParam = NULL;
    GetStructPtrM(pstSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);

    /*   while         P2P         ，          ，        ，
     P2P             ，     */
    if (pstSysGeneralParam->P2PSwitch == 1 || pstSysGeneralParam->P2PSwitch == 0)
    {
        if (strlen(pstP2pParam->Uid) != 0)
        {
            if (P2P_T2U == pCMainThread->m_P2pType)
            {
                pCMainThread->m_P2PState = RS_TRUE;
#if defined(_SDK_SC335X_16M_)
                Cmder::system("cd /plugs/335_file;killall T2uSvr");
#else
                Cmder::system("cd /mnt;killall T2uSvr");
#endif
                sleep(2);

                std::string T2Udomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_HZ_VV_P2P_DOAMIN);
#if defined(_SDK_SC335X_16M_)
                rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, T2Udomain.c_str());
#elif defined(__PLATFORM_NT9856X__)
                Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                ChangeT2UP2PConfFile(pstP2pParam, T2Udomain.c_str(), 8000);
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, T2Udomain.c_str());
#endif

                Cmder::system(cmd);
                DEBUG("----------start T2uSvr\n");
            }
            else if (P2P_SECUREYE_T2U == pCMainThread->m_P2pType)
            {
                pCMainThread->m_P2PState = RS_TRUE;
#if defined(_SDK_SC335X_16M_)
                Cmder::system("cd /plugs/335_file;killall T2uSvr");
#else
                Cmder::system("cd /mnt;killall T2uSvr");
#endif
                sleep(2);
                if (strncmp(pstP2pParam->Uid, "SAT", strlen("SAT")) == 0)
                {
#if defined(_SDK_SC335X_16M_)
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./T2uSvr_dog.sh %s sap2p.goview8.co 8000 &", pstP2pParam->Uid);
#elif defined(__PLATFORM_NT9856X__)
                    Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                    ChangeT2UP2PConfFile(pstP2pParam, "sap2p.goview8.co", 8000);
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh %s sap2p.goview8.co 8000 &", pstP2pParam->Uid);
#endif
                }
                else if (strncmp(pstP2pParam->Uid, "RDS", strlen("RDS")) == 0)
                {
#if defined(_SDK_SC335X_16M_)
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./T2uSvr_dog.sh %s cloud.antinco.vn 8000 &", pstP2pParam->Uid);
#elif defined(__PLATFORM_NT9856X__)
                    Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                    ChangeT2UP2PConfFile(pstP2pParam, "cloud.antinco.vn", 8000);
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh %s cloud.antinco.vn 8000 &", pstP2pParam->Uid);
#endif
                }
                else
                {
                    std::string strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_SELF_VV_P2P_DOAMIN);
#if defined(_SDK_SC335X_16M_)
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, strdomain.c_str());
#elif defined(__PLATFORM_NT9856X__)
                    Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                    ChangeT2UP2PConfFile(pstP2pParam, strdomain.c_str(), 8000);
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, strdomain.c_str());
#endif
                }
                Cmder::system(cmd);
                DEBUG("----------start goview8 T2uSvr\n");
            }
        }
        else
        {
            DEBUG("P2P ID is NULL");
            return NULL;
        }
    }

    return NULL;
}

#ifdef USE_IOSERVICE_POOL
void MainThread::P2PReloadThreadEntry()
{
    const IpcSysJsonPara::P2PParam_t *pstP2pParam = NULL;
    GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
    const IpcSysJsonPara::SysGeneralParam_t *pstSysGeneralParam = NULL;
    GetStructPtrM(pstSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
    ReadOnlyparam_t stReadOnlyparam = {0};
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
    static int timecnt = 0;
    char aMsg[128] = {0};
#ifdef USEING_SYSTEMSERVER
    int SendRet = -1;
#endif

    if (timecnt <= 24 * 60 * 6)
    {
        timecnt++;
        return;
    }
    timecnt = 0;
    if (pstSysGeneralParam->P2PSwitch == 1 || pstSysGeneralParam->P2PSwitch == 0)
    {
        if (P2P_TUTK == m_P2pType)
        {
#if defined(_SDK_SC335X_16M_)
            Cmder::system("cd /plugs/335_file;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#else
            Cmder::system("cd /mnt;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#endif
        }
        else if (P2P_RST_TUTK == m_P2pType)
        {
            RS_S8 cmd[128] = {0};
#if defined(_SDK_SC335X_16M_)
            rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#else
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#endif
            Cmder::system(cmd);
        }
        else if (P2P_T2U == m_P2pType || P2P_SECUREYE_T2U == m_P2pType)
        {
#if defined(_SDK_SC335X_16M_)
            Cmder::system("cd /plugs/335_file;killall -9 T2uSvr_dog.sh;killall -9 T2uSvr");
#else
            Cmder::system("cd /mnt;killall -9 T2uSvr_dog.sh;killall -9 T2uSvr");
#endif
        }
        sleep(1);
#if defined(__PLATFORM_MTK_SSC327DE__)
#ifdef _SUPPORT_RSP2P_
        if (IsRsP2pVaild())
        {
            RS_S8 cmd[128] = {0};
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;killall -9 Agent");
            Cmder::system(cmd);
            if (IsRsP2pVaild())
            {
#ifdef _SUPPORT_NETWORK_P2PPUSH_
#if defined(__PLATFORM_MTK_SSC327DE__)
                // destroyP2p();
#endif
#endif
                app_agent::app_agent_server_start();
#ifndef _SUPPORT_RSP2P_PROCESS_MODE_
                Cmder::system("cd /mnt; ./Agent &");
#endif
            }
        }
        else
#endif
#endif
        {
            if (P2P_T2U == m_P2pType || P2P_SECUREYE_T2U == m_P2pType)
            {
                DEBUG("P2P_T2U [%s]\n", pstP2pParam->Uid);
                if (P2P_T2U == m_P2pType)
                {
                    std::string T2Udomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_HZ_VV_P2P_DOAMIN);
#if defined(_SDK_SC335X_16M_)
                    rs_sprintf_s(aMsg, sizeof(aMsg), "/plugs/335_file/T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, T2Udomain.c_str());
#elif defined(__PLATFORM_NT9856X__)
                    Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                    ChangeT2UP2PConfFile(pstP2pParam, T2Udomain.c_str(), 8000);
                    rs_sprintf_s(aMsg, sizeof(aMsg), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                    rs_sprintf_s(aMsg, sizeof(aMsg), "/mnt/T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, T2Udomain.c_str());
#endif
                }
                else if (P2P_SECUREYE_T2U == m_P2pType)
                {
                    if (strncmp(pstP2pParam->Uid, "SAT", strlen("SAT")) == 0)
                    {
#if defined(_SDK_SC335X_16M_)
                        rs_sprintf_s(aMsg, sizeof(aMsg), "cd /plugs/335_file;./T2uSvr_dog.sh %s sap2p.goview8.co 8000 &", pstP2pParam->Uid);
#elif defined(__PLATFORM_NT9856X__)
                        Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                        ChangeT2UP2PConfFile(pstP2pParam, "sap2p.goview8.co", 8000);
                        rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                        rs_sprintf_s(aMsg, sizeof(aMsg), "/mnt/T2uSvr_dog.sh %s sap2p.goview8.co 8000 &", pstP2pParam->Uid);
#endif
                    }
                    else if (strncmp(pstP2pParam->Uid, "RDS", strlen("RDS")) == 0)
                    {
#if defined(_SDK_SC335X_16M_)
                        rs_sprintf_s(aMsg, sizeof(aMsg), "/plugs/335_file/T2uSvr_dog.sh %s cloud.antinco.vn 8000 &", pstP2pParam->Uid);
                        rs_sprintf_s(aMsg, sizeof(aMsg), "cd /plugs/335_file;./T2uSvr_dog.sh %s sap2p.goview8.co 8000 &", pstP2pParam->Uid);
#elif defined(__PLATFORM_NT9856X__)
                        Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                        ChangeT2UP2PConfFile(pstP2pParam, "cloud.antinco.vn", 8000);
                        rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                        rs_sprintf_s(aMsg, sizeof(aMsg), "/mnt/T2uSvr_dog.sh %s cloud.antinco.vn 8000 &", pstP2pParam->Uid);
#endif
                    }
                    else
                    {
                        std::string strDomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_SELF_VV_P2P_DOAMIN);
#if defined(_SDK_SC335X_16M_)
                        rs_sprintf_s(aMsg, sizeof(aMsg), "/plugs/335_file/T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, strDomain.c_str());
#elif defined(__PLATFORM_NT9856X__)
                        Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                        ChangeT2UP2PConfFile(pstP2pParam, strDomain.c_str(), 8000);
                        rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                        rs_sprintf_s(aMsg, sizeof(aMsg), "/mnt/T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, strDomain.c_str());
#endif
                    }
                }
                Cmder::system(aMsg);
            }
            else if (P2P_TUTK == m_P2pType)
            {
                DEBUG("P2P_TUTK [%s]\n", pstP2pParam->Uid);
#if defined(_SDK_SC335X_16M_)
                rs_sprintf_s(aMsg, sizeof(aMsg), "/plugs/335_file/P2PTunnelServer_dog.sh  %s &", pstP2pParam->Uid);
#else
                rs_sprintf_s(aMsg, sizeof(aMsg), "/mnt/P2PTunnelServer_dog.sh  %s &", pstP2pParam->Uid);
#endif
                Cmder::system(aMsg);
            }
            else if (P2P_RST_TUTK == m_P2pType)
            {
                RS_S8 cmd[128] = {0};
#if defined(_SDK_SC335X_16M_)
                rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./P2PTunnelServer_dog.sh %s &", pstP2pParam->Uid + 3);
#else
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./P2PTunnelServer_dog.sh %s &", pstP2pParam->Uid + 3);
#endif
                Cmder::system(cmd);
            }
        }
    }
}

void MainThread::StartTimer_P2pReload()
{
    boost::asio::steady_timer &m_HandleTimer = hl_manage::instance().m_HandleTimer;
    m_HandleTimer.expires_after(boost::asio::chrono::seconds(10));
    m_HandleTimer.async_wait(std::bind(&MainThread::OnTimer_P2pReload, this));
}

void MainThread::OnTimer_P2pReload()
{
    P2PReloadThreadEntry();
    StartTimer_P2pReload();
}
#else
RS_VOID *MainThread::P2PReloadThreadEntry(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"P2PReloadThreadEntry", 0, 0, 0);

    MainThread *pCMainThread = (MainThread *)para;
    int timecnt = 0;
    char aMsg[128] = {0};
#ifdef USEING_SYSTEMSERVER
    int SendRet = -1;
#endif
    while (1)
    {
        while (timecnt <= 24 * 60 * 6)
        {
            sleep(10);
            timecnt++;
        }

        timecnt = 0;

        const IpcSysJsonPara::P2PParam_t *pstP2pParam = NULL;
        GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
        const IpcSysJsonPara::SysGeneralParam_t *pstSysGeneralParam = NULL;
        GetStructPtrM(pstSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
        ReadOnlyparam_t stReadOnlyparam = {0};
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);

        if (pstSysGeneralParam->P2PSwitch == 1 || pstSysGeneralParam->P2PSwitch == 0)
        {
            if (P2P_TUTK == pCMainThread->m_P2pType)
            {
#if defined(_SDK_SC335X_16M_)
                Cmder::system("cd /plugs/335_file;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#else
                Cmder::system("cd /mnt;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#endif
            }
            else if (P2P_RST_TUTK == pCMainThread->m_P2pType)
            {
                RS_S8 cmd[128] = {0};
#if defined(_SDK_SC335X_16M_)
                rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#else
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;killall -9 P2PTunnelServer_dog.sh;killall -9 P2PTunnelServer");
#endif
                Cmder::system(cmd);
            }
            else if (P2P_T2U == pCMainThread->m_P2pType || P2P_SECUREYE_T2U == pCMainThread->m_P2pType)
            {
#if defined(_SDK_SC335X_16M_)
                Cmder::system("cd /plugs/335_file;killall -9 T2uSvr_dog.sh;killall -9 T2uSvr");
#else
                Cmder::system("cd /mnt;killall -9 T2uSvr_dog.sh;killall -9 T2uSvr");
#endif
            }
            sleep(1);
#if defined(__PLATFORM_MTK_SSC327DE__)
#ifdef _SUPPORT_RSP2P_
            if (IsRsP2pVaild())
            {
                RS_S8 cmd[128] = {0};
                rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;killall -9 Agent");
                Cmder::system(cmd);
                if (IsRsP2pVaild())
                {
                    app_agent::app_agent_server_start();
#ifndef _SUPPORT_RSP2P_PROCESS_MODE_
                    Cmder::system("cd /mnt; ./Agent &");
#endif
                }
            }
            else
#endif
#endif
            {
                if (P2P_T2U == pCMainThread->m_P2pType || P2P_SECUREYE_T2U == pCMainThread->m_P2pType)
                {
                    DEBUG("P2P_T2U [%s]\n", pstP2pParam->Uid);
                    if (P2P_T2U == pCMainThread->m_P2pType)
                    {
                        std::string T2Udomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_HZ_VV_P2P_DOAMIN);
#if defined(_SDK_SC335X_16M_)
                        rs_sprintf_s(aMsg, sizeof(aMsg), "/plugs/335_file/T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, T2Udomain.c_str());
#elif defined(__PLATFORM_NT9856X__)
                        Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                        ChangeT2UP2PConfFile(pstP2pParam, T2Udomain.c_str(), 8000);
                        rs_sprintf_s(aMsg, sizeof(aMsg), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                        rs_sprintf_s(aMsg, sizeof(aMsg), "/mnt/T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, T2Udomain.c_str());
#endif
                    }
                    else if (P2P_SECUREYE_T2U == pCMainThread->m_P2pType)
                    {
                        std::string SEt2Udomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_SELF_VV_P2P_DOAMIN);
                        if (strncmp(pstP2pParam->Uid, "SAT", strlen("SAT")) == 0)
                        {
#if defined(_SDK_SC335X_16M_)
                            rs_sprintf_s(aMsg, sizeof(aMsg), "/plugs/335_file/T2uSvr_dog.sh %s sap2p.goview8.co 8000 &", pstP2pParam->Uid);
#elif defined(__PLATFORM_NT9856X__)
                            Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                            ChangeT2UP2PConfFile(pstP2pParam, "sap2p.goview8.co", 8000);
                            rs_sprintf_s(aMsg, sizeof(aMsg), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                            rs_sprintf_s(aMsg, sizeof(aMsg), "/mnt/T2uSvr_dog.sh %s sap2p.goview8.co 8000 &", pstP2pParam->Uid);
#endif
                        }
                        else if (strncmp(pstP2pParam->Uid, "RDS", strlen("RDS")) == 0)
                        {
#if defined(_SDK_SC335X_16M_)
                            rs_sprintf_s(aMsg, sizeof(aMsg), "/plugs/335_file/T2uSvr_dog.sh %s cloud.antinco.vn 8000 &", pstP2pParam->Uid);
#elif defined(__PLATFORM_NT9856X__)
                            Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                            ChangeT2UP2PConfFile(pstP2pParam, "cloud.antinco.vn", 8000);
                            rs_sprintf_s(aMsg, sizeof(aMsg), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                            rs_sprintf_s(aMsg, sizeof(aMsg), "/mnt/T2uSvr_dog.sh %s cloud.antinco.vn 8000 &", pstP2pParam->Uid);
#endif
                        }
                        else
                        {
#if defined(_SDK_SC335X_16M_)
                            rs_sprintf_s(aMsg, sizeof(aMsg), "/plugs/335_file/T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, SEt2Udomain.c_str());
#elif defined(__PLATFORM_NT9856X__)
                            Cmder::system("cp /mnt/T2uSvr.conf /tmp/T2uSvr.conf");
                            ChangeT2UP2PConfFile(pstP2pParam, SEt2Udomain.c_str(), 8000);
                            rs_sprintf_s(aMsg, sizeof(aMsg), "cd /mnt;./T2uSvr_dog.sh -c /tmp/T2uSvr.conf &");
#else
                            rs_sprintf_s(aMsg, sizeof(aMsg), "/mnt/T2uSvr_dog.sh %s %s 8000 &", pstP2pParam->Uid, SEt2Udomain.c_str());
#endif
                        }
                    }
                    Cmder::system(aMsg);
                }
                else if (P2P_TUTK == pCMainThread->m_P2pType)
                {
                    DEBUG("P2P_TUTK [%s]\n", pstP2pParam->Uid);
#if defined(_SDK_SC335X_16M_)
                    rs_sprintf_s(aMsg, sizeof(aMsg), "/plugs/335_file/P2PTunnelServer_dog.sh  %s &", pstP2pParam->Uid);
#else
                    rs_sprintf_s(aMsg, sizeof(aMsg), "/mnt/P2PTunnelServer_dog.sh  %s &", pstP2pParam->Uid);
#endif
                    Cmder::system(aMsg);
                }
                else if (P2P_RST_TUTK == pCMainThread->m_P2pType)
                {
                    RS_S8 cmd[128] = {0};
#if defined(_SDK_SC335X_16M_)
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./P2PTunnelServer_dog.sh %s &", pstP2pParam->Uid + 3);
#else
                    rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./P2PTunnelServer_dog.sh %s &", pstP2pParam->Uid + 3);
#endif
                    Cmder::system(cmd);
                }
            }
        }
    }
    return NULL;
}
#endif // USE_IOSERVICE_POOL
#endif //_SUPPORT_NETWORK_P2PPUSH_

RS_S32 MainThread::InitTelnetSwitch()
{
    const IpcSysJsonPara::KeyParam_t *pKeyParam = NULL;
    GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
    if (!(pKeyParam->KeyParamSwitch & (1 << SWITCH_BIT0_E)))
    {
        DEBUG("******kill telnetd******");
        Cmder::system("killall -9 telnetd");
    }
    return 0;
}

void hl_manage::CertificateChangeCb(const hl::certificate::certificate_info &certificate_info)
{
    char id[8] = {0};
    sleep(1);
    for (int i = 0; i < MAX_USER_NUM - 1; i++)
    {
        rs_snprintf_s(id, sizeof(id), sizeof(id) - 1, "%d", i);
        std::string suid = id;

        LoginUserInfo::instance().GoAwayHttpsUser(suid, "ssl_error");
    }
}

namespace hl
{
    namespace http_server_custom
    {
        namespace hls
        {

            void notify(unsigned int channel, unsigned int stream_type, bool is_open)
            {
                return;
            }
        }
    }
}

RS_BOOL MainThread::InitHttpServer()
{
    bool t_http_switch = false;
    bool t_https_switch = true;
    const IpcSysJsonPara::NetGeneralParam_t *pstNetGenParam = NULL;
    GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    const IpcSysJsonPara::HttpsParam_t *pstHttpsParam = NULL;
    GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);

#ifdef _SUPPORT_HLS_STREAM_
    rs_projection_screen::register_projection_screen_service(false, 1, false);
#endif
    private_protocol::server().start(t_http_switch, pstNetGenParam->WebPort,
                                     t_https_switch, pstHttpsParam->HttpsPort);

    std::set<std::string> &WLapiSet = hl::http::server::__detail::whitelist();
    WLapiSet.insert(white_list::getNormalWhitelistApi(white_list::WL_FILE_SERVICE_E));
    WLapiSet.insert(white_list::getNormalWhitelistApi(white_list::WL_WEB_LOGIN_E));
    WLapiSet.insert(white_list::getNormalWhitelistApi(white_list::WL_WEB_TOKEN_COOKIE_E));

#ifdef _SDK_NT98566_F16M_
    web::register_file_service(false, "/", "/mnt/plugs/www");
#else
    web::register_file_service(false, "/", "/plugs");
#endif

#ifdef _SUPPORT_NOPLUGIN_
    rs_fmp4::register_fmp4_service(false);
    download::register_download_mp4_service(false);
    rs_dash::register_playback_service(false);
    rs_dash::register_playback_video_service(false);
    rs_dash::register_playback_audio_service(false);
#endif

    RS_S8 s8Cmd[128] = {0};
#if defined(_SDK_SC335X_16M_)
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "ln -s /plugs/335_file/setting/cacert.pem /tmp/cacert.pem");
#else
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "ln -s /mnt/setting/cacert.pem /tmp/cacert.pem");
#endif
    Cmder::system(s8Cmd);

#ifdef _SUPPORT_DEV_AUTOTEST_
    autotest_http::AutoTestNetssion::Instance()->initApi();
#endif
#ifdef _SUPPORT_RSHTTPAPI_
    mini_http::initApi();
#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
    if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
    {
        AINetSession::InitApi();
    }
#endif
#endif
    if (pIpcJParmManage().getFuncSwitch()->SupportHttpMjpeg)
    {
#ifndef __PLATFORM_MTK_SSC335X__
        hl::register_mjpeg_screen_service(RS_FALSE, 5);
#endif
    }
    InitHttp();

    hl::certificate::manager::registering("go_away_user", HL_STRAND_BIND(&hl_manage::CertificateChangeCb, &hl_manage::instance(), std::placeholders::_1));
#if defined(_SDK_SC335X_16M_)
    /*
 
     *
 
     */
    web::set_surveillanceplugin("/SurveillancePluginV2.exe", "https://softwareupgrade.afbbs.cn/plugin/normal/1.0.0.73/SurveillancePluginV2.exe");
#endif
    return RS_TRUE;
}

#ifdef _SUPPORT_HKPROTOCOL_
static RS_S32 RSHKADAPTER_CALL RSHKAdapterCallbackFun(MSG_INFO *info, RS_VOID *_user_param)
{
    return callback_wrapper(info);
}

RS_BOOL MainThread::InitHkProtocol()
{
    DEBUG("OK");
    const IpcSysJsonPara::NetGeneralParam_t *pstNetGenParam = NULL;
    GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    RSHKAdapterInit();
    m_hkTcpServer = RSHKAdapterCreateServer(TCP_SERVER, pstNetGenParam->MobilePort);
    m_hkUdpServer = RSHKAdapterCreateServer(UDP_SERVER, 37020);

    RSHKAdapterResigerCallback(m_hkTcpServer, RSHKAdapterCallbackFun, NULL);
    RSHKAdapterResigerCallback(m_hkUdpServer, RSHKAdapterCallbackFun, NULL);

    RSHKAdapterStartServer(m_hkTcpServer);
    RSHKAdapterStartServer(m_hkUdpServer);
    return RS_TRUE;
}

RS_BOOL MainThread::StopHkProtocol()
{
    RSHKAdapterStopServer(m_hkTcpServer);
    RSHKAdapterStopServer(m_hkUdpServer);

    RSHKAdapterDestroyServer(&m_hkTcpServer);
    RSHKAdapterDestroyServer(&m_hkUdpServer);

    RSHKAdapterUnInit();
    return RS_TRUE;
}

RS_VOID *MainThread::HkNetDetectThread(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"HkNetDetectThread", 0, 0, 0);
    MainThread *pMainThread = MainThread::Instance();
    while (1)
    {
        if (pMainThread->m_HkNetParaState == RS_TRUE)
        {
            mSleep(100);
            pMainThread->StopHkProtocol();
            mSleep(100);
            pMainThread->InitHkProtocol();
            break;
        }
        sleep(2);
    }
    return NULL;
}

RS_BOOL MainThread::InitHkNetDetect()
{
    if (CreateDetachedThread(HkNetDetectThread, NULL) < 0)
    {
        DEBUG("create HkNetDetectThread failed");
        return RS_FALSE;
    }
    DEBUG("create HkNetDetectThread success");
    return RS_TRUE;
}
#endif

// #ifndef _SDK_FLASH_8M_
#if !defined(_SDK_FLASH_8M_) && !defined(__PLATFORM_MTK_SSC335X__)
RS_BOOL MainThread::InitIpFilter()
{
    RS_S8 s8Cmd[128] = {0};

    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s", "mkdir /tmp/xtables/");
    Cmder::system(s8Cmd);

    const IpcSysJsonPara::NewIPFilterParam_t *pstIPFilterParam = NULL;
    GetStructPtrM(pstIPFilterParam, IpcSysJsonPara::NewIPFilterParam_t, IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW);
    NewIPFilterSet(pstIPFilterParam);

    DEBUG("init ipfilter sucess");
    return RS_TRUE;
}

#ifdef SUPPORT_BANDWIDTH_LIMITATION
static inline RS_VOID BandwidthLimitConfig(RS_S32 m)
{
    RS_S8 s8Cmd[128] = {0};
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "/mnt/iptables -A OUTPUT -m limit --limit %d/s --limit-burst %d -j ACCEPT -w ", 10 * m, 10 * m);
    Cmder::system(s8Cmd);
    Cmder::system("/mnt/iptables -P OUTPUT DROP -w ");
}
#endif

#if !defined(__PLATFORM_MTK_SSC335X__)
RS_S32 MainThread::NewIPFilterSet(const IpcSysJsonPara::NewIPFilterParam_t *pIPFilterParam)
{
    RS_S8 s8Cmd[128] = {0};
    bool whitelist_rule_set = false;
    DEBUG("OK");
    Cmder::system("/mnt/iptables -P INPUT ACCEPT -w ");          
    Cmder::system("/mnt/iptables -F -w ");                       
    Cmder::system("/mnt/iptables -X -w ");                       
    Cmder::system("/mnt/iptables -Z -w ");                       
    Cmder::system("/mnt/iptables -A INPUT -i lo -j ACCEPT -w "); 
#ifdef SUPPORT_BANDWIDTH_LIMITATION
    BandwidthLimitConfig(40); 
#else
    Cmder::system("/mnt/iptables -P OUTPUT ACCEPT -w "); 
#endif
    Cmder::system("/mnt/iptables -P FORWARD DROP -w "); 

    if (pIPFilterParam->EnableIPFilter)
    {
        switch (pIPFilterParam->ChooseIPFilter)
        {
        case 0:
        {
            for (RS_U32 i = 0; i < pIPFilterParam->WhitelistCount; i++)
            {
                if (pIPFilterParam->Whitelist[i].IPType == Ipv4Address)
                {
                    const IpcSysJsonPara::NewFilterIPAddress_t &addr = pIPFilterParam->Whitelist[i];
                    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "/mnt/iptables -A INPUT -m iprange --src-range %d.%d.%d.%d-%d.%d.%d.%d -j ACCEPT",
                                 addr.StartIPAddress[0], addr.StartIPAddress[1], addr.StartIPAddress[2], addr.StartIPAddress[3],
                                 addr.EndIPAddress[0], addr.EndIPAddress[1], addr.EndIPAddress[2], addr.EndIPAddress[3]);
                    Cmder::system(s8Cmd);

                    whitelist_rule_set = true;
                    DEBUG("-------add ip: %d.%d.%d.%d-%d.%d.%d.%d to Whitelist---ok",
                          addr.StartIPAddress[0], addr.StartIPAddress[1], addr.StartIPAddress[2], addr.StartIPAddress[3],
                          addr.EndIPAddress[0], addr.EndIPAddress[1], addr.EndIPAddress[2], addr.EndIPAddress[3]);
                }
            }

            if (true == whitelist_rule_set)
            {
                Cmder::system("/mnt/iptables -P INPUT DROP -w "); 
            }
        }
        break;
        case 1:
        {
            for (RS_U32 i = 0; i < pIPFilterParam->BlacklistCount; i++)
            {
                if (pIPFilterParam->Blacklist[i].IPType == Ipv4Address)
                {
                    const IpcSysJsonPara::NewFilterIPAddress_t &addr = pIPFilterParam->Blacklist[i];
                    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "/mnt/iptables -A INPUT -m iprange --src-range %d.%d.%d.%d-%d.%d.%d.%d -j DROP",
                                 addr.StartIPAddress[0], addr.StartIPAddress[1], addr.StartIPAddress[2], addr.StartIPAddress[3],
                                 addr.EndIPAddress[0], addr.EndIPAddress[1], addr.EndIPAddress[2], addr.EndIPAddress[3]);
                    Cmder::system(s8Cmd);

                    DEBUG("-------add ip: %d.%d.%d.%d-%d.%d.%d.%d to Blacklist----ok",
                          addr.StartIPAddress[0], addr.StartIPAddress[1], addr.StartIPAddress[2], addr.StartIPAddress[3],
                          addr.EndIPAddress[0], addr.EndIPAddress[1], addr.EndIPAddress[2], addr.EndIPAddress[3]);
                }
            }
        }
        break;
        default:
        {
            Cmder::system("/mnt/iptables -P INPUT ACCEPT -w ");
        }
        break;
        }
    }

    return 0;
}
#endif
#endif

#ifdef _SUPPORT_IPEYE_
static RS_VOID *CloudIdDetectThread(RS_VOID *para)
{

    prctl(PR_SET_NAME, (unsigned long)"CloudIdDetectThread", 0, 0, 0);
    MainThread *pCMainThread = MainThread::Instance();
    pthread_mutex_t m_CloudIdLock;
    pthread_mutex_init(&m_CloudIdLock, NULL);
    IpcSysJsonPara::IpeyeParam_t stIpeyeParam;
    RS_S32 fd = 0;
    RS_S32 nRead = 0;
    RS_S8 cloudId[64] = {0};
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPEYE, stIpeyeParam);
    while (1)
    {
        pthread_mutex_lock(&m_CloudIdLock);
        if ((fd = open("/tmp/cloud.id", O_RDONLY)) >= 0)
        {
            if ((nRead = read(fd, cloudId, sizeof(cloudId))) > 0)
            {
                rs_memcpy_s(stIpeyeParam.CloudId, sizeof(stIpeyeParam.CloudId), cloudId, sizeof(stIpeyeParam.CloudId));
                stIpeyeParam.CloudIdEnable = 1;
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPEYE, stIpeyeParam, true);
                DEBUG("read cloud.id: %s, fd:%d, nRead:%d", stIpeyeParam.CloudId, fd, nRead);
                close(fd);
                pthread_mutex_unlock(&m_CloudIdLock);
                break;
            }
            else
            {
                DEBUG("no data or error, fd:%d, nRead:%d", fd, nRead);
                close(fd);
                fd = 0;
            }
        }
        else
        {
            // DEBUG("open /tmp/cloud.id failed");
        }
        pthread_mutex_unlock(&m_CloudIdLock);
        sleep(5);
    }
    pthread_mutex_destroy(&m_CloudIdLock);
    DEBUG("thread exit");
    return NULL;
}

RS_BOOL MainThread::InitIpEyeServer()
{
    IpcSysJsonPara::IpeyeParam_t stIpeyeParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPEYE, stIpeyeParam);
    if (stIpeyeParam.CloudIdEnable == 1)
    {
        RS_S8 s8CloudIdBp[64] = {0};
        RS_S8 s8WriteIdCmd[128] = {0};
        rs_memcpy_s(s8CloudIdBp, sizeof(s8CloudIdBp), stIpeyeParam.CloudId, sizeof(s8CloudIdBp));
        s8CloudIdBp[strlen(s8CloudIdBp)] = '\0';
        rs_sprintf_s(s8WriteIdCmd, sizeof(s8WriteIdCmd), "echo %s > /tmp/cloud.id", s8CloudIdBp);
        DEBUG("WriteIdCmd: %s", s8WriteIdCmd);
        Cmder::system(s8WriteIdCmd);
        Cmder::system("chmod 777 /tmp/cloud.id");
        sleep(2);
    }

    const IpcSysJsonPara::RtspParam_t *pstRtsp = NULL;
    GetStructPtrM(pstRtsp, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
    SetIPEyeStatus((IpcSysJsonPara::RtspParam_t *)pstRtsp);

    if (stIpeyeParam.CloudIdEnable == 0)
    {
        if (CreateDetachedThread(CloudIdDetectThread, NULL) < 0)
        {
            DEBUG("create CloudIdDetectThread failed");
            return RS_FALSE;
        }
        DEBUG("create CloudIdDetectThread success");
    }
    return RS_TRUE;
}
#endif

RS_VOID MainThread::InitRsBuffer()
{
    
    unsigned long long u64BufferSize = RS_BUFFER_INIT_SIZE * GetMaxChnNum();
#ifdef __PLATFORM_NT9853X__
    if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
    {
        u64BufferSize = 1024 * 1024 * 15 * GetMaxChnNum();

        const IpcSysJsonPara::FishEyeParam_t *pstFishEyeParam = NULL;
        GetStructPtrM(pstFishEyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
        if (pstFishEyeParam && pstFishEyeParam->HwDecodeEnable)
        {
            if (pstFishEyeParam->DisplayMode == 4)
                u64BufferSize = 1024 * 1024 * 9 * GetMaxChnNum();
            else if (pstFishEyeParam->DisplayMode == 5)
                u64BufferSize = 1024 * 1024 * 7 * GetMaxChnNum();
            else if (pstFishEyeParam->DisplayMode == 6)
                u64BufferSize = (1024 * 1024 * 15) + (1024 * 1024 * 9 * 3);
        }
    }
#endif
    rs_buffer::init(u64BufferSize, NULL);

#ifdef SECURE_RSBUFFER
    StreamCipher::Instance()->enableIfNeeded();
#endif

    for (int ch = 0; ch < GetMaxChnNum(); ++ch)
    {
        /* init rsbuff writer */
        for (unsigned int i = 0; i < MENC_TYPE_BUTT; ++i)
        {
            if ((i == MENC_TYPE_SNAP) ||
                ((i == MENC_TYPE_MOBILESTREAM) && (false == MediaManage::IsChnSupportMobileStream(ch))))
            {
                continue;
            }
            else if (i == MENC_TYPE_INTELLIGENT_SNAP)
            {
#ifdef _SUPPORT_INT_V3_
                if (false == CIntelligent::Instance()->IsChnSupportIntType(ch))
#endif
                {
                    continue;
                }
            }

            rs_buffer::sync_write *sync_writer = new rs_buffer::sync_write;

            do
            {
                hl::json::document doc;
                rapidjson::Value objNode(rapidjson::kObjectType);
                if (MENC_TYPE_TALK == i)
                {
                    doc.AddMember("type", "dualtalk", doc.GetAllocator());
                    objNode.AddMember("talkType", "dev", doc.GetAllocator());
                    objNode.AddMember("channel", ch, doc.GetAllocator());
                }
                else
                {
                    doc.AddMember("type", "av", doc.GetAllocator());
                    objNode.AddMember("channel", ch, doc.GetAllocator());
                    objNode.AddMember("type", i, doc.GetAllocator());
                }

                doc.AddMember("id", objNode, doc.GetAllocator());
                sync_writer->start(doc);
            } while (0);

            std::map<unsigned int, const boost::shared_ptr<rs_buffer::sync_write>>::iterator iter = g_syncWriterId[ch].find(i);
            if (iter != g_syncWriterId[ch].end())
            {
                g_syncWriterId[ch].erase(iter);
            }

            g_syncWriterId[ch].insert(std::make_pair(i, boost::shared_ptr<rs_buffer::sync_write>(sync_writer)));
        }

        /* init rsbuff reader */
        for (unsigned int i = 0; i < MENC_TYPE_BUTT; ++i)
        {
#ifdef SUPPORT_AUXILIARY_WINDOW_ENCODE
            if ((MENC_TYPE_INTELLIGENT_SNAP != i) && (MENC_TYPE_AUXILIARY_WINDOW != i))
            {
                continue;
            }
#else
            if (MENC_TYPE_INTELLIGENT_SNAP != i)
            {
                continue;
            }
#endif

            rs_buffer::asyn_read *sync_reader = new rs_buffer::asyn_read;

            do
            {
                hl::json::document doc;
                doc.AddMember("type", "av", doc.GetAllocator());
                rapidjson::Value objNode(rapidjson::kObjectType);
                objNode.AddMember("channel", ch, doc.GetAllocator());
                objNode.AddMember("type", i, doc.GetAllocator());
                doc.AddMember("id", objNode, doc.GetAllocator());
                rapidjson::Value objInfo(rapidjson::kObjectType);

                if (i == MENC_TYPE_INTELLIGENT_SNAP)
                {
                    objInfo.AddMember("reader", "AI_API_USE_4_FaceAndObjectAlarm", doc.GetAllocator());
                }
#ifdef SUPPORT_AUXILIARY_WINDOW_ENCODE
                else if (i == MENC_TYPE_AUXILIARY_WINDOW)
                {
                    objInfo.AddMember("reader", "HTTPAPI_AUXILIARY_WINDOW", doc.GetAllocator());
                }
#endif
                else
                {
                    objInfo.AddMember("reader", "none", doc.GetAllocator());
                }

                doc.AddMember("info", objInfo, doc.GetAllocator());
                sync_reader->start(doc);
            } while (0);

            std::map<unsigned int, const boost::shared_ptr<rs_buffer::asyn_read>>::iterator iter = g_syncReaderId[ch].find(i);

            if (iter != g_syncReaderId[ch].end())
            {
                g_syncReaderId[ch].erase(iter);
            }

            g_syncReaderId[ch].insert(std::make_pair(i, boost::shared_ptr<rs_buffer::asyn_read>(sync_reader)));
        }
    }
}

#ifdef _SUPPORT_NETWORK_P2PPUSH_
RS_VOID MainThread::InitP2PPush()
{
    if (PUSH_TUTK_NEW == pIpcJParmManage().getFuncSwitch()->PushType)
    {
        IpcSysJsonPara::P2PParam_t stP2pParam{};
        pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_NETWORK_P2P, &stP2pParam);
        std::string p2pid = stP2pParam.Uid;
        ipccommon::tutk_push::tutk_push_param_t para{};

        para.host = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_TUTK_PUSH_DOMAIN);
        para.port = "80";
        para.p2pid = p2pid.substr(3);
        ipccommon::tutk_push::start(para);
    }
    else if (PUSH_AL == pIpcJParmManage().getFuncSwitch()->PushType)
    {
#ifdef _SUPPORT_RSPUSH_
        if (CheckUUIDKey())
        {
            RsPushManage::Instance()->InitPushConfig();
        }
        else
        {
            DEBUG("NOTICE NOTICE NOTICE NOTICE NOTICE NOTICE no uuid ...");
        }
#endif
    }
}
#endif

RS_VOID *MainThread::InitBroadcastOnvif(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"InitBroadcastOnvif", 0, 0, 0);
    while (!multicast_server::dev::server_status())
    {
        sleep(1);
    }

     
    sleep(5);

#ifdef _SUPPORT_NETWORK_ONVIF_
    if (pIpcJParmManage().getFuncSwitch()->OnvifEnable)
    {
        MainThread::Instance()->InitOnvif();
    }
#endif
    return NULL;
}

RS_BOOL MainThread::CheckMcuSerialConnect()
{
    DEBUG("OK, releaxe let wait mcu send data in 5 sec");
    Serialcheck::Instance()->Init();
    RS_BOOL ret = Serialcheck::Instance()->IsRxData() ? RS_TRUE : RS_FALSE;
    Serialcheck::Instance()->Deinit();
    DEBUG("OK, wait finish you will init %s", ret ? "afdome" : "dfdome");
    return ret;
}

#ifdef _SUPPORT_NETWORK_GB28181_
bool MainThread::InitGb28181()
{
    IpcSysJsonPara::GB28181JsonParam_t pstGb28181Param;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_GB28181, pstGb28181Param);

    if (SWITCH_ON == pstGb28181Param.enableflag)
    {
        MainThread::Instance()->start_gb28181_north();
        DEBUG("OK");
        return true;
    }
    return false;
}

void MainThread::gb28181_statu_cb(int state) // gb28181
{
    m_gb28181_status = state;
    DEBUG("gb28181 status:%d\n", m_gb28181_status);
}
void MainThread::start_gb28181_north()
{
    DEBUG("start_gb28181_north start\n");
    IpcSysJsonPara::GB28181JsonParam_t stGB28181JsonParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_GB28181, stGB28181JsonParam);
    RS_U8 u8IpAddr[4] = {0};
    GetNetworkState(NULL, NULL, u8IpAddr, NULL, NULL, "eth0");
    if (!stGB28181JsonParam.enableflag)
    {
        gb28181_north::north_server().stop();
        return;
    }
    gb28181_north::param_gb28181_t pt;

    pt.server_id = stGB28181JsonParam.server_id;
    DEBUG("pt.server_id : %s \n", pt.server_id.c_str());
    pt.server_doman = stGB28181JsonParam.server_domain;
    DEBUG("pt.server_doman : %s \n", pt.server_doman.c_str());
    pt.server_ip = stGB28181JsonParam.server_ip;
    DEBUG("pt.server_ip : %s \n", pt.server_ip.c_str());
    pt.server_port = stGB28181JsonParam.server_port;
    DEBUG("pt.server_port : %d \n", pt.server_port);
    pt.device_id = stGB28181JsonParam.device_id;
    DEBUG("pt.device_id : %s \n", pt.device_id.c_str());
    pt.beatheart_count = stGB28181JsonParam.maxtimeouts;
    DEBUG("pt.beatheart_count : %d \n", pt.beatheart_count);
    pt.beatheart_interval = stGB28181JsonParam.heartbeatTime;
    DEBUG("pt.beatheart_interval : %d \n", pt.beatheart_interval);
    pt.expires = stGB28181JsonParam.expires;
    DEBUG("pt.expires : %d \n", pt.expires);
    pt.stream_send_port = stGB28181JsonParam.stream_port;
    DEBUG("pt.stream_send_port : %d \n", pt.stream_send_port);
    // pt.support_broadcasttalk = pgMainThread->m_pSysPara->GB28181Conf.support_broadcasttalk;
    pt.local_intf = "eth0"; // PHY_NAME;
    pt.local_ip = boost::str(boost::format("%1%.%2%.%3%.%4%") % static_cast<int>(u8IpAddr[0]) % static_cast<int>(u8IpAddr[1]) % static_cast<int>(u8IpAddr[2]) % static_cast<int>(u8IpAddr[3]));
    DEBUG("pt.local_ip : %s \n", pt.local_ip.c_str());
    pt.local_port = stGB28181JsonParam.local_port;
    DEBUG("pt.local_port : %d \n", pt.local_port);
    pt.mi_ma = stGB28181JsonParam.pwd;
    // DEBUG("pt.mi_ma : %s \n",pt.mi_ma.c_str());
    if (strlen(stGB28181JsonParam.channel_nvr_id[0]) > 0)
    {
        pt.channel_id.push_back(stGB28181JsonParam.channel_nvr_id[0]);
        cout << "channel_id :" << pt.channel_id.at(0) << endl;
        if (strlen(stGB28181JsonParam.alarm_id[0]) == 0)
        {
            std::string aid = "34020000001340000001";
            pt.alarm_id.push_back(aid);
            cout << "alarm_id :" << pt.alarm_id.at(0) << endl;
            if (EOK != memcpy_s(stGB28181JsonParam.alarm_id[0], sizeof(stGB28181JsonParam.alarm_id[0]), aid.c_str(), aid.size()))
                DEBUG("memset_s error!\n");
        }
    }
    gb28181_north::north_server().start(pt, HL_STRAND_BIND(&MainThread::gb28181_statu_cb, this, std::placeholders::_1));
}
#endif

RS_FLOAT MainThread::getFloodLightValRatio()
{
    static RS_FLOAT ratio = 0;
    if (ratio)
        return ratio;

    ReadOnlyparam_t stReadOnlyparam;
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);

    std::map<std::string, int> ProductList;
    int i = 0;
    ProductList["B06-CH248M7NH-LDF-LF2812PW-A"] = i++;
    ProductList["RS-CH348M7MDA-LDF-LF2812PW-A"] = i++;
    ProductList["B06-CH348M7MDF-LDF-LF2812PW-A"] = i++;
    ProductList["RS-CH356N4MDA-LDF-LFWA2812PW"] = i++;
    ProductList["RS-CH356N4MDA-LDF-LFWA2812PB"] = i++;
    ProductList["C09-CH356N4MDA-LDF-LFWA2812PW-1"] = i++;
    ProductList["B06-CH256M4NH-LDF-LFWA2812PW"] = i++;
    ProductList["RS-CH356M4MDA-LDF-LFW2812PB-A"] = i++;
    ProductList["RS-CH356M4MDA-LDF-LFW2812PW-A"] = i++;
    ProductList["RS-CH328M8MDA-LDF-LFWA2812PW"] = i++;
    ProductList["RS-CH356M4MDA-LDF-LFWA2812PB"] = i++;
    ProductList["B06-CH356M4MDF-LDF-LFWA2812PW"] = i++;
    ProductList["RS-CH356M4MDA-LDF-LFW2812PG-A"] = i++;
    ProductList["RS-CH356M4MDA-LDF-LFWA2812PW"] = i++;
    ProductList["RS-CH348N3MDA-LDF-LFA2812PW"] = i++;
    ProductList["B06-CH240N4NH-LDF-LFWA2812PW"] = i++;
    ProductList["RS-CH340N4MDA-LDF-LFWA2812PW"] = i++;
    ProductList["RS-CH340N4MDA-LDF-LFWA2812PB"] = i++;
    ProductList["B06-CH340N4MDF-LDF-LFWA2812PW"] = i++;
    ProductList["B10-CH340N4MDA-LDF-LFWA2812PW"] = i++;
    ProductList["C09-CH396N4MDA-LDF-LFWA2812PW-1"] = i++;
    ProductList["RS-CH396N4MDA-LDF-LFWA2812PW"] = i++;

    if (ProductList.find(stReadOnlyparam.ProductType) != ProductList.end())
    {
        ratio = 0.5;
    }
    else
    {
        ratio = 1;
    }
    DEBUG("ratio = %f", ratio);
    return ratio;
}
