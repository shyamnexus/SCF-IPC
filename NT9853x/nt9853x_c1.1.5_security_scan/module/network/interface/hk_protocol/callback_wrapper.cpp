#ifdef _MSC_VER
#  include "stdafx.h"
#endif
#include "callback_wrapper.h"
#include "app_impl_fucntion_api.h"
#include <assert.h>

int callback_wrapper(MSG_INFO* info) {
    int buffer_length = -1;
    int result = -1;
    char* buf = info->_buffer;

    switch (info->message)
    {
    case MSG_QUERY_DEVICE_INFO:
        buffer_length = sizeof(QUERY_DEVICE_INFO);
        assert(buffer_length <= info->_buffer_length);
        result = app_query_device_info_api((LPQUERY_DEVICE_INFO)buf);
        return (result == 0) ? buffer_length : -1;
    	break;
    case MSG_UPDATE_DEVICE_INFO:
        buffer_length = sizeof(UPDATE_DEVICE_INFO);
        assert(buffer_length <= info->_buffer_length);
        result = app_update_device_info_api((const LPUPDATE_DEVICE_INFO)buf);
        return (result == 0) ? buffer_length : result;
        break;
    case MSG_GET_INTER_LOGIN_RET:
        buffer_length = sizeof(INTER_LOGIN_RET);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_login_ret_api((LPINTER_LOGIN_RET)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_LOGIN_RET_V30:
        buffer_length = sizeof(INTER_LOGIN_RET_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_login_ret_v30_api((LPINTER_LOGIN_RET_V30)buf, info->byIfVersion);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_DEVICECFG:
        buffer_length = sizeof(INTER_DEVICECFG);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_devicecfg_api((LPINTER_DEVICECFG)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_DEVICECFG:
        buffer_length = sizeof(INTER_DEVICECFG);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_devicecfg_api((const LPINTER_DEVICECFG)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_DEVICECFG_V40:
        buffer_length = sizeof(INTER_DEVICECFG_V40);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_devicecfg_v40_api((LPINTER_DEVICECFG_V40)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_DEVICECFG_V40:
        buffer_length = sizeof(INTER_DEVICECFG_V40);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_devicecfg_v40_api((const LPINTER_DEVICECFG_V40)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_DEVICE_SOFTHARDWARE_ABILITY:
        buffer_length = 0;
        result = app_get_device_softhardware_ability_api(buf, info->_buffer_length, buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_IPC_FRONT_PARAMETER:
        buffer_length = 0;
        result = app_get_ipc_front_parameter_api(buf, info->_buffer_length, buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_VIDEOPICABILITY:
        buffer_length = 0;
        result = app_get_videopicability_api(buf, info->_buffer_length, buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_PTZABILITY:
        break;
    case MSG_GET_EVENTABILITY:
        buffer_length = 0;
        result = app_get_eventability_api(buf, info->_buffer_length,buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_AUDIOVIDEOCOMPRESSINFO:
        buffer_length = 0;
        result = app_get_audiovideocompressinfo_api(buf, info->_buffer_length,buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_CAMERAPARA:
        buffer_length = 0;
        result = app_get_camerapara_api(buf, info->_buffer_length,buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_SERIALABILITY:
        buffer_length = 0;
        result = app_get_serialability_api(buf, info->_buffer_length,buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_NETAPPABILITY:
        buffer_length = 0;
        result = app_get_netappability_api(buf, info->_buffer_length,buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_RECORDABILITY:
        buffer_length = 0;
        result = app_get_recordability_api(buf, info->_buffer_length,buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_USERABILITY:
        buffer_length = 0;
        result = app_get_userability_api(buf, info->_buffer_length,buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_JPEGCAPTUREABILITY:
        buffer_length = 0;
        result = app_get_jpegcaptureability_api(buf, info->_buffer_length,buffer_length);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_CAMERAPARAMCFG:
        buffer_length = sizeof(INTER_CAMERAPARAMCFG);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_cameraparamcfg_api((LPINTER_CAMERAPARAMCFG)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_IPPARACFG_V31:
        buffer_length = sizeof(INTER_IPPARACFG_V31);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_ipparacfg_v31_api((LPINTER_IPPARACFG_V31)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_NTPPARA:
        buffer_length = sizeof(INTER_NTPPARA);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_ntppara_api((LPINTER_NTPPARA)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_NTPPARA:
        buffer_length = sizeof(INTER_NTPPARA);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_ntppara_api((const LPINTER_NTPPARA)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_ZONEANDDST:
        buffer_length = sizeof(INTER_ZONEANDDST);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_zoneanddst_api((LPINTER_ZONEANDDST)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_ZONEANDDST:
        buffer_length = sizeof(INTER_ZONEANDDST);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_zoneanddst_api((const LPINTER_ZONEANDDST)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_NETWORK_BONDING:
        buffer_length = sizeof(INTER_NETWORK_BONDING);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_network_bonding_api((LPINTER_NETWORK_BONDING)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_NETCFG:
        buffer_length = sizeof(INTER_NETCFG);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_netcfg_api((LPINTER_NETCFG)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_NETCFG:
        buffer_length = sizeof(INTER_NETCFG);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_netcfg_api((const LPINTER_NETCFG)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_NETCFG_V30:
        buffer_length = sizeof(INTER_NETCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_netcfg_v30_api((LPINTER_NETCFG_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_NETCFG_V30:
        buffer_length = sizeof(INTER_NETCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_netcfg_v30_api((const LPINTER_NETCFG_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_RTSPCFG_EX:
        buffer_length = sizeof(INTER_RTSPCFG_EX);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_rtspcfg_ex_api((LPINTER_RTSPCFG_EX)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_PTZCFG:
        break;
    case MSG_DEV_REBOOT:
        buffer_length = 0;
        assert(buffer_length <= info->_buffer_length);
        result = app_dev_reboot_api();
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_DVR_RESTORE:
        buffer_length = 0;
        assert(buffer_length <= info->_buffer_length);
        result = app_dvr_restore_api();
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_PICCFG_V30:
        buffer_length = sizeof(INTER_PICCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_piccfg_v30_api((LPINTER_PICCFG_V30)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_PICCFG_V30:
        buffer_length = sizeof(INTER_PICCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_piccfg_v30_api((const LPINTER_PICCFG_V30)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_RS232CFG_V30:
        buffer_length = sizeof(INTER_RS232CFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_rs232cfg_v30_api((LPINTER_RS232CFG_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_RS232CFG_V30:
        buffer_length = sizeof(INTER_RS232CFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_rs232cfg_v30_api((const LPINTER_RS232CFG_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_DECODERCFG_V30:
        buffer_length = sizeof(INTER_DECODERCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_decodercfg_v30_api((LPINTER_DECODERCFG_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_DECODERCFG_V30:
        buffer_length = sizeof(INTER_DECODERCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_decodercfg_v30_api((const LPINTER_DECODERCFG_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_VIDEOPARA:
        buffer_length = sizeof(INTER_VIDEOPARA);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_videopara_api((LPINTER_VIDEOPARA)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_VIDEOPARA:
        buffer_length = sizeof(INTER_VIDEOPARA);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_videopara_api((const LPINTER_VIDEOPARA)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
	case MSG_SET_PTZWITHSPEED:
		break;
	case MSG_SET_PTZ:
		break;
    case MSG_GET_INTER_USER_V30:
        buffer_length = sizeof(INTER_USER_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_user_v30_api((LPINTER_USER_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_USER_V30:
        buffer_length = sizeof(INTER_USER_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_user_v30_api((const LPINTER_USER_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_DDNSPARA_V30:
        buffer_length = sizeof(INTER_DDNSPARA_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_ddnspara_v30_api((LPINTER_DDNSPARA_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_DDNSPARA_V30:
        buffer_length = sizeof(INTER_DDNSPARA_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_ddnspara_v30_api((const LPINTER_DDNSPARA_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_FTPCFG:
        buffer_length = sizeof(INTER_FTPCFG);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_ftpcfg_api((LPINTER_FTPCFG)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_FTPCFG:
        buffer_length = sizeof(INTER_FTPCFG);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_ftpcfg_api((const LPINTER_FTPCFG)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_HDCFG:
        buffer_length = sizeof(INTER_HDCFG);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_hdcfg_api((LPINTER_HDCFG)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_HDCFG:
        buffer_length = sizeof(INTER_HDCFG);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_hdcfg_api((const LPINTER_HDCFG)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_WORKSTATE_V30:
        buffer_length = sizeof(INTER_WORKSTATE_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_workstate_v30_api((LPINTER_WORKSTATE_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_COMPRESSIONCFG_V30:
        buffer_length = sizeof(INTER_COMPRESSIONCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_compressioncfg_v30_api((LPINTER_COMPRESSIONCFG_V30)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_COMPRESSIONCFG_V30:
        buffer_length = sizeof(INTER_COMPRESSIONCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_compressioncfg_v30_api((const LPINTER_COMPRESSIONCFG_V30)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_SHOWSTRING_V30:
        buffer_length = sizeof(INTER_SHOWSTRING_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_showstring_v30_api((LPINTER_SHOWSTRING_V30)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_SHOWSTRING_V30:
        buffer_length = sizeof(INTER_SHOWSTRING_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_showstring_v30_api((const LPINTER_SHOWSTRING_V30)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_ALARMINCFG_V30:
        buffer_length = sizeof(INTER_ALARMINCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_alarmincfg_v30_api((LPINTER_ALARMINCFG_V30)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_ALARMINCFG_V30:
        buffer_length = sizeof(INTER_ALARMINCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_alarmincfg_v30_api((const LPINTER_ALARMINCFG_V30)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_ALARMOUTCFG_V30:
        buffer_length = sizeof(INTER_ALARMOUTCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_alarmoutcfg_v30_api((LPINTER_ALARMOUTCFG_V30)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_ALARMOUTCFG_V30:
        buffer_length = sizeof(INTER_ALARMOUTCFG_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_alarmoutcfg_v30_api((const LPINTER_ALARMOUTCFG_V30)buf, info->channel);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_EXCEPTION_V30:
        buffer_length = sizeof(INTER_EXCEPTION_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_exception_v30_api((LPINTER_EXCEPTION_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_EXCEPTION_V30:
        buffer_length = sizeof(INTER_EXCEPTION_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_exception_v30_api((const LPINTER_EXCEPTION_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_GET_INTER_RECORD_V30:
        buffer_length = sizeof(INTER_RECORD_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_get_inter_record_v30_api((LPINTER_RECORD_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    case MSG_SET_INTER_RECORD_V30:
        buffer_length = sizeof(INTER_RECORD_V30);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_record_v30_api((const LPINTER_RECORD_V30)buf);
        return (result == 0) ? buffer_length : -1;
        break;
	case MSG_SET_TIMECFG:
		buffer_length = sizeof(INTER_TIME);
        assert(buffer_length <= info->_buffer_length);
        result = app_set_inter_timecfg_api((const LPINTER_TIME)buf);
        return (result == 0) ? buffer_length : -1;
        break;
    }
    return -1;
}
