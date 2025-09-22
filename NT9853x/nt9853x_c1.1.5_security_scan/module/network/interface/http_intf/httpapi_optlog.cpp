#include "httpapi_optlog.h"
#include "usermanage.h"
#include "mainthread.h"
#include "log.h"
#include "json_param_manage.h"
#include "mediamanage.h"
#include "product_category_manage.h"

using namespace httpoptlog;

OptLogData opResult[] = {{RE_OPERATE_SUCCESS, "operate_success"},
                         {RE_NO_PERMISSION, "no_permission"},
                         {RE_LACK_OF_RESOURCE, "lack_of_resource"},
                         {RE_NETWORK_ERROR, "network_error"},
                         {RE_EXCEPTION_ERROR, "exception_error"},
                         {RE_OPERATE_FAILED, "operate_failed"},
                         {RE_FILE_ERROR, "file_error"},
                         {RE_MEMORY_NOT_ENOUGH, "memory_not_enough"},
                         {RE_PARAMETER_ERROR, "parameter_error"},
                         {RE_PARA_CHECK_ERROR, "para_check_error"},
                         {RE_WRITE_FLASH_ERROR, "write_flash_error"},
                         {RE_NO_HDD, "no_hdd"},
                         {RE_AUTH_FAILED, "auth_failed"},
                         {RE_NO_SUPPORT, "no_support"},
                         {RE_UNKNOWN_ERROR, "unknown_error"},
                         {RE_NO_UDISK, "no_udisk"},
                         {RE_NO_UPGRADE_PACKAGE, "no_upgrade_package"},
                         {RE_SOFTWARE_IS_NEW, "soft_is_new"},
                         {RE_SOFTWARE_PACKET_ERROR, "software_packet_error"},
                         {RE_LANGUAGE_VERSION_ERROR, "language_version_error"},
                         {RE_FILE_NAME_TOO_LONG, "file_name_too_long"},
                         {RE_UPDATE_FAILED, "update_failed"},
                         {RE_EVENT_COVERD, "event_coverd"},
                         {RE_BACKUP_SEARCH_DIR_TOO_LONG, "backup_search_dir_too_long"},
                         {RE_BACKUP_NO_SUPPORT_MJPEG, "backup_no_support_mjpeg"},
                         {RE_CONNECT_CLOSE, "connect_close"},
                         {RE_FILE_INVALID, "file_invalid"},
                         {RE_SPACE_SHORTAGE, "sapce_shortage"},
                         {RE_DATA_ERROR, "data_error"},
                         {RE_USER_NOT_EXIST, "user_not_exist"},
                         {RE_FIRST_LOGIN, "first_login"},
                         {RE_WEAK_PASSWORD, "weak_password"},
                         {RE_TIME_ABNORMAL, "time_abnormal"},
                         {RE_PASSWD_EXPIRED, "passwd_expired"},
                         {RE_VERSION_INCOMPATIBLE, "version_incompatible"},
                         {RE_IN_USERINTERFACE, "in_userinterface"},
                         {RE_IN_UPGRADING, "in_upgrading"},
                         {RE_USER_LOCKED, "user_locked"},
                         {RE_PART_SUCCESS, "part_success"}};

OptLogData userOpt[] = {{CFG_LIVE, "IpcPreviewCtrl"},
                        {CFG_PRIVACY_ZONE, "VideoCover"},
                        {CFG_REC_PARAM, "RECParameters"},
                        {CFG_REC_SCHEDULE, "ScheduleRecord"},
                        {CFG_MAINSTREAM, "MainstreamSettings"},
                        {CFG_NET_SETTING, "NetworkSettings"},
                        {CFG_SUBSTREAM, "SubstreamSettings"},
                        {CFG_EMAIL, "EmailSetting"},
                        {CFG_COLOR, "ColorSettings"},
                        {CFG_MOTION, "Motion"},
                        {CFG_STORAGE, "HddSettings"},
                        {CFG_USER, "MultiUser"},
                        {CFG_NTP, "NtpSettings"},
                        {CFG_IMAGE_CONTROL, "ImageControl"},
                        {CFG_MOBILESTREAM, "MobileStream"},
                        {CFG_RTSP, "RtspSettings"},
                        {CFG_IPFILTER, "IpFilter"},
                        {CFG_DEFAULT, "LoadDefault"},
                        {CFG_SD_MODIFY, "SdSetting"},
                        {CFG_EXPORT_PARAM, "ExportParam"},
                        {CFG_IMPORT_PARAM, "ImportParam"},
                        {CFG_EVENT_PUSH, "EventPush"},
                        {CFG_CAPTRUE_MODIFY, "Capture"},
                        {CFG_DETERRENCE, "Deterrence"},
                        {CFG_INTELLIGENT, "Intelligent"},
                        {CFG_FTP_UPLOAD, "FTP"},
                        {CFG_DDNS, "DDNS"},
                        {CFG_HTTPS, "HTTPS"},
                        {CFG_AUDIO, "Audio"},
                        {CFG_CLOUD_STORAGE, "CloudStorage"},
                        {CFG_SIREN, "Siren"},
                        {CFG_MAINTAIN, "MaintenanceSettings"},
                        {CFG_OD_MODIFY, "OdSetting"},
                        {CFG_IOALARM, "I/O"},
                        // {CFG_CLOUD_SERVICE, "CloudServer"},
                        {CFG_DISARMING,"DisarmingModify"},
                        {CFG_ACCESSCONTROL,"AccessControlModify"},
                        {CFG_ALL, "All"}};

void httpoptlog::FillOpResult2ApiNode(ApiFixedNode<string, RE_OP_MAX> &node)
{
    unsigned int idx = 0, tlen = 0;

    tlen = sizeof(opResult) / sizeof(*opResult);
    for (idx = 0; idx < tlen; idx++)
    {
        if (strlen(opResult[idx].context) > 0)
        {
            node.AddValue(opResult[idx].context, opResult[idx].idx);
        }
    }
}

int httpoptlog::FillUserOpt2ApiNode(ApiFixedNode<string, CFG_MAX> &node)
{
    unsigned int idx = 0, tlen = 0;
    int count = 0;
    tlen = sizeof(userOpt) / sizeof(*userOpt);
    const IpcSysJsonPara::FuncSwitch_t *pstfuncswitch = pIpcJParmManage().getFuncSwitch();

    for (idx = 0; idx < tlen; idx++)
    {
        if (strlen(userOpt[idx].context) > 0)
        {
#ifdef __PLATFORM_NT9856X__
			if(userOpt[idx].idx == CFG_DDNS || userOpt[idx].idx == CFG_FTP_UPLOAD)
			{
                continue;
			}
#endif

            if (userOpt[idx].idx == CFG_INTELLIGENT)
            {
#ifdef _SUPPORT_INT_V3_
                if (0 == CIntelligent::Instance()->HasChnSupportIntType())
                {
                    continue;
                }
#else
			    continue;
#endif
            }

            if ((userOpt[idx].idx == CFG_MOBILESTREAM) && (0 == MediaManage::HasChnSupportMobileStream()))
            {
                continue;
            }
            if ((!pstfuncswitch->SoundDetectionEnable) && userOpt[idx].idx == CFG_SD_MODIFY)
            {
                continue;
            }
            if((!pstfuncswitch->SupportImageSearch) && userOpt[idx].idx == CFG_CAPTRUE_MODIFY)
			{
				continue;
			}
            if ((!pstfuncswitch->AudioShowFlag) && userOpt[idx].idx == CFG_AUDIO)
            {
                continue;
            }
            if ((!pstfuncswitch->EnforcerLightEnable && !pstfuncswitch->AudioAlarmFlag) && userOpt[idx].idx == CFG_SIREN)
            {
                continue;
            }
            if ((!pstfuncswitch->FloodLightFlag && !pstfuncswitch->RedBlueLightEnable && !pstfuncswitch->WarmLightEnable) && userOpt[idx].idx == CFG_DETERRENCE)
            {
                continue;
            }
#ifndef _SUPPORT_EVENTPUSH_
            if (userOpt[idx].idx == CFG_EVENT_PUSH)
            {
                continue;
            }
#endif
#ifdef __PLATFORM_MTK_SSC335X__
            if (userOpt[idx].idx == CFG_IPFILTER)
            {
                continue;
            }
#endif
		#ifndef _SUPPORT_CLOUDSTORAGE_
			if(userOpt[idx].idx == CFG_CLOUD_STORAGE)
			{
				continue;
			}
		#endif
			if((pstfuncswitch->u8IOAlarmOutNum == 0) && userOpt[idx].idx == CFG_IOALARM)
			{
				continue;
			}
			
			if ((!CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD)) && userOpt[idx].idx == CFG_OD_MODIFY)
			{
				 continue;
			}

			if((!ProductCategoryManage::Instance()->IsSupportCloud()) && userOpt[idx].idx == CFG_CLOUD_SERVICE)
			{
				continue;
			}
            count++;
            node.AddValue(userOpt[idx].context, userOpt[idx].idx);
        }
    }

    return count;
}

/*****************************AccoutOptLog start******************************/
AccoutOptLog::AccoutOptLog(NET_ACCOUNT_LOG_TYPE_E optCmd, int userID, const std::string &remoteIp) : _opret(RE_OPERATE_SUCCESS), _pAccount(NULL), _userID(userID)
{
    bool ret = false;

    _pAccount = &_netlog.info.account;
    rs_memset_s(&_netlog, sizeof(NET_LOG_INFO_S), 0, sizeof(NET_LOG_INFO_S));

    _netlog.type = NET_LT_ACCOUNT;
    _pAccount->AccountType = optCmd;
    rs_snprintf_s(_pAccount->ip, sizeof(_pAccount->ip), sizeof(_pAccount->ip) - 1, "%s", remoteIp.c_str());
    ret = UserManage::getUserName(_userID, _pAccount->loginUserName, sizeof(_pAccount->loginUserName));
    if (!ret)
    {
        DEBUG("<%s %s:%d>UserManage::getUserName(_userID=%d) called failure!\r\n",
              __FILE__, __func__, __LINE__, _userID);
    }
}

AccoutOptLog::~AccoutOptLog()
{
    DEBUG("Write account opt log: <type:%d, User:%s, rIp:%s, res:%d>\r\n", _pAccount->AccountType,
          _pAccount->loginUserName, _pAccount->ip, _opret);
    _pAccount->optResult = (int)_opret;
    MainThread::Instance()->WebUserOptWriteLog(&_netlog);
}
/*****************************AccoutOptLog end********************************/

/*****************************RecordOptLog start******************************/
RecordOptLog::RecordOptLog(NET_RECORD_LOG_TYEP_E optCmd, int userID, const std::string &remoteIp) : _opret(RE_OPERATE_SUCCESS), _pRecord(NULL), _userID(userID)
{
    bool ret = false;

    _pRecord = &_netlog.info.record;
    rs_memset_s(&_netlog, sizeof(NET_LOG_INFO_S), 0, sizeof(NET_LOG_INFO_S));

    _netlog.type = NET_LT_RECORD;
    _pRecord->RecordType = optCmd;
    rs_snprintf_s(_pRecord->ip, sizeof(_pRecord->ip), sizeof(_pRecord->ip) - 1, "%s", remoteIp.c_str());
    ret = UserManage::getUserName(_userID, _pRecord->loginUserName, sizeof(_pRecord->loginUserName));
    if (!ret)
    {
        DEBUG("<%s %s:%d>UserManage::getUserName(_userID=%d) called failure!\r\n",
              __FILE__, __func__, __LINE__, _userID);
    }
}

RecordOptLog::~RecordOptLog()
{
    DEBUG("Write account opt log: <type:%d, User:%s, rIp:%s, res:%d>\r\n", _pRecord->RecordType,
          _pRecord->loginUserName, _pRecord->ip, _opret);
    _pRecord->optResult = (int)_opret;
    MainThread::Instance()->WebUserOptWriteLog(&_netlog);
}
/*****************************RecordOptLog end********************************/

/*****************************StorageOptLog start******************************/
StorageOptLog::StorageOptLog(NET_STORAGE_LOG_TYPE_E optCmd, int userID, const std::string &remoteIp) : _opret(RE_OPERATE_SUCCESS), _pStorage(NULL), _userID(userID)
{
    bool ret = false;
    _pStorage = &_netlog.info.storage;
    rs_memset_s(&_netlog, sizeof(NET_LOG_INFO_S), 0, sizeof(NET_LOG_INFO_S));

    _netlog.type = NET_LT_STORAGE;
    _pStorage->StorageType = optCmd;
    rs_snprintf_s(_pStorage->ip, sizeof(_pStorage->ip), sizeof(_pStorage->ip) - 1, "%s", remoteIp.c_str());
    ret = UserManage::getUserName(_userID, _pStorage->loginUserName, sizeof(_pStorage->loginUserName));
    if (!ret)
    {
        DEBUG("<%s %s:%d>UserManage::getUserName(_userID=%d) called failure!\r\n",
              __FILE__, __func__, __LINE__, _userID);
    }
}

StorageOptLog::~StorageOptLog()
{
    DEBUG("Write account opt log: <type:%d, User:%s, rIp:%s, res:%d>\r\n", _pStorage->StorageType,
          _pStorage->loginUserName, _pStorage->ip, _opret);
    _pStorage->optResult = (int)_opret;
    MainThread::Instance()->WebUserOptWriteLog(&_netlog);
}
/*****************************StorageOptLog end********************************/

/*****************************WebEventOptLog start******************************/
WebEventOptLog::WebEventOptLog(int optCmd, int userID, const std::string &remoteIp, const std::string &LofInfoType) : _opret(RE_OPERATE_SUCCESS), _pWebopt(NULL), _userID(userID),
                                                                                                                      _optCmd(optCmd)
{
    bool ret = false;

    _pWebopt = &_netlog.info.config;
    rs_memset_s(&_netlog, sizeof(NET_LOG_INFO_S), 0, sizeof(NET_LOG_INFO_S));

    _netlog.type = NET_LT_CONFIG;
    rs_snprintf_s(_netlog.info.config.client_type, sizeof(_netlog.info.config.client_type), sizeof(_netlog.info.config.client_type) - 1, "%s", LofInfoType.c_str());

    rs_snprintf_s(_pWebopt->ip, sizeof(_pWebopt->ip), sizeof(_pWebopt->ip) - 1, "%s", remoteIp.c_str());
    ret = UserManage::getUserName(_userID, _pWebopt->loginUserName, sizeof(_pWebopt->loginUserName));
    if (!ret)
    {
        DEBUG("<%s %s:%d>UserManage::getUserName(_userID=%d) called failure!\r\n",
              __FILE__, __func__, __LINE__, _userID);
    }
}

WebEventOptLog::~WebEventOptLog()
{
    DEBUG("Write webevent opt log: <type:%d, User:%s, rIp:%s, res:%d>\r\n", _optCmd,
          _pWebopt->loginUserName, _pWebopt->ip, _opret);
    _pWebopt->confResult = (int)_opret;
    if (_optCmd >= NET_CLT_INVALID && _optCmd < NET_CLT_MAX_NUM)
    {
        _pWebopt->ConfigType = (NET_CONFIG_LOG_TYPE_E)_optCmd;
        MainThread::Instance()->WebUserOptWriteLog(&_netlog);
    }
    else
    {
        writelog((WEB_OPERATE_EXT_TYPE_E)_optCmd);
    }
}

bool WebEventOptLog::writelog(WEB_OPERATE_EXT_TYPE_E cmdtype)
{
    IpcLog_t stLog{};

    stLog.MainType = LOG_CONFIG;
    stLog.LogInfo.ConfigLog.result = _pWebopt->confResult;
    switch (cmdtype)
    {
    case WEB_EXT_EXPORT_PARAM:
        stLog.SubType = CFG_EXPORT_PARAM;
        stLog.Operation = USERPARA_MODIFY;
        break;
    case WEB_EXT_IMPORT_PARAM:
        stLog.SubType = CFG_IMPORT_PARAM;
        stLog.Operation = USERPARA_MODIFY;
        break;
    default:
        DEBUG("<%s %d>unknow WEB_OPERATE_EXT_TYPE_E: type=%d\r\n", __FILE__, __LINE__,
              cmdtype);
        return false;
    }

    if (strstr(_pWebopt->ip, "::ffff:") != NULL)
    {
        rs_memcpy_s(stLog.LogInfo.ConfigLog.IPaddr, sizeof(stLog.LogInfo.ConfigLog.IPaddr), _pWebopt->ip + 7, sizeof(stLog.LogInfo.ConfigLog.IPaddr));
    }
    else
    {
        rs_memcpy_s(stLog.LogInfo.ConfigLog.IPaddr, sizeof(stLog.LogInfo.ConfigLog.IPaddr), _pWebopt->ip, sizeof(stLog.LogInfo.ConfigLog.IPaddr));
    }

    stLog.LogInfo.ConfigLog.userID = (RS_S8)UserManage::getUserIndex(_pWebopt->loginUserName);
    rs_memcpy_s(stLog.LogInfo.ConfigLog.UserName, sizeof(stLog.LogInfo.ConfigLog.UserName), _pWebopt->loginUserName, sizeof(stLog.LogInfo.ConfigLog.UserName));
    stLog.LogInfo.ConfigLog.ChnID = 0;
    Log::Instance()->WriteLog(stLog);

    return true;
}
/*****************************WebEventOptLog end********************************/
