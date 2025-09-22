/*************************************************************
  File name:commonenum.h
  Author:wz gx
  Date:
  Description:      
*************************************************************/
#ifndef _COMMON_ENUM_H_
#define _COMMON_ENUM_H_


 
typedef enum audio_bitrate_e_
{
    AudioBR_64k,
    AudioBR_MAX
} Audio_Bitrate_E;

 
typedef enum _rc_type_e_
{
    CONST_BITRATE,
    VARY_BITRATE,
    FIXQP_BITRATE,
    INVAILD_BIRATE
} RcType_E;

 
typedef enum _week_e_
{
    WK_SUNDAY = 0,
    WK_MONDAY,
    WK_TUESDAY,
    WK_WEDNESDAY,
    WK_THURSDAY,
    WK_FRIDAY,
    WK_SATURDAY
} Week_E;

typedef enum _wireless_net_mode_e_
{
    WIRELESS_DHCP = 0,
    WIRELESS_STATIC,
    WIRELESS_AUTO,
    WIRELESSMODE_MAX,
} WirelesNetMode_E;

typedef enum _wireless_net_flag_e_
{
    WIRELESS_NONE = 0,
    WIRELESS_CLIENT,
    WIRELESS_P2P,
    WIRELESSFLAG_MAX,
} WirelesNetFlag_E;

typedef enum _net3G_mode_e_
{
    WCDMA = 0,
    EVDO = 1,
} Net3GMode_E;

 
typedef enum _https_file_e_
{
    HTTPS_CA_PEM,
    HTTPS_KEY_PEM,
    HTTPS_MAX
} https_File_E;

 
typedef enum _record_type_e_
{
    RT_MANUAL,
    RT_NORMAL,
    RT_ALARM,
    RT_MOTION,
    RT_IO,
    RT_SMART,
    RT_SMART_PEA,
    RT_SMART_AVD,
    RT_SMART_OSC,
    RT_ALL,
    RT_INVALID
} RecordType_E;

 
typedef enum _SEARCH_RESULT_E
{
    SRFS_NONE,
    SRFS_ALARM,
    SRFS_NORMAL,
    SRFS_BOTH
} SEARCH_RESULT_E;

typedef enum _alarm_type_e_
{
    ALARM_MOTION = 0,
    ALARM_IO = 1,
    ALARM_PEALINE = 2,
    ALARM_AVD = 3,
    ALARM_OSC = 4,
    ALARM_OD = 5,
    ALARM_PEAAREA = 6,
    ALARM_PD = 7,
    ALARM_FD = 8,
    ALARM_CC = 9,
    ALARM_INT_MANAGE = 10,
    ALARM_MOTION_PIR = 11,
    ALARM_NORMAL_RECORD = 12,
    ALARM_FLOOD_LIGHT = 13,
    ALARM_OFFLINE = 14,
    ALARM_SOUND_DETECTION = 15,
    ALARM_HDD_STATUS = 16,
    ALARM_FD_ATRRIBUTE = 17,
    ALARM_ENFORCER_LIGHT = 18,
    ALARM_CD = 19,
    ALARM_QD = 20,
    ALARM_FR = 21,
    ALARM_LPD = 22,
    ALARM_LPR = 23,
    ALARM_RSD = 24,
    ALARM_FIREDETECTION = 25,
    ALARM_MEASURE = 26,
    ALARM_INTRUSION = 27,
    ALARM_REGIONENTRANCE = 28,
    ALARM_REGIONEXITING = 29,
    ALARM_REPORT_MOTION = 30,
    ALARM_COMBINED = 31,
    ALARM_MULTITYPE = 32,
    ALARM_MAX,
} AlarmType_E;


typedef enum _sub_alarm_type_e_
{
    SUB_ALARM_PERSON,
    SUB_ALARM_VEHICLE,
    SUB_ALARM_NONMOTOR,
    SUB_ALARM_MAX,
} SubAlarmType_E;

typedef enum _language_e_
{
    LANGUAGE_CHINESE = 0,        
    LANGUAGE_CHINESECOMPLEX = 1, 
    LANGUAGE_CZECH = 2,          
    LANGUAGE_DANISH = 3,         
    LANGUAGE_ENGLISH = 4,        
    LANGUAGE_FINNISH = 5,        
    LANGUAGE_FRENCH = 6,         
    LANGUAGE_GERMAN = 7,         
    LANGUAGE_GREEK = 8,          
    LANGUAGE_HEBREW = 9,         
    LANGUAGE_HUNGARIAN = 10,     
    LANGUAGE_INTALIAN = 11,      
    LANGUAGE_JAPANESE = 12,      
    LANGUAGE_POLISH = 13,        
    LANGUAGE_PORTUGUESE = 14,    
    LANGUAGE_RUSSIAN = 15,       
    LANGUAGE_SPANISH = 16,       
    LANGUAGE_THAI = 17,          
    LANGUAGE_SLOVENIA = 18,      
    LANGUAGE_ROMANIAN = 19,      
    LANGUAGE_BULGARIAN = 20,     
    LANGUAGE_ARABIC = 21,        
    LANGUAGE_HINDI = 22,         
    LANGUAGE_VIETNAM = 23,       
    LANGUAGE_HOLLAND = 24,       
    LANGUAGE_TURKEY = 25,        
    LANGUAGE_PERSION = 26,       
    LANGUAGE_SVENSKA = 27,       
    LANGUAGE_KOREAN = 28,        
    LANGUAGE_INDONESIA = 29,     
    LANGUAGE_BRAZILE = 30,       
    LANGUAGE_FLEMISH = 31,       
    LANGUAGE_UKRAINIAN = 32,     
    LANGUAGE_SLOVAK = 33,        
    LANGUAGE_MAX,
} Language_E;

typedef enum _ddns_type_e_
{
    MYQSEE = 0,
    LTSCCTV,
    SYSTEMPORT,
    DDNS_3322,
    DYNDNS,
    EASTERNDNS = 5,
    NEWDDNS,
    NIGHTOWLDVR,
    LOREXDDNS,
    SMARTCONTROLDNS,
    KGUARD_ORG = 10, /* --10-- */
    ZSH,
    NO_IP,
    FREEDNS,
    CHANGEIP,
    DNSEXIT = 15,
    GREATEKDDNS,
    SWANNDVR,
    SECUREYE,
    HI_VIEW,
    BOLIDEDDNS = 20,
    LOOKMAN,
    FLIRDDNS,
    URMETDDNS,
    PROTECTRONDDNS,
    COPBR = 25,
    WINCO,
    IU_EYE,
    WINCO2, 
    SKYDDNS,
    PDVRDDNS = 30,
    DVRDDNS,
    ONEDVR,
    INOXDVR,
    CAMKEEPER,
    SISCQ = 35,
    IMAGEVOX_DDNS,
    LEGRAND_DDNS,
    GTC_EYE,
    EURODDNS,
    EZDDNS = 40,
    IPCCTV,
    LGDDNS,
    LUXVISION_DDNS,
    URMETDDNS2,
    ACCESS = 45,
    CJHV_DDNS, 
    SUM_IPOLIS,
    LAVIEWDDNS,
    ZIP_DDNS,
    SUNELL_DDNS = 50,
    EVERFOCUS_DDNS,
    LUXDDNS,
    LIVEZON_DDNS,
    VISIOTECH_DDNS,
    SPECO_DDNS = 55,
    PINETRON_DDNS,
    LILINDDNS,
    DDNS_MAX
} DdnsType_E;


typedef enum _mainboard_series_e_
{
    MB_SERIES_NONE,
    MB_SERIES_A = 1,  
    MB_SERIES_B,
    MB_SERIES_MAX,
} MainBoardSeries_E;

 
typedef enum _swtich_e_
{
    SWITCH_OFF,
    SWITCH_ON,
    SWITCH_INVALID
} SWITCH_E;

 
typedef enum _profile_level_e_
{
    PL_BASELINE,
    PL_MAINPROFILE,
    PL_HIGHPROFILE,
} ProfileLevel_E;

typedef enum _picture_type_E
{
    PIC_BITMAP,
    PIC_GIF,
    PIC_PNG,
    PIC_UNKNOWN,
} PICTURE_TYPE_E;

/* ShutterSpeed */
typedef enum _shutter_speed_e_
{
    Shutter_Speed_1_5 = 0,
    Shutter_Speed_1_8,
    Shutter_Speed_1_15,
    Shutter_Speed_1_25,
    Shutter_Speed_1_30,
    Shutter_Speed_1_50 = 5,
    Shutter_Speed_1_60,
    Shutter_Speed_1_100,
    Shutter_Speed_1_120,
    Shutter_Speed_1_150,
    Shutter_Speed_1_180 = 10,
    Shutter_Speed_1_200,
    Shutter_Speed_1_240,
    Shutter_Speed_1_250,
    Shutter_Speed_1_300,
    Shutter_Speed_1_360 = 15,
    Shutter_Speed_1_480,
    Shutter_Speed_1_500,
    Shutter_Speed_1_600,
    Shutter_Speed_1_700,
    Shutter_Speed_1_1000 = 20,
    Shutter_Speed_1_1500,
    Shutter_Speed_1_2500,
    Shutter_Speed_1_5000,
    Shutter_Speed_1_10000,
    Shutter_Speed_1_12000 = 25,
    Shutter_Speed_1_20000,
    Shutter_Speed_1_100000,
    Shutter_Speed_1_2,
    Shutter_Speed_flickerless,
    Shutter_Speed_MAX
} SHUTTER_SPEED_E;

 
const unsigned int ExposureTime[Shutter_Speed_MAX] =
    {
        200000, /*1/5*/
        125000, /*1/8*/
        66667,  /*1/15*/
        40000,  /*1/25*/
        33333,  /*1/30*/
        20000,  /*1/50*/
        16667,  /*1/60*/
        10000,  /*1/100*/
        8333,   /*1/120*/
        6667,   /*1/150*/
        5556,   /*1/180*/
        5000,   /*1/200*/
        4167,   /*1/240*/
        4000,   /*1/250*/
        3333,   /*1/300*/
        2778,   /*1/360*/
        2083,   /*1/480*/
        2000,   /*1/500*/
        1667,   /*1/600*/
        1429,   /*1/700*/
        1000,   /*1/1000*/
        667,    /*1/1500*/
        400,    /*1/2500*/
        200,    /*1/5000*/
        100,    /*1/10000*/
        83,     /*1/12000*/
        50,     /*1/20000*/
        10,     /*1/100000*/
        500000, /*1/2*/
        125000, /*flickerless*/
};

typedef enum user_right_e
{
    RIGHT_PARAM = 1,
    RIGHT_STORAGE = 2,
    RIGHT_LOGIN = 4,
    RIGHT_MAINTAIN = 8,
    RIGHT_LOG = 16,
    RIGHT_PTZ = 32,
    RIGHT_CURISE = 64,
    RIGHT_PLAYBACK = 128,
    RIGHT_BACKUP = 256,
    RIGHT_AUDIO = 512,
    RIGHT_MAX = 1024,
} UserRight_E; 

 
typedef enum _net_protocol_e_
{
    PROTOCOL_RS = 0x01,
    PROTOCOL_ONVIF = 0x02,
    PROTOCOL_GB28181 = 0x04,
} NetProtocol_E;

typedef enum _p2p_type_e_
{
    P2P_INVALID,
    P2P_LOREX,
    P2P_LANG_TAO,  
    P2P_TUTK,      
    P2P_KGUARD,
    P2P_T2U,           
    P2P_SECUREYE_T2U,/*SecurEye P2P*/
    P2P_SHANG_YUN,     
    P2P_RST_TUTK,
} P2pType_E;

typedef enum _push_type_e_
{
    PUSH_INVALID = 0,
    PUSH_BAIDU = 1,  
    PUSH_TUTK = 2,   
    PUSH_VV = 3,
    PUSH_AL = 5,  
    PUSH_TUTK_NEW = 6,
    PUSH_MAX
} P2pPushType_E;

 
typedef enum _KEYBACKUP_TYPE_E
{
    KEYTYPE_MAINBOARDNAME = 0,
    KEYTYPE_PASSWORD,
    KEYTYPE_SERIALNUMBER,
    KEYTYPE_PROUUCTTYPE,
    KEYTYPE_DEVICETYPE,
    KEYTYPE_DEVICENAME,
    KEYTYPE_CUSTOMTYPE,
    KEYTYPE_FUNCTIONCODE,
    KEYTYPE_SUPPORTFOURHDDDISK,
    KEYTYPE_LANGUAGECONFIG,
    KEYTYPE_LANGUAGE,
    KEYTYPE_SERIALNUMBEREX,
    KEYTYPE_PRODUCTCODE,
    KEYTYPE_VIDEOFORMAT,
    KEYTYPE_ANGLEROTATION,
    KEYTYPE_ALARMOUTPUTNUM,
    KEYTYPE_ALARMINPUTNUM,
    KEYTYPE_AUDIONUM,
    KEYTYPE_POEPOWER,
    KEYTYPE_HDDGROUP,
    KEYTYPE_ESATAENABLE,
    KEYTYPE_MINFOACLLENGTH,
    KEYTYPE_MAXFOACLLENGTH,
    KEYTYPE_KSAIINTELLIGENT,
    KEYTYPE_MAX
} KEYBACKUP_TYPE_E;

typedef enum _font_type_e_
{
    FONT_12x12,
    FONT_16x16,
    FONT_24x24,
    FONT_TYPE_MAX,
} FontType_E;

 
typedef enum _REC_SEARCH_TYPE_E
{
    REC_SEARCH_SET = 0,
    REC_SEARCH_BACKWARD,
    REC_SEARCH_END,
    REC_SEARCH_FORWARD,
} REC_SEARCH_TYPE_E;

 
typedef enum _FocusFunc_type_e_
{
    FOCUS_ZOOM_IN = 0, /*zoom in*/
    FOCUS_ZOOM_OUT,    /*zoom out*/
    FOCUS_NEAR,        /*Focus*/
    FOCUS_FAR,
    FOCUS_SETPRESET,    
    FOCUS_CLEARPRESET,  
    FOCUS_CALLRESET,
    FOCUS_AUTOFOCUS,  
    FOCUS_ZOOMPOSITION,
    FOCUS_FOCUSPOSITION,
    FOCUS_ZOOMMOVE,
    FOCUS_FOCUSMOVE,
    FOCUS_REFREASH, 
    FOCUS_DOING,    
    FOCUS_CALIBRATION,
    FOCUS_MAX,
} FocusFunc_TYPE_E;

 
typedef enum _Function_to_bit_index_e_
{
    FUNC_REC_BITINDEX = 0,     
    FUNC_INTELL_BITINDEX,      
    FUNC_REFACT_BITINDEX,      
    FUNC_DUAL_BITINDEX,        
    FUNC_FOCUS_BITINDEX,       
    FUNC_IPV6_BITINDEX = 5,    
    FUNC_NTSCFORMAT_BITINDEX,  
    FUNC_IRIS_BITINDEX,        
    FUNC_KEYBOARD_BITINDEX,    
    FUNC_JPEG_BITINDEX,        
    FUNC_AREA_ENCODE = 10,     
    FUNC_USE_RES_2M,           
    FUNC_USE_PARAM_CONTROL,    
    FUNC_USE_ELECTRICITY,      
    FUNC_RESOLUTION_FISHEYE,   
    FUNC_IRCUT_ORDER = 15,     
    FUNC_AFDRIVER_TYPE,       /*AF DRIVER TYPE */
    FUNC_PTZ_VERSION,          
    FUNC_WHITE_BLACK_POINT,
    FUNC_HK_PROTOCOL,         
    FUNC_MOTION_SEARCH = 20,  
    FUNC_DL_FD,              /* DL FD */
    FUNC_IRCUT_GPIO,          
    FUNC_DF_RESMAX,           
    FUNC_NETHDD,             /* support nas aka net hdd */
    FUNC_MAX_BITINDEX = 55   /*8        7byte BOOL     
     ,           */
} FuncToBitindex_E;

 
typedef enum _FocusFuncAF_mode_e_
{
    FOCUS_AF_MODE_OFF,    
    FOCUS_AF_MODE_MANUAL, 
    FOCUS_AF_MODE_AUTO,   
    FOCUS_AF_MODE_SEMI,   
    FOCUS_AF_MODE_MAX = 4
} FocusFuncAF_MODE_E;

 
typedef enum _FocusFuncPower_mode_e_
{
    FOCUS_POWER_MODE_OFF,  
    FOCUS_POWER_MODE_POSI, 
    FOCUS_POWER_MODE_WIDE, 
    FOCUS_POWER_MODE_MAX = 3
} FocusFuncPower_MODE_E;

typedef enum
{
    SWITCH_BIT0_E = 0, // TelnetSwitch ;
    SWITCH_BIT1_E,     // SerialSwitch
} KeyParamSwitch_E;

typedef enum
{
    SAVE_PARAM_ALL = 0,
    SAVE_PARAM_NORMAL = 1,
    SAVE_PARAM_BACKUP = 2,
} SaveParamType_E;

typedef enum
{
    FLASH_PARAM_ALL = 0,
    FLASH_PARAM_NORMAL = 1,
    FLASH_PARAM_BACKUP = 2,
    FLASH_DATA_LOG = 3,
} HandleFlashType_E;

typedef enum
{
    THREAD_IRCUT = 0,
    THREAD_RTC,
    THREAD_WRITE_BUFFER,
    THREAD_MAX,
} ThreadNum;

typedef enum _CLOUD_ACTIVE_STATE_E
{
    CLOUD_ACTIVE_SUCCESS,
    CLOUD_ALREADY_ACTIVED,
    CLOUD_IS_DOING_ACTIVE,
    CLOUD_ACTIVE_TIMEOUT,
    CLOUD_ACTIVE_FAILED,
    CLOUD_ACTIVE_CONTENT_FAILED,
    CLOUD_ACTIVE_SEND_FAILED,
    CLOUD_ACTIVE_RECV_FAILED
} CLOUD_ACTIVE_STATE_E;

typedef enum
{
    IRMODE_AUTO,
    IRMODE_DAY,
    IRMODE_NIGHT,
    IRMODE_VIDEO,
    IRMODE_TRIGGER,
    IRMODE_TIMER,
    IRMODE_MAX,
} IRCUT_MODE;

typedef enum
{
    ParamType_NO,
    ParamType_Encrypt,
    ParamType_Compress,
    ParamType_EncryptCompress,
    ParamType_Max = 0XFF,
} ParamType_e;

typedef enum
{
    InvalidIP = -1,
    Ipv4Address = 0,
    Ipv6Address = 1
} IPType;

typedef enum
{
    DF_NO,
    DF_SLOW,
    DF_FAST,
    DF_MAX,
} DFType_e;

typedef enum
{
    E_INT_CONTROL_PID = 0,
    E_INT_CONTROL_LCD,
    E_INT_CONTROL_SOD,
    E_INT_CONTROL_CC,
    E_INT_CONTROL_SMD,
    E_INT_CONTROL_DLPD = 5,
    E_INT_CONTROL_DLFD,
    E_INT_CONTROL_HEATMAP,
    E_INT_CONTROL_CD,
    E_INT_CONTROL_QD,
    E_INT_CONTROL_LPD = 10, 
    E_INT_CONTROL_FR,       
    E_INT_CONTROL_MD,
    E_INT_CONTROL_OD,
    E_INT_CONTROL_INTRUSION,
    E_INT_CONTROL_REGIONENTRANCE = 15,
    E_INT_CONTROL_REGIONEXITING,
    E_INT_CONTROL_MULTITYPE, 
    E_INT_CONTROL_MAX,
    E_INT_CONTROL_NONE = 0xffffffff,
} INT_CONTROL_TYPE_E;

typedef enum
{
    INT_STAT_NORMAL = 0,
    INT_STAT_MD,
    INT_STAT_IO,
    INT_STAT_LCD,
    INT_STAT_AVD,
    INT_STAT_OSC = 5,
    INT_STAT_PID,
    INT_STAT_PD,
    INT_STAT_FD,
    INT_STAT_CC,
    INT_STAT_AD = 17, 
    INT_STAT_CD = 19,
    INT_STAT_QD = 20,
    INT_STAT_LPD = 22, 
    INT_STAT_RSD = 23, 
    INT_STAT_FIREDETECTION,
    INT_STAT_MEASURE = 25,
    INT_STAT_INTRUSION,
    INT_STAT_REGIONENTRANCE,
    INT_STAT_REGIONEXITING,
    INT_STAT_MULTITYPE, 
    INT_STAT_MAX,
    INT_STAT_SMCG = 31, /* Identification of intelligent state changed */
} INT_STATUS_TYPE_E;

// 0:motion 1:IO 2:sound 3:FD 4:AD 5:PD 6:PID 7:LCD 8:SOD 9:CC 10:CD 11:QD 12:LPD 13:RSD 14:PIR 15:OD 16:Intrusion 17:RegionEntrance 18:RegionExiting
typedef enum
{
    SUBS_MOTION = 0,
    SUBS_IO,
    SUBS_SOUND_DETECTION,
    SUBS_FD,
    SUBS_AD,
    SUBS_PD = 5,
    SUBS_PID,
    SUBS_LCD,
    SUBS_SOD,
    SUBS_CROSSCOUNT, 
    SUBS_CD = 10,
    SUBS_QD,
    SUBS_LPD,
    SUBS_RSD,
    SUBS_MOTION_PIR,
    SUBS_VIDEO_HIDE = 15, 
    SUBS_INSTRUSION,
    SUBS_REGIONENTRANCE,
    SUBS_REGIONEXITING,
    SUBS_INT_MANAGE, 
    SUBS_FIRE = 20,  
    SUBS_MEASURE,    
    SUBS_OTHERS,
    SUBS_EVENT_ALL, 
    SUBS_AI_PUSH,
    SUBS_CC = 25, 
    SUBS_HM,
    SUBS_REPORTMOTION,
    SUBS_HDDSTATUS_REGULAR,
    SUBS_FACEGROUP_REPORT,
    SUBS_PLATEGROUP_REPORT,
    SUBS_PTZ_INFO, 
    SUBS_MULTITYPE, 
    SUBS_ALL,      
    SUBS_MAX
} subscribe_type_t;

typedef enum _RS_VIDEO_FORMAT_E_
{
    RS_VIDEO_TYPE_H264, // 0
    RS_VIDEO_TYPE_AVI,
    RS_VIDEO_TYPE_MP4,
    RS_VIDEO_TYPE_H265,
    RS_VIDEO_TYPE_RMVB,
    RS_VIDEO_TYPE_MKV, // 5
    RS_VIDEO_TYPE_WMV,
    RS_VIDEO_TYPE_BUTT
} RS_VIDEO_TYPE_E;

typedef enum _AI_FUNC_SCHEDULE_TYPE_E_
{
    FD_AISCHEDULE,
    PVD_AISCHEDULE,
    PID_AISCHEDULE,
    LCD_AISCHEDULE,
    SOD_AISCHEDULE,
    CC_AISCHEDULE,
    HM_AISCHEDULE,
    CD_AISCHEDULE,
    QD_AISCHEDULE,
    LPD_AISCHEDULE,
    RSD_AISCHEDULE,
    SMD_AISCHEDULE,
    INTRUSION_AISCHEDULE,
    REGIONENTRANCE_AISCHEDULE,
    REGIONEXITING_AISCHEDULE,
    AISCHEDULE_MAX
} AIFuncScheduleType_E;

typedef enum _PTZ_CURRENT_CURISE_MODE_E_
{
    PTZ_NO_CRUISE = 0,
    PTZ_MODE_WATCH_CRUISE = 1,
    PTZ_MODE_LINE_SCAN = 2,
    PTZ_MODE_TOUR = 3,
    PTZ_MODE_PATTERN_SCAN = 4,
    PTZ_MODE_AUTOSCAN = 5,
} PtzCurrentCuriseMode_E;

typedef enum _PTZ_E_WATCH_MODE_MODE_E_
{
    PTZ_WATCH_DEFAULT_CRUISE = 0,
    PTZ_WATCH_POINT_SET = 1,
    PTZ_WATCH_LINE_SCAN = 2,
    PTZ_WATCH_TOUR = 3,
    PTZ_WATCH_PATTERN_SCAN = 4,
} PtzEWatchModeMode_E;

typedef enum _PTZLOCAL_CTRL_CMD_E_
{
    PTZLOCAL_CMD_UP = 1,
    PTZLOCAL_CMD_DOWN,
    PTZLOCAL_CMD_LEFT,
    PTZLOCAL_CMD_RIGHT,
    PTZLOCAL_CMD_UPLEFT, // 5
    PTZLOCAL_CMD_UPRIGHT,
    PTZLOCAL_CMD_DOWNLEFT,
    PTZLOCAL_CMD_DOWNRIGHT,
    PTZLOCAL_CMD_ZOOMIN,
    PTZLOCAL_CMD_ZOOMOUT, // 10
    PTZLOCAL_CMD_FOCUSNEAR,
    PTZLOCAL_CMD_FOCUSFAR,
    PTZLOCAL_CMD_IRISOPEN,
    PTZLOCAL_CMD_IRISCLOSE,
    PTZLOCAL_CMD_AUTOSCAN, // 15
    PTZLOCAL_CMD_CRUISE,

    PTZLOCAL_CMD_SETPRESET,
    PTZLOCAL_CMD_CLEARPRESET,
    PTZLOCAL_CMD_CALLPRESET,

    PTZLOCAL_CMD_AUXILIART_OPEN, // 20
    PTZLOCAL_CMD_AUXILIART_CLOSE,
    PTZLOCAL_CMD_LOCKFOCUS,
    PTZLOCAL_CMD_LINESCANSETA,
    PTZLOCAL_CMD_LINESCANSETB,
    PTZLOCAL_CMD_LINESCANSETSPEED,
    /* speed >=0 && speed <=2*/    // 25
    PTZLOCAL_CMD_LINESCANSMALLRAD, 
    PTZLOCAL_CMD_LINESCANBIGRAD,   
    PTZLOCAL_CMD_DEFAULT,
    PTZLOCAL_ZOOM_POSITION,
    PTZLOCAL_FOCUS_POSITION, // 30
    PTZLOCAL_ZOOM_MOVE,
    PTZLOCAL_FOCUS_MOVE,
    PTZLOCAL_AUTO_FOCUS,
    PTZLOCAL_AREA_FOCUS,
    PTZLOCAL_REFRESH_INFOR, // 35
    PTZLOCAL_CALIBRATION_SETTING,
    PTZLOCAL_TOUR_START,
    PTZLOCAL_TOUR_STOP,
    PTZLOCAL_PATTERN_START,
    PTZLOCAL_PATTERN_STOP, // 40
    PTZLOCAL_PATTERN_RECORD_START,
    PTZLOCAL_PATTERN_RECORD_STOP,
    PTZLOCAL_NET_OSD,
    PTZLOCAL_3D_POSITION,
    PTZLOCAL_LIGHT, // 45
    PTZLOCAL_RAIN,
    PTZLOCAL_CALCPADNUM_SETTING,
    PTZLOCAL_CMD_NEWSCENECALIB, // 48
    PTZLOCAL_PRIVACYMODE,
    PTZLOCAL_TRACE_MODE,          // 50
    PTZLOCAL_CMD_DEFCRUISE_START, // hpgmodify:__DefaultCruiseNotStop__:add3:200915
    PTZLOCAL_CMD_DEFCRUISE_STOP,  // hpgmodify:__DefaultCruiseNotStop__:add:200915
    PTZLOCAL_WATCHPOINT_ADD,      // 53  //hpgmodify:__DefaultCruiseNotStop__:add:200915
    PTZLOCAL_CMD_CHANGECRUISETIME,
    PTZLOCAL_PARAM_AUTOFOCUS, 
    PTZLOCAL_PRESETPOINT_CHANGENAME,
    PTZLOCAL_QUICKUSE_3DPOSITION,
    PTZLOCAL_QUICKUSE_AUTOFOCUS,
    PTZLOCAL_QUICKUSE_PTZRESET,
    PTZLOCAL_QUICKUSE_WATCHMODESTART,
    PTZLOCAL_QUICKUSE_WATCHMODESTOP,
    PTZLOCAL_QUICKUSE_MANUALHUMANTRACE,
    PTZLOCAL_WATCHMODE_CRUISESTART,
    PTZLOCAL_WATCHMODE_CRUISESTOP,
    PTZLOCAL_QUICKUSE_LENSRESET,
    PTZLOCAL_Count,
} PTZLOCAL_CTRL_CMD_E;

typedef enum _Feature_Calc_Result_Type_
{
    FCRT_CalcFailed = 0, 
    FCRT_Success = 1,    
    FCRT_NoFeature = 2   
} Feature_Calc_Result_Type_E;

typedef enum _Deterrence_Alarm_Type_
{
    DETERRENCE_MD = 0,
    DETERRENCE_IO,
    DETERRENCE_PIR,
    DETERRENCE_SOUND_DETECTION,
    DETERRENCE_LCD,
    DETERRENCE_SOD = 5,
    DETERRENCE_CC,
    DETERRENCE_FD,
    DETERRENCE_PD,
    DETERRENCE_PID,
    DETERRENCE_CD = 10,
    DETERRENCE_QD,
    DETERRENCE_LPD,
    DETERRENCE_RSD,
    DETERRENCE_AD,
    DETERRENCE_VT = 15,
    DETERRENCE_INTRUSION,
    DETERRENCE_REGIONENTRANCE,
    DETERRENCE_REGIONEXITING,
    DETERRENCE_FIRE,
    DETERRENCE_MEASURE = 20,
    DETERRENCE_MULTITYPE, 
    DETERRENCE_MAX,
} DeterrenceAlarm_E;

typedef enum _TUTK_STATE_
{
    TUTK_GENERALLY,
    TUTK_WAIT,
    TUTK_MAX,
} TutkState_E;


typedef enum _Custom_Param_Member_
{
    ReadOnlyparam_t_CustomType_E,  

    CameraParam_t_WdrMode_E,          
    CameraParam_t_FlickerCtrl_E,      
    CameraParam_t_GainControlMode_E,  
    CameraParam_t_ShutterMode_E,      
    CameraParam_t_ShutterSpeed_E,     
    CameraParam_t_DefogMode_E,        

    AudioParam_t_LineOutVolume_E,
    AudioParam_t_MicInVolume_E,
    AudioParam_t_Audiotype_E,  

    CloudStorageParam_t_CloudSwitch_E,  
    CloudStorageParam_t_CloudType_E,

    ColorParam_t_Hue_E,         
    ColorParam_t_Bright_E,      
    ColorParam_t_Contrast_E,    
    ColorParam_t_Saturation_E,  
    ColorParam_t_Sharpness_E,   
    ColorParam_t_Palette_E,     

    DstParam_t_StartSecond_E,   
    DstParam_t_EndSecond_E,     
    DstParam_t_StartHour_E,     
    DstParam_t_EndHour_E,       
    DstParam_t_StartDate_E,     
    DstParam_t_EndDate_E,       
    DstParam_t_StartMonth_E,    
    DstParam_t_EndMonth_E,      
    DstParam_t_StartWeek_E,     
    DstParam_t_EndWeek_E,       
    DstParam_t_StartWeekDay_E,  
    DstParam_t_EndWeekDay_E,    
    DstParam_t_DstSwitch_E,     
    DstParam_t_DstMode_E,       
    DstParam_t_HaveDstTime_E,   
    DstParam_t_OffSet_E,        

    DdnsParam_t_ServerAddr_E,  

    Func_Shield_H265_E,  

    MotionParam_t_MotionSwitch_E,  
    MotionParam_t_Sensitivity_E,
    MotionParam_t_RegionSetting_E,
    MotionParam_t_EmailLink_E,  
    MotionParam_t_SensitivityEXNight_E,

    MainStreamParam_t_Fps_E,         /*1~25(PAL), 1~30(NTSC)*/
    MainStreamParam_t_VideoType_E,    
    MainStreamParam_t_BitrateType_E,  
    MainStreamParam_t_Bitrate_E,
    MainStreamParam_t_CustomBitrate_E,  
    MainStreamParam_t_ProfileLevel_E,
    MainStreamParam_t_VideoQuality_E,    
    MainStreamParam_t_IFrameInterval_E,  
    MainStreamParam_t_Resolution_E,     /*300W/1080P/960P/720P/VGA/QVGA, Set by Resolution*/
    MainStreamParam_t_AudioSwitch_E,     
    MainStreamParam_t_BitrateMode_E,     

    AlarmStreamParam_t_Fps_E,         /*1~25(PAL), 1~30(NTSC)*/
    AlarmStreamParam_t_VideoType_E,    
    AlarmStreamParam_t_BitrateType_E,  
    AlarmStreamParam_t_Bitrate_E,
    AlarmStreamParam_t_CustomBitrate_E,  
    AlarmStreamParam_t_ProfileLevel_E,
    AlarmStreamParam_t_VideoQuality_E,    
    AlarmStreamParam_t_IFrameInterval_E,  
    AlarmStreamParam_t_Resolution_E,     /*300W/1080P/960P/720P/VGA/QVGA, Set by Resolution*/
    AlarmStreamParam_t_AudioSwitch_E,     

    SubStreamParam_t_Resolution_E,
    SubStreamParam_t_Fps_E, /*1~25(PAL)_E, 1~30(NTSC)*/
    SubStreamParam_t_VideoType_E,
    SubStreamParam_t_BitrateType_E,
    SubStreamParam_t_Bitrate_E,
    SubStreamParam_t_ProfileLevel_E,
    SubStreamParam_t_IFrameInterval_E,
    SubStreamParam_t_CustomBitrate_E,  
    SubStreamParam_t_VideoQuality_E,   
    SubStreamParam_t_AudioSwitch_E,    

    MobileStreamParam_t_Resolution_E,  
    MobileStreamParam_t_Fps_E,
    MobileStreamParam_t_VideoType_E,
    MobileStreamParam_t_VideoSwtich_E,
    MobileStreamParam_t_BitrateType_E,
    MobileStreamParam_t_Bitrate_E,
    MobileStreamParam_t_ProfileLevel_E,
    MobileStreamParam_t_IFrameInterval_E,
    MobileStreamParam_t_CustomBitrate_E,  
    MobileStreamParam_t_VideoQuality_E,   
    MobileStreamParam_t_AudioSwitch_E,    
    MobileStreamParam_t_BitrateMode_E,

    SysGeneralParam_t_VideoFormat_E,         
    SysGeneralParam_t_DateMode_E,            
    SysGeneralParam_t_TimeMode_E,            
    SysGeneralParam_t_P2PSwitch_E,           
    SysGeneralParam_t_AutoMaintainSwitch_E,  

    OSDParam_t_OSDSwitch_E,  
    OSDParam_t_OSDTimeSwitch_E,
    OSDParam_t_Content_E,
    ODParam_t_ODSwitch_E,  

    NetGeneralParam_t_NetworkMode_E,
    NetGeneralParam_t_ClientPort_E,
    NetGeneralParam_t_IPAddr_E,
    NetGeneralParam_t_Netmask_E,
    NetGeneralParam_t_Gateway_E,
    NetGeneralParam_t_DNS1_E,
    NetGeneralParam_t_DNS2_E,
    NetGeneralParam_t_UPNP_E,  

    NtpParam_t_Switch_E,      
    NtpParam_t_Server_E,      
    NtpParam_t_Port_E,        
    NtpParam_t_SyncPeriod_E,  
    NtpParam_t_TimeZone_E,    

    UserParam_t_UserName_E,  
    UserParam_t_Password_E,  
    UserParam_t_FirstLogin_E,
    UserParam_t_SuperPwd_E,  

    IOParam_t_IoAlarmSet_E,          
    PreviewCtrl_t_IntCrossSwitch_E,  
    FactoryConfigMask_E,
    CDP_Max_E,
} CustomDefParam_E;

typedef enum _WIFI_TYPE_
{
    RSWT_RTL8192FU = 1,
    RSWT_RTL8188FU,
    RSWT_RTL8731BU,
    RSWT_MAX
} WifiType_E;

typedef enum _rs_bool_e_
{
    RS_FALSE = 0,
    RS_TRUE = 1,
} RS_BOOL;
namespace rs_api
{
    enum RsApi_Result_E
    {
        RAR_Success,
        RAR_OperationFailed,
        RAR_ParameterError,
        RAR_NoPermission,
        RAR_NotSupport,
        RAR_FunctionBusy,
        RAR_DeviceUpgrading,
        RAR_GroupNameError,
    };
}
#endif
