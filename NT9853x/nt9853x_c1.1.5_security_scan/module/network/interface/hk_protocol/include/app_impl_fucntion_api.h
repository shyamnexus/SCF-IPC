#pragma once

#include "RSHKAdapter.h"

//serach device by multicast
int app_query_device_info_api(LPQUERY_DEVICE_INFO info);

//modify device by multicast
int app_update_device_info_api(const LPUPDATE_DEVICE_INFO info);

//login
int app_get_inter_login_ret_api(LPINTER_LOGIN_RET info);
int app_get_inter_login_ret_v30_api(LPINTER_LOGIN_RET_V30 info, BYTE byIfVersion);

//get_config
int app_get_inter_devicecfg_api(LPINTER_DEVICECFG info);
int app_set_inter_devicecfg_api(const LPINTER_DEVICECFG info);
int app_get_inter_devicecfg_v40_api(LPINTER_DEVICECFG_V40 info);
int app_set_inter_devicecfg_v40_api(const LPINTER_DEVICECFG_V40 info);

//get device ability
int app_get_device_softhardware_ability_api(char*& pBuffer, int buf_sz, int& dataLen);
int app_get_ipc_front_parameter_api(char*& pBuffer, int buf_sz, int& dataLen);
int app_get_videopicability_api(char*& pBuffer, int buf_sz, int& dataLen);

int app_get_eventability_api(char*& pBuffer, int buf_sz, int& dataLen);
int app_get_audiovideocompressinfo_api(char*& pBuffer, int buf_sz, int& dataLen);
int app_get_camerapara_api(char*& pBuffer, int buf_sz, int& dataLen);
int app_get_serialability_api(char*& pBuffer, int buf_sz,  int& dataLen);
int app_get_netappability_api(char*& pBuffer, int buf_sz, int& dataLen);
int app_get_recordability_api(char*& pBuffer, int buf_sz, int& dataLen);
int app_get_userability_api(char*& pBuffer, int buf_sz, int& dataLen);
int app_get_jpegcaptureability_api(char*& pBuffer, int buf_sz,int& dataLen);

int app_get_inter_cameraparamcfg_api(LPINTER_CAMERAPARAMCFG info);
int app_get_inter_ipparacfg_v31_api(LPINTER_IPPARACFG_V31 info);

int app_get_inter_ntppara_api(LPINTER_NTPPARA info);
int app_set_inter_ntppara_api(const LPINTER_NTPPARA info);

int app_get_inter_zoneanddst_api(LPINTER_ZONEANDDST info);
int app_set_inter_zoneanddst_api(const LPINTER_ZONEANDDST info);

int app_get_inter_network_bonding_api(LPINTER_NETWORK_BONDING info);

int app_get_inter_netcfg_api(LPINTER_NETCFG info);
int app_set_inter_netcfg_api(const LPINTER_NETCFG info);
int app_get_inter_netcfg_v30_api(LPINTER_NETCFG_V30 info);
int app_set_inter_netcfg_v30_api(const LPINTER_NETCFG_V30 info);

//rtsp
int app_get_inter_rtspcfg_ex_api(LPINTER_RTSPCFG_EX info);

//reboot
int app_dev_reboot_api();

//restore
int app_dvr_restore_api();

//osd
int app_get_inter_piccfg_v30_api(LPINTER_PICCFG_V30 info, int channel);
int app_set_inter_piccfg_v30_api(const LPINTER_PICCFG_V30 info, int channel);

//RS232
int app_get_inter_rs232cfg_v30_api(LPINTER_RS232CFG_V30 info);
int app_set_inter_rs232cfg_v30_api(const LPINTER_RS232CFG_V30 info);

//
int app_get_inter_decodercfg_v30_api(LPINTER_DECODERCFG_V30 info);
int app_set_inter_decodercfg_v30_api(const LPINTER_DECODERCFG_V30 info);

//
int app_get_inter_videopara_api(LPINTER_VIDEOPARA info, int channel);
int app_set_inter_videopara_api(const LPINTER_VIDEOPARA info, int channel);

//user
int app_get_inter_user_v30_api(LPINTER_USER_V30 info);
int app_set_inter_user_v30_api(const LPINTER_USER_V30 info);

//ddns
int app_get_inter_ddnspara_v30_api(LPINTER_DDNSPARA_V30 info);
int app_set_inter_ddnspara_v30_api(const LPINTER_DDNSPARA_V30 info);

//ftp
int app_get_inter_ftpcfg_api(LPINTER_FTPCFG info);
int app_set_inter_ftpcfg_api(const LPINTER_FTPCFG info);

//hdd
int app_get_inter_hdcfg_api(LPINTER_HDCFG info);
int app_set_inter_hdcfg_api(const LPINTER_HDCFG info);

//
int app_get_inter_workstate_v30_api(LPINTER_WORKSTATE_V30 info);

//
int app_get_inter_compressioncfg_v30_api(LPINTER_COMPRESSIONCFG_V30 info, int channel);
int app_set_inter_compressioncfg_v30_api(const LPINTER_COMPRESSIONCFG_V30 info, int channel);

//
int app_get_inter_showstring_v30_api(LPINTER_SHOWSTRING_V30 info, int channel);
int app_set_inter_showstring_v30_api(const LPINTER_SHOWSTRING_V30 info, int channel);

//alarm in
int app_get_inter_alarmincfg_v30_api(LPINTER_ALARMINCFG_V30 info, int alarm_number);
int app_set_inter_alarmincfg_v30_api(const LPINTER_ALARMINCFG_V30 info, int alarm_number);

//alarm out
int app_get_inter_alarmoutcfg_v30_api(LPINTER_ALARMOUTCFG_V30 info, int alarm_number);
int app_set_inter_alarmoutcfg_v30_api(const LPINTER_ALARMOUTCFG_V30 info, int alarm_number);

//execption
int app_get_inter_exception_v30_api(LPINTER_EXCEPTION_V30 info);
int app_set_inter_exception_v30_api(const LPINTER_EXCEPTION_V30 info);

//record schedule
int app_get_inter_record_v30_api(LPINTER_RECORD_V30 info);
int app_set_inter_record_v30_api(const LPINTER_RECORD_V30 info);

//timecfg
int app_set_inter_timecfg_api(const LPINTER_TIME info);

