###########################################################################################################################
##    Makefile 编辑说明：                                                                                                ##
##        此文件仅仅包含代码源文件，通过配置 main/cfg.mak 里面的配置信息进行有条件的新增 cpp。不同功能的 cpp 需独立目录，##
##    使用通配符的方式进行包含，无需指定 cpp 名称。若功能需链接指定库文件，宏定义确定需优先在 Makefile.param 中进行定义，##
##    若功能不需要链接库文件，宏定义优先在 此文件 中进行定义，详细参考已经定义好的代码。                                 ##
##        所有新增代码或者进行代码调整均需要统一规则，并进行必要的描述和说明。代码测试无问题后，需进行群通知。           ##
###########################################################################################################################

# compile linux
include ./Makefile.param

ifeq (, $(filter $(MAKECMDGOALS), clean change))
$(warning $(shell echo -e "\033[32m compile $(CHIP_TYPE) $(CHIP)...\033[0m"))
ifeq ($(CONFIG_CUSTOMCONFIG_SUPPORT), y)
$(warning $(shell echo -e "\033[33m compile CUSTOM ID is `echo $(CUSTOM) | awk -F '=' '{print $$2}'` ...\033[0m"))
else
$(warning $(shell echo -e "\033[32m compile normal upgradefile ...\033[0m"))
endif
ifeq ($(RSGDB), y)
$(warning $(shell echo -e "\033[33m nfs debug open, please be attention ...\033[0m"))
endif
endif

#################
# 源文件加载区  #
#################
PROJECT_SRC := $(wildcard *.cpp)

RSMODULE_DIR := $(IPC_PATH)/module

# include sdkcp
SDKCP_DIR:=$(RSMODULE_DIR)/sdkcp
CFLAGS += -I$(SDKCP_DIR)/include
PROJECT_SRC += $(wildcard $(SDKCP_DIR)/*.cpp)

# include flashmanage
FLASHMANAGE_DIR:=$(RSMODULE_DIR)/flashmanage
CFLAGS += -I$(FLASHMANAGE_DIR)/include
PROJECT_SRC += $(wildcard $(FLASHMANAGE_DIR)/*.cpp)

#include images_double_backup
ifeq ($(SUPPORT_IMAGES_DOUBLE_BACKUP), y)
CFLAGS += -D_SUPPORT_IMAGES_DOUBLE_BACKUP_
IMAGES_DOUBLE_BACKUP_DIR:=$(RSMODULE_DIR)/images_double_backup
CFLAGS += -I$(IMAGES_DOUBLE_BACKUP_DIR)/include
PROJECT_SRC += $(wildcard $(IMAGES_DOUBLE_BACKUP_DIR)/*.cpp)
endif

# include alarmmanage
ALARM_MANAGE_DIR:=$(RSMODULE_DIR)/alarmmanage
CFLAGS += -I$(ALARM_MANAGE_DIR)/include
PROJECT_SRC += $(wildcard $(ALARM_MANAGE_DIR)/*.cpp)

ifeq ($(CONFIG_NEED_FFMPEG_SO), y)
PROJECT_SRC += $(filter-out $(RSMODULE_DIR)/corelib/app_agent_client.cpp,$(wildcard $(RSMODULE_DIR)/corelib/*.cpp))
else
ifeq ($(CHIP),SC335X_16M)
PROJECT_SRC += $(filter-out $(RSMODULE_DIR)/corelib/mp4_packups_encode.cpp $(RSMODULE_DIR)/corelib/mp4_packups_decode.cpp \
$(RSMODULE_DIR)/corelib/encode_avi.cpp $(RSMODULE_DIR)/corelib/dash_playback.cpp $(RSMODULE_DIR)/corelib/fmp4.cpp,$(wildcard $(RSMODULE_DIR)/corelib/*.cpp))
else ifneq (, $(filter $(CHIP),  NT98566_F16M))
PROJECT_SRC += $(filter-out $(RSMODULE_DIR)/corelib/mp4_packups_encode.cpp $(RSMODULE_DIR)/corelib/mp4_packups_decode.cpp \
$(RSMODULE_DIR)/corelib/encode_avi.cpp $(RSMODULE_DIR)/corelib/rs_dns.cpp $(RSMODULE_DIR)/corelib/dash_playback.cpp $(RSMODULE_DIR)/corelib/fmp4.cpp,$(wildcard $(RSMODULE_DIR)/corelib/*.cpp))
else
PROJECT_SRC += $(filter-out $(RSMODULE_DIR)/corelib/mp4_packups_encode.cpp $(RSMODULE_DIR)/corelib/mp4_packups_decode.cpp $(RSMODULE_DIR)/corelib/encode_avi.cpp $(RSMODULE_DIR)/corelib/app_agent_client.cpp,$(wildcard $(RSMODULE_DIR)/corelib/*.cpp))
endif
endif 

# include checknet
CHKNET_DIR:=$(RSMODULE_DIR)/checknet
CFLAGS += -I$(CHKNET_DIR)/include
PROJECT_SRC += $(wildcard $(CHKNET_DIR)/*.cpp)

# include cipher
ifneq (, $(filter $(CONFIG_DEVICE_PARAMENCRYPT_SUPPORT) $(CONFIG_DEVICE_UPGRADEENCRYPT_SUPPORT), y))
CFLAGS += -DSECURE_RSBUFFER
CIPHER_DIR:=$(RSMODULE_DIR)/cipher
CFLAGS += -I$(CIPHER_DIR)/include
PROJECT_SRC += $(wildcard $(CIPHER_DIR)/*.cpp)
endif

# include cmd_executor
EXECUTOR_DIR:=$(RSMODULE_DIR)/cmd_executor
CFLAGS += -I$(EXECUTOR_DIR)/include
PROJECT_SRC += $(wildcard $(EXECUTOR_DIR)/*.cpp)

# include common
COMMON_DIR:=$(RSMODULE_DIR)/common
CFLAGS += -I$(COMMON_DIR)/include
PROJECT_SRC += $(wildcard $(COMMON_DIR)/*.cpp)

# include customConfig
ifeq ($(CONFIG_CUSTOMCONFIG_SUPPORT), y)
CFLAGS += -D_SUPPORT_CUSTOM_CONFIG_
CUSTOMCONFIG_DIR:=$(RSMODULE_DIR)/customConfig
CFLAGS += -I$(CUSTOMCONFIG_DIR)/include
PROJECT_SRC += $(wildcard $(CUSTOMCONFIG_DIR)/*.cpp)
endif

# include dev_common
DEVCOMM_DIR:=$(RSMODULE_DIR)/dev_common
CFLAGS += -I$(DEVCOMM_DIR)/include
PROJECT_SRC += $(wildcard $(DEVCOMM_DIR)/*.cpp)

ifeq ($(CONFIG_DEVICE_AAC_HANDLE_SUPPORT), y)
CFLAGS += -D_SUPPORT_AACHANDLE_
#corelib aac fg
CFLAGS += -DSUPPORT_AAC
endif

#corelib rtsp
ifeq ($(CONFIG_DEVICE_CORELIB_RTSP_SUPPORT), y)
CFLAGS += -D_SUPPORT_CORELIB_RTSP_
endif

# include filemanage
FILEMANAGER_DIR:=$(RSMODULE_DIR)/filemanage
CFLAGS += -I$(FILEMANAGER_DIR)/include
PROJECT_SRC += $(wildcard $(FILEMANAGER_DIR)/*.cpp)

# include vda
ifeq (, $(filter $(LIB_TYPE), lib_gnueabihf lib_gnueabihf-9.1.0 lib_gnu-sigmastar-10.2.1 lib_nt-ca9 lib_gnueabihf-7.5.0 lib_nt-ca9-uclibc-8.4.0 lib_gnueabihf-11.1.0 lib_nt-ca53_aarch64-10.4.0))
INTELLIGENT_DIR:=$(RSMODULE_DIR)/intelligent
CFLAGS += -I$(INTELLIGENT_DIR)/vda/include
PROJECT_SRC += $(wildcard $(INTELLIGENT_DIR)/vda/*.cpp)
endif

# include intelligent
ifeq ($(CONFIG_DEVICE_INT_V3_SUPPORT), y)
INTELLIGENT_DIR:=$(RSMODULE_DIR)/intelligent
ifeq (, $(filter $(CHIP), NT98566_F16M))
CFLAGS += -I$(INTELLIGENT_DIR)/ai_func_schedule/include
PROJECT_SRC += $(wildcard $(INTELLIGENT_DIR)/ai_func_schedule/*.cpp)
CFLAGS += -I$(INTELLIGENT_DIR)/int_functions/include
PROJECT_SRC += $(wildcard $(INTELLIGENT_DIR)/int_functions/*.cpp)
endif
CFLAGS += -I$(INTELLIGENT_DIR)/intellligent/include
PROJECT_SRC += $(wildcard $(INTELLIGENT_DIR)/intellligent/*.cpp)
endif

# include irmanage
IRMANAGE_DIR:=$(RSMODULE_DIR)/ircutmanage
CFLAGS += -I$(IRMANAGE_DIR)/include
PROJECT_SRC += $(wildcard $(IRMANAGE_DIR)/*.cpp)

# include log
LOG_DIR:=$(RSMODULE_DIR)/log
CFLAGS += -I$(LOG_DIR)/include
ifeq ($(SUPPORT_AUDITLOG_TO_TMP), y)
CFLAGS += -D_SUPPORT_AUDITLOG_TO_TMP_
PROJECT_SRC += $(wildcard $(LOG_DIR)/*.cpp)
else
PROJECT_SRC += $(filter-out $(LOG_DIR)/c_auditlog.cpp $(LOG_DIR)/c_writelog.cpp ,$(wildcard $(LOG_DIR)/*.cpp))
endif

# include mainthread
MAINTHREAD_DIR:=$(RSMODULE_DIR)/mainthread
CFLAGS += -I$(MAINTHREAD_DIR)/include
PROJECT_SRC += $(wildcard $(MAINTHREAD_DIR)/*.cpp)

# include math3d
MATH3D_DIR:=$(RSMODULE_DIR)/math3d
CFLAGS += -I$(MATH3D_DIR)/include
PROJECT_SRC += $(wildcard $(MATH3D_DIR)/*.cpp)

# include mediamanage
MEDIAMANAGE_DIR:=$(RSMODULE_DIR)/mediamanage
CFLAGS += -I$(MEDIAMANAGE_DIR)/include
PROJECT_SRC += $(wildcard $(MEDIAMANAGE_DIR)/*.cpp)

# include subscribe_event_manage
SUBEVENTMANAGE_DIR:=$(RSMODULE_DIR)/subscribe_event_manage
CFLAGS += -I$(SUBEVENTMANAGE_DIR)/include
PROJECT_SRC += $(wildcard $(SUBEVENTMANAGE_DIR)/*.cpp)

# include thermal
ifeq ($(CONFIG_THERMAL_SUPPORT), y)
CFLAGS += -D_SUPPORT_THERMAL_
THERMAL_DIR:=$(RSMODULE_DIR)/thermal
CFLAGS += -I$(THERMAL_DIR)/include
PROJECT_SRC += $(wildcard $(THERMAL_DIR)/*.cpp)
endif

# include network-module cloudstorage
ifeq ($(CONFIG_DEVICE_CLOUDSTORAGE_SUPPORT), y)
CFLAGS += -D_SUPPORT_CLOUDSTORAGE_
NETWORK_CLOUDSTORAGE_DIR:=$(RSMODULE_DIR)/network/cloudstorage
CFLAGS += -I$(NETWORK_CLOUDSTORAGE_DIR)/common/include
PROJECT_SRC += $(wildcard $(NETWORK_CLOUDSTORAGE_DIR)/common/*.cpp)
CFLAGS += -I$(NETWORK_CLOUDSTORAGE_DIR)/dropbox/include
PROJECT_SRC += $(wildcard $(NETWORK_CLOUDSTORAGE_DIR)/dropbox/*.cpp)
endif

# include network-module cloudstorage video
ifeq ($(CONFIG_DEVICE_VIDEO_UPLOAD_SUPPORT), y)
CFLAGS += -D_SUPPORT_VIDEO_UPLOAD_
ifeq ($(CONFIG_DEVICE_CLOUDSTORAGE_SUPPORT), y)
NETWORK_CLOUDVIDEO_DIR:=$(RSMODULE_DIR)/network/cloudstorage/cloudvideo
CFLAGS += -I$(NETWORK_CLOUDVIDEO_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_CLOUDVIDEO_DIR)/*.cpp)
endif
# include network-module ftpvideo
NETWORK_FTPVIDEO_DIR:=$(RSMODULE_DIR)/network/ftp/ftpvideo
CFLAGS += -I$(NETWORK_FTPVIDEO_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_FTPVIDEO_DIR)/*.cpp)
endif

# include network-module dyndns
ifeq ($(CONFIG_NETWORK_DDNS_SUPPORT), y)
NETWORK_DDNS_DIR:=$(RSMODULE_DIR)/network/dyndns
CFLAGS += -I$(NETWORK_DDNS_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_DDNS_DIR)/*.cpp)
endif

# include network-module email
ifeq ($(CONFIG_NETWORK_EMAIL_SUPPORT), y)
CFLAGS += -D_SUPPORT_EMAIL_
ifeq ($(CONFIG_OUTLOOK_EMAIL_SUPPORT), y)
CFLAGS += -D_SUPPORT_OUTLOOK_EMAIL_
endif
NETWORK_ENAIL_DIR:=$(RSMODULE_DIR)/network/emailmanage
CFLAGS += -I$(NETWORK_ENAIL_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_ENAIL_DIR)/*.cpp)
endif

# include network-module ftp
ifeq ($(CONFIG_NETWORK_FTP_SUPPORT), y)
CFLAGS += -D_SUPPORT_FTP_
NETWORK_FTP_DIR:=$(RSMODULE_DIR)/network/ftp/common
CFLAGS += -I$(NETWORK_FTP_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_FTP_DIR)/*.cpp)
endif

# include network-module gb28181
ifeq ($(CONFIG_NETWORK_GB28181_SUPPORT), y)
CFLAGS += -D_SUPPORT_NETWORK_GB28181_
NETWORK_GB28181_DIR:=$(RSMODULE_DIR)/network/gb28181
CFLAGS += -I$(NETWORK_GB28181_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_GB28181_DIR)/*.cpp)
endif

# include network-module interface cgi_intf
NETWORK_CGI_DIR:=$(RSMODULE_DIR)/network/interface/cgi_intf
CFLAGS += -I$(NETWORK_CGI_DIR)/include
ifeq ($(CHIP), SC335X_16M)
PROJECT_SRC += $(filter-out $(NETWORK_CGI_DIR)/mjpeg_screen.cpp ,$(wildcard $(NETWORK_CGI_DIR)/*.cpp))
else
PROJECT_SRC += $(wildcard $(NETWORK_CGI_DIR)/*.cpp)
endif

# include network-module interface hk_protocol
ifeq ($(CONFIG_NETWORK_HKPROTOCOL_SUPPORT), y)
NETWORK_HKPROTOCOL_DIR:=$(RSMODULE_DIR)/network/interface/hk_protocol
CFLAGS += -I$(NETWORK_HKPROTOCOL_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_HKPROTOCOL_DIR)/*.cpp)
endif

# include network-module interface hls_interface
ifeq ($(CONFIG_DEVICE_HLSSTREAM_SUPPORT), y)
CFLAGS += -D_SUPPORT_HLS_STREAM_
#NETWORK_HLSSERVER_DIR:=$(RSMODULE_DIR)/network/interface/hls_interface
#CFLAGS += -I$(NETWORK_HLSSERVER_DIR)/include
#PROJECT_SRC += $(wildcard $(NETWORK_HLSSERVER_DIR)/*.cpp)
endif

# include network-module interface collect_voice
ifeq ($(CONFIG_NETWORK_COLLECTVOICE_SUPPORT), y)
CFLAGS += -D_SUPPORT_COLLECTVOICE_
NETWORK_COLLVOICE_DIR:=$(RSMODULE_DIR)/network/interface/collect_voice
CFLAGS += -I$(NETWORK_COLLVOICE_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_COLLVOICE_DIR)/*.cpp)
endif

ifeq ($(CONFIG_DEBUG_CORELIB), y)
CFLAGS += -DDEBUG_HL
endif

ifeq ($(CONFIG_RSPRIVATE_SET), y)
CFLAGS += -D_RSPRIVATE_SET_
endif

ifeq ($(CONFIG_DEVICE_SUPPORT_AACONSOLE), y)
CFLAGS += -D_SUPPORT_AACONSOLE_
endif

# include network-module interface http_intf
ifeq ($(CONFIG_NETWORK_HTTPAPI_SUPPORT), y)
CFLAGS += -D_SUPPORT_RSHTTPAPI_
NETWORK_HTTPAPI_DIR:=$(RSMODULE_DIR)/network/interface/http_intf
CFLAGS += -I$(NETWORK_HTTPAPI_DIR)/include
ifeq ($(CHIP), SC335X_16M)
PROJECT_SRC += $(filter-out $(NETWORK_HTTPAPI_DIR)/httpapi_intelligent.cpp ,$(wildcard $(NETWORK_HTTPAPI_DIR)/*.cpp))
else ifneq (, $(filter $(CHIP), NT98566 NT98566_F16M))
PROJECT_SRC += $(filter-out $(NETWORK_HTTPAPI_DIR)/ainetsession.cpp ,$(wildcard $(NETWORK_HTTPAPI_DIR)/*.cpp))
else
PROJECT_SRC += $(wildcard $(NETWORK_HTTPAPI_DIR)/*.cpp)
endif
endif

# include network-module interface netinterface
NETWORK_NETINTERFACE_DIR:=$(RSMODULE_DIR)/network/interface/netinterface
CFLAGS += -I$(NETWORK_NETINTERFACE_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_NETINTERFACE_DIR)/*.cpp)

# include network-module interface netparamadapter
NETWORK_NETPARAM_DIR:=$(RSMODULE_DIR)/network/interface/netparamadapter
CFLAGS += -I$(NETWORK_NETPARAM_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_NETPARAM_DIR)/*.cpp)

# include network-module interface onvif
ifeq ($(CONFIG_NETWORK_ONVIF_SUPPORT), y)
NETWORK_ONVIF_DIR:=$(RSMODULE_DIR)/network/interface/onvif
CFLAGS += -I$(NETWORK_ONVIF_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_ONVIF_DIR)/*.cpp)
endif

# include network-module interface rsprivate
NETWORK_RSPRIVATE_DIR:=$(RSMODULE_DIR)/network/interface/rsprivate
CFLAGS += -I$(NETWORK_RSPRIVATE_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_RSPRIVATE_DIR)/*.cpp)

# include network-module interface wpa_supplicant
ifeq ($(CONFIG_NETWORK_WIFI_SUPPORT), y)
CFLAGS += -D_SUPPORT_NETWORK_WIFI_
NETWORK_WPA_DIR:=$(RSMODULE_DIR)/network/interface/wpa_supplicant
CFLAGS += -I$(NETWORK_WPA_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_WPA_DIR)/*.cpp)
endif

# include network-module wifi wifimanage
ifeq ($(CONFIG_NETWORK_WIFI_SUPPORT_NT98566), y)
CFLAGS += -D_SUPPORT_NETWORK_WIFI_56X_
NETWORK_WIFI_DIR:=$(RSMODULE_DIR)/network/wifi
CFLAGS += -I$(NETWORK_WIFI_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_WIFI_DIR)/*.cpp)
endif

# include voicebroadcast voicebroadcast
ifeq ($(CONFIG_NETWORK_WIFI_SUPPORT_NT98566), y)
CFLAGS += -D_SUPPORT_SYSTEM_VOICEBROADCAST_
VOICE_BROAD_CAST_DIR:=$(RSMODULE_DIR)/voicebroadcast
CFLAGS += -I$(VOICE_BROAD_CAST_DIR)/include
PROJECT_SRC += $(wildcard $(VOICE_BROAD_CAST_DIR)/*.cpp)
endif

# network-eventpush
ifeq ($(SUPPORT_EVENTPUSH),y)
EVENTPUSH_DIR:=$(RSMODULE_DIR)/network/eventpush
CFLAGS+=-I$(EVENTPUSH_DIR)/include
PROJECT_SRC += $(wildcard $(EVENTPUSH_DIR)/*.cpp)
endif

# include network-module ntp
NETWORK_NTP_DIR:=$(RSMODULE_DIR)/network/ntp
CFLAGS += -I$(NETWORK_NTP_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_NTP_DIR)/*.cpp)

# include network-module tutk_push
ifeq ($(CONFIG_NETWORK_TUTKPUSH_SUPPORT), y)
NETWORK_TUTKPUSH_DIR:=$(RSMODULE_DIR)/network/tutk_push
CFLAGS += -I$(NETWORK_TUTKPUSH_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_TUTKPUSH_DIR)/*.cpp)
endif

# include network-module rs_push
ifeq ($(CONFIG_NETWORK_RSPUSH_SUPPORT), y)
CFLAGS += -D_SUPPORT_RSPUSH_
NETWORK_RSPUSH_DIR:=$(RSMODULE_DIR)/network/rs_push
CFLAGS += -I$(NETWORK_RSPUSH_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_RSPUSH_DIR)/*.cpp)
endif

# include network-module rs_p2p
ifeq ($(CONFIG_RS_P2P_SUPPORT), y)
CFLAGS += -D_SUPPORT_RSP2P_
NETWORK_RSP2P_DIR:=$(RSMODULE_DIR)/network/rs_p2p
CFLAGS += -I$(NETWORK_RSP2P_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_RSP2P_DIR)/*.cpp)
endif

# include network-module simple_server
ifneq ($(CHIP), SC335X_16M)
NETWORK_SIMPLESERVER_DIR:=$(RSMODULE_DIR)/network/simple_server
CFLAGS += -I$(NETWORK_SIMPLESERVER_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_SIMPLESERVER_DIR)/*.cpp)
endif
# include network-module snmp
ifeq ($(CONFIG_NETWORK_SNMP_SUPPORT), y)
CFLAGS += -D_SUPPORT_SNMPD_
NETWORK_SNMP_DIR:=$(RSMODULE_DIR)/network/snmp
CFLAGS += -I$(NETWORK_SNMP_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_SNMP_DIR)/*.cpp)
endif

# include network-module upnp_client
ifeq ($(CONFIG_NETWORK_UPNP_SUPPORT), y)
CFLAGS += -D_SUPPORT_UPNP_
NETWORK_UPNP_DIR:=$(RSMODULE_DIR)/network/upnp_client
CFLAGS += -I$(NETWORK_UPNP_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_UPNP_DIR)/*.cpp)
endif

# include network-module urmethttp
ifeq ($(CONFIG_URMETHTTP_SUPPORT), y)
CFLAGS += -D_SUPPORT_URMETHTTP_
NETWORK_URMETHTTP_DIR:=$(RSMODULE_DIR)/network/urmethttp
CFLAGS += -I$(NETWORK_URMETHTTP_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_URMETHTTP_DIR)/*.cpp)
endif

# include network-module rtmp
ifeq ($(CONFIG_NETWORK_RTMP_SUPPORT), y)
CFLAGS += -D_SUPPORT_RTMP_
NETWORK_RTMP_DIR:=$(RSMODULE_DIR)/network/rtmp
CFLAGS += -I$(NETWORK_RTMP_DIR)/include
PROJECT_SRC += $(wildcard $(NETWORK_RTMP_DIR)/*.cpp)
endif

# include network-module IEEE802.1X
ifeq ($(CONFIG_NETWORK_IEEE8021X_SUPPORT), y)
CFLAGS += -D_SUPPORT_NETWORK_IEEE8021X_
endif

# include osd_twinkle
ifeq ($(CONFIG_DEVICE_OSDTWINKLE_SUPPORT), y)
CFLAGS += -D_SUPPORT_OSD_TWINKLE_
OSDTWINKLE_DIR:=$(RSMODULE_DIR)/osd_twinkle
CFLAGS += -I$(OSDTWINKLE_DIR)/include
PROJECT_SRC += $(wildcard $(OSDTWINKLE_DIR)/*.cpp)
endif

# include parameter
ifeq ($(CONFIG_NEED_CONVERT_STRUCT_PARAM), y)
PARAMETER_DIR:=$(RSMODULE_DIR)/parameter
CFLAGS += -I$(PARAMETER_DIR)/include
PROJECT_SRC += $(wildcard $(PARAMETER_DIR)/*.cpp)
endif

# include rsapplyparams
RSAPPLYPARAMS_DIR:=$(RSMODULE_DIR)/rsapplyparams
CFLAGS += -I$(RSAPPLYPARAMS_DIR)/include
PROJECT_SRC += $(wildcard $(RSAPPLYPARAMS_DIR)/*.cpp)

# include new_json_param_manage
NEW_PARAMETER_DIR:=$(RSMODULE_DIR)/new_json_param_manage
CFLAGS += -I$(NEW_PARAMETER_DIR)/include
PROJECT_SRC += $(wildcard $(NEW_PARAMETER_DIR)/*.cpp)

# include producttype
PRODUCTTYPE_DIR:=$(RSMODULE_DIR)/producttype
CFLAGS += -I$(PRODUCTTYPE_DIR)/include
PROJECT_SRC += $(wildcard $(PRODUCTTYPE_DIR)/*.cpp)

# include recordthread
RECORDMANAGER_DIR:=$(RSMODULE_DIR)/recordthread
CFLAGS += -I$(RECORDMANAGER_DIR)/include
PROJECT_SRC += $(wildcard $(RECORDMANAGER_DIR)/*.cpp)

ifeq (, $(filter $(CHIP_TYPE), CHIP_NT98566 CHIP_NT98566_F16M))
# include rsosd
RSOSD_DIR:=$(RSMODULE_DIR)/rsosd
CFLAGS += -I$(RSOSD_DIR)/include
PROJECT_SRC += $(wildcard $(RSOSD_DIR)/*.cpp $(RSOSD_DIR)/*.c)
endif

# include systime
SYS_TIME_DIR:=$(RSMODULE_DIR)/systime
CFLAGS += -I$(SYS_TIME_DIR)/include
PROJECT_SRC += $(wildcard $(SYS_TIME_DIR)/*.cpp)

# include sensor
SENSOR_MANAGE_DIR:=$(RSMODULE_DIR)/sensormanage
CFLAGS += -I$(SENSOR_MANAGE_DIR)/include
PROJECT_SRC += $(wildcard $(SENSOR_MANAGE_DIR)/*.cpp)

# include snap
ifeq ($(CONFIG_DEVICE_SNAP_SUPPORT), y)
CFLAGS += -D_SUPPORT_SNAP_
SNAP_DIR:=$(RSMODULE_DIR)/snap
CFLAGS += -I$(SNAP_DIR)/include
PROJECT_SRC += $(wildcard $(SNAP_DIR)/*.cpp)
endif

# include nethdd
ifeq ($(CONFIG_DEVICE_NETHDD_SUPPORT), y)
CFLAGS += -D_SUPPORT_NETHDD_
NAS_DIR:=$(RSMODULE_DIR)/nas
CFLAGS += -I$(NAS_DIR)/include
PROJECT_SRC += $(wildcard $(NAS_DIR)/*.cpp)
endif

# include sd/capturer
ifeq ($(CONFIG_DEVICE_SDCAPTURE_SUPPORT), y)
CFLAGS += -D_SUPPORT_SDCAPTURE_
SDCAPTURE_DIR:=$(RSMODULE_DIR)/hddcapturer
CFLAGS += -I$(SDCAPTURE_DIR)/include
PROJECT_SRC += $(wildcard $(SDCAPTURE_DIR)/*.cpp)
endif

# include motionsearch
ifeq ($(CONFIG_DEVICE_MOTIONSEARCH_SUPPORT), y)
CFLAGS += -D_SUPPORT_MOTIONSEARCH_
MOTIONSEARCH_DIR:=$(RSMODULE_DIR)/motionsearch
CFLAGS += -I$(MOTIONSEARCH_DIR)/include
PROJECT_SRC += $(wildcard $(MOTIONSEARCH_DIR)/*.cpp)
endif

#include stresstest
ifeq ($(CONFIG_STRESSTEST_SUPPORT),y)
CFLAGS += -D_SUPPORT_STRESSTEST_
STRESSTEST_DIR:=$(RSMODULE_DIR)/stresstest
CFLAGS += -I$(STRESSTEST_DIR)/include
PROJECT_SRC += $(wildcard $(STRESSTEST_DIR)/*.cpp)
endif

# include mp4
ifeq ($(CONFIG_DEVICE_VIDEO_UPLOAD_SUPPORT), y)
CFLAGS+=-I$(CORELIB_DIR)/mp4_packups
CFLAGS+=-I$(CORELIB_DIR)/avi
MP4_DIR:=$(RSMODULE_DIR)/mp4
CFLAGS += -I$(MP4_DIR)/include
PROJECT_SRC += $(wildcard $(MP4_DIR)/*.cpp)
endif

# include upgrade
UPGRADE_DIR:=$(RSMODULE_DIR)/upgrade
CFLAGS += -I$(UPGRADE_DIR)/include
PROJECT_SRC += $(wildcard $(UPGRADE_DIR)/*.cpp)

# include watchdog
WATCHDOG_DIR:=$(RSMODULE_DIR)/watchdog
CFLAGS += -I$(WATCHDOG_DIR)/include
PROJECT_SRC += $(wildcard $(WATCHDOG_DIR)/*.cpp)

DOMETOP_DIR:=$(RSMODULE_DIR)/dome
#---ctrl
DOMECTRL_MODE_DIR:=$(RSMODULE_DIR)/dome/ctrl
DOMEPROJECT_SRC += $(wildcard $(DOMECTRL_MODE_DIR)/*.cpp)
CFLAGS+=-I$(DOMECTRL_MODE_DIR)
#---external
EXTERNAL_MODE_DIR=$(DOMETOP_DIR)/external
DOMEPROJECT_SRC += $(wildcard $(EXTERNAL_MODE_DIR)/*.cpp)
CFLAGS+=-I$(EXTERNAL_MODE_DIR)

# include dome
ifeq ($(CONFIG_DEVICE_RSDOME_SUPPORT), y)
CFLAGS += -D__RS_DOME__
#---domecommon
COMMON_MODE_DIR=$(DOMETOP_DIR)/common
DOMEPROJECT_SRC += $(wildcard $(COMMON_MODE_DIR)/*.cpp)
CFLAGS+=-I$(COMMON_MODE_DIR)
#---debug
DEBUG_MODE_DIR=$(DOMETOP_DIR)/debug
DOMEPROJECT_SRC += $(wildcard $(DEBUG_MODE_DIR)/*.cpp)
CFLAGS+=-I$(DEBUG_MODE_DIR)
#---detail
DETAIL_MODE_DIR=$(DOMETOP_DIR)/detail
DETAIL_MODE_INC=$(DETAIL_MODE_DIR)/include
DETAIL_DATAMAP_MODE_INC=$(DETAIL_MODE_DIR)/datamap
DETAIL_COMFUNC_MODE_INC=$(DETAIL_MODE_DIR)/comfunc/include
ifeq ( ,$(filter $(CHIP),SC335X_16M))
DOMEPROJECT_SRC += $(wildcard $(DETAIL_MODE_DIR)/comfunc/*.cpp)
endif
DOMEPROJECT_SRC += $(wildcard $(DETAIL_MODE_DIR)/datamap/*.cpp)
DOMEPROJECT_SRC += $(wildcard $(DETAIL_MODE_DIR)/*.cpp)
CFLAGS+=-I$(DETAIL_MODE_INC)
CFLAGS+=-I$(DETAIL_DATAMAP_MODE_INC)
CFLAGS+=-I$(DETAIL_COMFUNC_MODE_INC)
#---interface
INTERFACE_MODE_DIR=$(DOMETOP_DIR)/interface
DOMEPROJECT_SRC += $(wildcard $(INTERFACE_MODE_DIR)/*.cpp)
CFLAGS+=-I$(INTERFACE_MODE_DIR)
#---iris
IRIS_MODE_DIR=$(DOMETOP_DIR)/iris
DOMEPROJECT_SRC += $(wildcard $(IRIS_MODE_DIR)/*.cpp)
CFLAGS+=-I$(IRIS_MODE_DIR)
#---irled
IRLED_MODE_DIR=$(DOMETOP_DIR)/irled
DOMEPROJECT_SRC += $(wildcard $(IRLED_MODE_DIR)/*.cpp)
CFLAGS+=-I$(IRLED_MODE_DIR)
#---lens
LENS_MODE_DIR=$(DOMETOP_DIR)/lens
DOMEPROJECT_SRC += $(wildcard $(LENS_MODE_DIR)/*.cpp)
CFLAGS+=-I$(LENS_MODE_DIR)
#---af
AF_MODE_DIR=$(DOMETOP_DIR)/lens/af
DOMEPROJECT_SRC += $(wildcard $(AF_MODE_DIR)/*.cpp)
CFLAGS+=-I$(AF_MODE_DIR)
#---df
ifeq ( ,$(fileter $(CHIP),SC335X_16M))
DF_MODE_DIR=$(DOMETOP_DIR)/lens/df
DOMEPROJECT_SRC += $(wildcard $(DF_MODE_DIR)/*.cpp)
CFLAGS+=-I$(DF_MODE_DIR)
endif
#---ptz
PTZ_MODE_DIR=$(DOMETOP_DIR)/ptz
DOMEPROJECT_SRC += $(wildcard $(PTZ_MODE_DIR)/*.cpp)
CFLAGS+=-I$(PTZ_MODE_DIR)
#---protocol_tool
MCU_MODE_DIR=$(DOMETOP_DIR)/ptz/mcu
MCU_MODE_INC=$(MCU_MODE_DIR)/include
DOMEPROJECT_SRC += $(wildcard $(MCU_MODE_DIR)/*.cpp)
CFLAGS+=-I$(MCU_MODE_INC)

ifeq ( ,$(fileter $(CHIP),SC335X_16M))
NOMCU_MODE_DIR=$(DOMETOP_DIR)/ptz/nomcu
NOMCU_MODE_INC=$(DOMETOP_DIR)/ptz/nomcu/ms41908m/include
DOMEPROJECT_SRC += $(wildcard $(NOMCU_MODE_DIR)/*.cpp)
DOMEPROJECT_SRC += $(wildcard $(NOMCU_MODE_DIR)/ms41908m/*.cpp)
CFLAGS+=-I$(NOMCU_MODE_DIR)
CFLAGS+=-I$(NOMCU_MODE_INC)
endif
#---mcuupgrade
UPGRADE_MODE_DIR=$(DOMETOP_DIR)/upgrade/withmcu
DOMEPROJECT_SRC += $(wildcard $(UPGRADE_MODE_DIR)/*.cpp)
CFLAGS+=-I$(UPGRADE_MODE_DIR)
#---ptztrack
PTZTRACK_MODE_DIR=$(DOMETOP_DIR)/track
DOMEPROJECT_SRC += $(wildcard $(PTZTRACK_MODE_DIR)/*.cpp)
CFLAGS+=-I$(PTZTRACK_MODE_DIR)
endif

# ax isp
ifneq (, $(filter $(LIB_TYPE), lib_gnueabihf-7.5.0))
AX_ISP_DIR=$(RSMODULE_DIR)/ax_isp
CFLAGS += -I$(AX_ISP_DIR)/include
PROJECT_SRC += $(wildcard $(AX_ISP_DIR)/*.cpp)
endif

#ax iris
ifneq (, $(filter $(LIB_TYPE), lib_gnueabihf-7.5.0))
AX_IRIS_DIR=$(RSMODULE_DIR)/ax_iris
CFLAGS += -I$(AX_IRIS_DIR)/include
PROJECT_SRC += $(wildcard $(AX_IRIS_DIR)/*.cpp)
endif

ifeq ($(CONFIG_RSP2P_PROCESS_MODE_SUPPORT), y)
PROJECT_SRC +=$(RSP2P_SRC_DIR)/rs_p2p/p2p/turn/turn_handler.cpp
PROJECT_SRC +=$(RSP2P_SRC_DIR)/rs_p2p/p2p/stun/stun_handler.cpp
PROJECT_SRC +=$(RSP2P_SRC_DIR)/rs_p2p/p2p/p2p_handler.cpp
PROJECT_SRC +=$(RSP2P_SRC_DIR)/rs_p2p/online/message_handler.cpp
PROJECT_SRC +=$(RSP2P_SRC_DIR)/rs_p2p/domain_search/domain_search.cpp
PROJECT_SRC +=$(RSP2P_SRC_DIR)/rs_p2p/online/online.cpp
endif

# devhal_impl
DEV_HAL_IMPL_DIR=$(RSMODULE_DIR)/devhal_impl
CFLAGS += -I$(DEV_HAL_IMPL_DIR)/include
PROJECT_SRC += $(wildcard $(DEV_HAL_IMPL_DIR)/*.cpp)

#sysmemwatcher
ifeq ($(SUPPORT_SYSTEM_MEM_WATCHER), y)
MEM_WATCHER_DIR=$(RSMODULE_DIR)/sysmemwatcher
CFLAGS += -I$(MEM_WATCHER_DIR)/include
PROJECT_SRC += $(wildcard $(MEM_WATCHER_DIR)/*.cpp)
endif

#2D privacyzone change
ifeq ($(SUPPORT_2D_PRIVACYZONE_CHANGE), y)
2D_PRRVACYZONE_DIR=$(RSMODULE_DIR)/privacyzone
CFLAGS += -I$(2D_PRRVACYZONE_DIR)/include
PROJECT_SRC += $(wildcard $(2D_PRRVACYZONE_DIR)/*.cpp)
endif

# rs cloud
ifeq ($(SUPPORT_RS_CLOUD), y)
CFLAGS += -D_SUPPORT_RS_CLOUD_
CFLAGS += -DCLOUD_USE_MMSG
CFLAGS += -I$(OPENSOURCE_COMPONENT_FMT_PATH)/$(OSC_FMT)
CFLAGS += -I$(CORELIB_DIR)/headeronly_lib/cloud_pro
CFLAGS += -I$(CORELIB_DIR)/headeronly_lib/cloud_pro/domain_search
PROJECT_SRC += $(wildcard $(CORELIB_DIR)/headeronly_lib/cloud_pro/*.cpp)
PROJECT_SRC += $(wildcard $(CORELIB_DIR)/headeronly_lib/cloud_pro/domain_search/*.cpp)

NETWORK_RS_CLOUD_APP_DIR:=$(RSMODULE_DIR)/network/rs_cloud_app
# include rs_cloud
RS_CLOUD_APP_RS_CLOUD_DIR:=$(NETWORK_RS_CLOUD_APP_DIR)/rs_cloud
CFLAGS += -I$(RS_CLOUD_APP_RS_CLOUD_DIR)/include
PROJECT_SRC += $(wildcard $(RS_CLOUD_APP_RS_CLOUD_DIR)/*.cpp)
# include rs_api
RS_CLOUD_APP_RS_API_DIR:=$(NETWORK_RS_CLOUD_APP_DIR)/rs_api
CFLAGS += -I$(RS_CLOUD_APP_RS_API_DIR)/include
PROJECT_SRC += $(wildcard $(RS_CLOUD_APP_RS_API_DIR)/*.cpp)
# include rs_msg_push
RS_CLOUD_APP_RS_MSG_PUSH_DIR:=$(NETWORK_RS_CLOUD_APP_DIR)/rs_msg_push
CFLAGS += -I$(RS_CLOUD_APP_RS_MSG_PUSH_DIR)/include
PROJECT_SRC += $(wildcard $(RS_CLOUD_APP_RS_MSG_PUSH_DIR)/*.cpp)
# include rs_scene_manage
RS_CLOUD_APP_RS_SCENE_MANAGE_DIR:=$(NETWORK_RS_CLOUD_APP_DIR)/rs_scene_manage
CFLAGS += -I$(RS_CLOUD_APP_RS_SCENE_MANAGE_DIR)/include
PROJECT_SRC += $(wildcard $(RS_CLOUD_APP_RS_SCENE_MANAGE_DIR)/*.cpp)
endif

# stream thumbnail
ifeq ($(CONFIG_STREAM_THUMBNAIL_SUPPORT), y)
CFLAGS += -D_SUPPORT_STREAM_THUMBNAIL_
THUMBNAIL_DIR:=$(RSMODULE_DIR)/thumbnail
CFLAGS += -I$(THUMBNAIL_DIR)/include
PROJECT_SRC += $(wildcard $(THUMBNAIL_DIR)/*.cpp)
endif

# combined alarm
ifeq ($(CONFIG_COMBINED_ALARM_SUPPORT), y)
CFLAGS += -D_SUPPORT_COMBINED_ALARM_
endif

ifeq ($(CONFIG_SYSTEM_LULLABY_SUPPORT), y)
CFLAGS += -D_SUPPORT_SYSTEM_LULLABY_
LULLABY_DIR:=$(RSMODULE_DIR)/lullaby
CFLAGS += -I$(LULLABY_DIR)/include
PROJECT_SRC += $(wildcard $(LULLABY_DIR)/*.cpp)
endif

# include module led
ifeq ($(CONFIG_DEVICE_LEDSTATUS_SUPPORT), y)
CFLAGS += -D_SUPPORT_DEVICE_LEDSTATUS_
LED_DIR:=$(RSMODULE_DIR)/led
CFLAGS += -I$(LED_DIR)/include
PROJECT_SRC += $(wildcard $(LED_DIR)/*.cpp)
endif

ifeq ($(CONFIG_DEVICE_PTZ_SUPPORT), y)
CFLAGS += -D_SUPPORT_DEVICE_PTZ_CONSUMER_
PTZ_CONSUMER_DIR:=$(RSMODULE_DIR)/ptz_consumer
CFLAGS += -I$(PTZ_CONSUMER_DIR)/include
PROJECT_SRC += $(wildcard $(PTZ_CONSUMER_DIR)/*.cpp)
endif

EVENT_FUNC_DIR:=$(RSMODULE_DIR)/event
CFLAGS += -I$(EVENT_FUNC_DIR)/include
PROJECT_SRC += $(wildcard $(EVENT_FUNC_DIR)/*.cpp)

#rtsp metadata stream
ifeq ($(CONFIG_RTSP_METADATA_STREAM), y)
CFLAGS += -D_SUPPORT_RTSP_METADATA_STREAM_
endif

#auto aintenance
ifeq ($(CONFIG_AUTO_MAINTENANCE_SUPPORT), y)
CFLAGS += -D_SUPPORT_AUTO_MAINTENANCE_
AUTO_MAINTENANCE_DIR:=$(RSMODULE_DIR)/automaintenance
CFLAGS += -I$(AUTO_MAINTENANCE_DIR)/include
PROJECT_SRC += $(wildcard $(AUTO_MAINTENANCE_DIR)/*.cpp)
endif

# include module doorbell
DOORBELL_DIR:=$(RSMODULE_DIR)/doorbell
CFLAGS += -I$(DOORBELL_DIR)/include
PROJECT_SRC += $(wildcard $(DOORBELL_DIR)/*.cpp)

# product_category_manage
PRODUCT_CATEGORY_MANAGE_DIR=$(RSMODULE_DIR)/product_category_manage
CFLAGS += -I$(PRODUCT_CATEGORY_MANAGE_DIR)/include
PROJECT_SRC += $(wildcard $(PRODUCT_CATEGORY_MANAGE_DIR)/*.cpp)

# optee
ifeq ($(SUPPORT_OPTEE_SECURE_STORAGE), y)
CFLAGS += -D_SUPPORT_OPTEE_SECURE_STORAGE_
OPTEE_DIR:=$(RSMODULE_DIR)/optee
CFLAGS += -I$(OPTEE_DIR)/include
PROJECT_SRC += $(wildcard $(OPTEE_DIR)/*.cpp)
endif

AUDIOPLAY_USER_DIR:=$(RSMODULE_DIR)/audioplay_user
CFLAGS += -I$(AUDIOPLAY_USER_DIR)/include
PROJECT_SRC += $(wildcard $(AUDIOPLAY_USER_DIR)/*.cpp)

# zbar qrcode
ifeq ($(SUPPORT_ZBAR_QRCODE), y)
CFLAGS += -D_SUPPORT_ZBAR_QRCODE_
QRCIDE_DETECT_DIR:=$(RSMODULE_DIR)/qrcorde_detect
CFLAGS += -I$(QRCIDE_DETECT_DIR)/include
PROJECT_SRC += $(wildcard $(QRCIDE_DETECT_DIR)/*.cpp)
endif

# nfc
ifeq ($(SUPPORT_NFC), y)
CFLAGS += -D_SUPPORT_NFC_
NFC_DIR:=$(RSMODULE_DIR)/nfc
CFLAGS += -I$(NFC_DIR)/include
PROJECT_SRC += $(wildcard $(NFC_DIR)/*.cpp)
endif

include ./Make.linux
include ./Packet.linux
