#pragma once
#include <string>
#include "rs_commondefine.h"
#include "rs_msg_manage.h"

namespace gb28181_interface {

		
#if defined(GB_DEVICE_NO_CONTROL_MACRO)
#define GB_MAX_ALARM_INPUT_NUM  8   
#define GB_MAX_PARA_CHN_NUM     16   
#define GB_MAX_CHN_NUMPARA 64        
#endif
		
#define MAX_CRUISE_POINT 256   


	struct GB28181Param_interface_s
	{
	    int	    server_port;
	    int     local_port;
	    char	server_ip[32];
	    char	server_id[64];
	    char	device_id[64];
	    char	channel_nvr_id[GB_MAX_CHN_NUMPARA][64];
	    char	pwd[32];
	    char 	alarm_id[GB_MAX_CHN_NUMPARA][64];
	    char   	enableflag;     // 1:Enable , 0:Disable   
	    unsigned short  stream_port;
		char   	md5Enable;		
	    char   	reserved[2];
	    char  	maxtimeouts;
	    char   	streamtype;
	    int    	heartbeatTime;
	    char	dev_name[32];
	    char	server_domain[12];
	    int   	expires;
	    char   	support_broadcasttalk; 
		char    Bit_operation;  
		char    ipc_one_channel;  
	    char   	reserved1[2];	
	};

	 struct datetime_gb_s
	 {
		unsigned short year;
		unsigned char month;
		unsigned char day;
		unsigned char hour;
		unsigned char minute;
		unsigned char second;
		unsigned char week;
	};

	 enum ChnStatus_gb28181_e 
	 {
		CHN_BOTTOM = -1,
		CHN_ONLINE = 2,
	};

	 enum ABILITY_TYPE_GB_E
	{
		ABILITY_TYPE_MAINSTREAM = 0,
		ABILITY_TYPE_SUBSTREAM = 1,
		ABILITY_TYPE_TALK_HALF = 28,
		ABILITY_TYPE_TALK_FULL = 29,
		ABILITY_TYPE_ODDETECTION  = 31,
	};
	
	 enum MENC_STREAM_TYPE_GB_E
	{
		MENC_TYPE_BIGSTREAM = 0,		
		MENC_TYPE_SMALLSTREAM = 1,		
	};

	 struct UI_SIZE_GB_S {
		unsigned short w;
		unsigned short h;
	} ;

	 struct STREAM_RANGE_GB_S
	{
		unsigned char num;
		UI_SIZE_GB_S Resolution[8];
	};

	 
	struct DEVICE_ABILITY_GB_S 
	{
		unsigned int Ability;
		unsigned int AbilityEx;
		STREAM_RANGE_GB_S 	MainStream[4];
		STREAM_RANGE_GB_S 	SubStream[4];

	};

	struct FRONT_DEVS_ABILITY_GB_S
	{
		DEVICE_ABILITY_GB_S DevAbilitys[GB_MAX_CHN_NUMPARA]; 
	};


	typedef union _record_time_{
		struct {
	#if __BYTE_ORDER == __BIG_ENDIAN  
			unsigned short year;  
			unsigned char month;
			unsigned char day;
			unsigned char hour;
			unsigned char minute;
			unsigned char second;
			unsigned char reserved;
	#else
			unsigned char reserved;
			unsigned char second;
			unsigned char minute;
			unsigned char hour;
			unsigned char day;
			unsigned char month;
			unsigned short year;
	#endif
		};
		unsigned long long datetime;
	}record_time_t;


	
	 struct output_event_gb_t
	{	 	
		unsigned char  handle;
		unsigned char  buf_id;
		unsigned char  cover_flag;
		unsigned char  reserved1;
		unsigned int event_id;          
		unsigned int record_id;          /*disk_id[8bit],part_id[8bit],file_id[16bit]*/
		unsigned int rec_type;           /*normal, motion, io, ...*/
		unsigned char  chn;              
		unsigned char  rec_norm;           /*Pal, Ntsc*/
		unsigned char  rec_resolution;     /*D1, hd1, cif, 720p, 1080p*/
		unsigned char  lock_flag;

		unsigned char  reserved2[1];
		record_time_t start_time; 
		record_time_t end_time;   
		unsigned int data_start_offset;
		unsigned int file_size;          
		unsigned int i_start_offset;
		unsigned int i_end_offset;

		unsigned int m_start_offset;
		unsigned int m_end_offset;
		
		unsigned short  disk_event_id;
	};/*66byte*/
	
	/*RFS_FIND_BY_EVENT*/
	 struct rec_output_event_gb_t
	{
		output_event_gb_t *buf;
		int event_nums;
	};

	 
	#define ASSIGN_4_BYTES(number) (((number) + 3) / 4 * 4)
	 
	#define BITS_2_BYTES(bits) ASSIGN_4_BYTES(((bits) + 7) / 8)


	 
	 struct FSM_SEARCH_TYPE_GB_S
	{
		datetime_gb_s			stStart;	   
		datetime_gb_s			stEnd;		   
		unsigned char	    channelbit[BITS_2_BYTES(GB_MAX_PARA_CHN_NUM)];	    
		unsigned int		u32RecordType;	
		unsigned int		u64RecordType;	
		short              streamType;
	};

	 enum TAG_ALARM_TYPE_GB_E
	{
		
 		UNSUPPORT_ALARM_E = -1,		
		MOTION_ALARM_E  = 0,       
		VIDEOLOSS_ALARM_E , 		
		OD_DECTECT_ALARM_E ,  //used
		INTELLIGENT_ITEM_LEAVE_ALARM_E , 
		INTELLIGENT_ITEM_MOVE_ALARM_E ,  
		INTELLIGENT_PEALINE_ALARM_E ,   
		INTELLIGENT_PEAAREA_ALARM_E,   
		INTELLIGENT_LOITERING_ALARM_E ,  
		INTELLIGENT_CC_METADATA_E ,    
		
	};

	 struct GENERAL_ALARM_GB_S
	{
		unsigned char s32ChannelBit[BITS_2_BYTES(GB_MAX_PARA_CHN_NUM)];  
		unsigned char s32StatusBit[BITS_2_BYTES(GB_MAX_PARA_CHN_NUM)];
	};

	 struct DateTime_gb_t
	{
		unsigned short Year; //2011
		unsigned char Month; //1 ~ 12
		unsigned char Day; //1 ~ 31
		unsigned char Hour; //0 ~ 23
		unsigned char Minute; //0 ~ 59
		unsigned char Second; //0 ~ 59
		unsigned char Reserved;
	};

	struct  CAMERA_INTMETADATA_REPORT_GB_S
	{
		unsigned int chn;
		unsigned int camerametadata[4];  
	};

	 struct ALARM_INFO_GB_S{
		TAG_ALARM_TYPE_GB_E AlarmType;
		DateTime_gb_t AlarmTime;
		GENERAL_ALARM_GB_S GeneralAlarm;
		CAMERA_INTMETADATA_REPORT_GB_S Camera_Metadata_Report;
	};

	 
	 struct Stream_gb28181_t
	{
		unsigned short CustomBitrate[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)];  
		unsigned char BitrateMode[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)];  
		unsigned char bitrate[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)];     
		UI_SIZE_GB_S resolution[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)];   
		unsigned char fps[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)];         
		unsigned char audio[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)];       
		unsigned char videoEncType[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)]; 
		unsigned char bitrateType[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)];  
		unsigned char videoformat[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)];    
	};

	 
	 enum CMD_PTZ_MSG_GB_E
	{
		CMD_PTZ_STOP = 4,							 
		CMD_PTZ_RIGHT = 5,                       
		CMD_PTZ_DOWNRIGHT,                       
		CMD_PTZ_DOWN,                            
		CMD_PTZ_DOWNLEFT,                        
		CMD_PTZ_LEFT,                            
		CMD_PTZ_UPLEFT = 10,                     
		CMD_PTZ_UP,                              
		CMD_PTZ_UPRIGHT,                         
		CMD_PTZ_ZOOM_INC,                        
		CMD_PTZ_ZOOM_DEC,                        
		CMD_PTZ_FOCU_INC = 15,                   
		CMD_PTZ_FOCU_DEC,                        
		CMD_PTZ_IRIS_INC,                        
		CMD_PTZ_IRIS_DEC,                        
		CMD_PTZ_SET_POINT,                       
		CMD_PTZ_CLEAR_POINT = 20,                
		CMD_PTZ_GOTO_POINT,                      
	} ;

	 
	 struct PTZ_CTRL_INFO_GB_S
	{
		int Channel;           
		unsigned char Speed;         
		unsigned char PresetNo;      
		char ip[24];
	};
	
	 enum ParamType_GB_E
	{
		RS_RecordParam = 3,
		RS_MotionDetect = 14,
		RS_GB28181 = 76,
	} ;

	#define GB_REC_ALL_ALARM               0xFFFFFFFE
	#define GB_REC_ALL                     0xFFFFFFFF
	#define GB_REC_NORMAL                  1<<0
	#define GB_REC_MANUAL                  1<<13 /* Manual_Record */

	 
	 struct RecordParam_gb_t
	{
		unsigned char  ChnCloseOrOpen[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)];
		unsigned char  RecordState[ASSIGN_4_BYTES(GB_MAX_CHN_NUMPARA)];     
	};


	GB28181Param_interface_s get_config_param();


	
	ChnStatus_gb28181_e get_channel_state(int ch);


	int get_device_channel_num();


	datetime_gb_s get_device_time();



	bool hasAbility(int ch, ABILITY_TYPE_GB_E type);


	void get_device_type_firmware(char* deviceType, char* firmware);



	void get_device_chn_name(int chn, char *chnName);

	void get_channel_addr(int chn, char *addr);



	void GetLongandLatitude(int chn, char *Longitude, char *Latitude, bool flag);


	int get_cameraStyle(int chn);


	int FSM_StartTimeSearchForEvent(FSM_SEARCH_TYPE_GB_S &stSearchType, rec_output_event_gb_t &output_event);

	int FSM_StopRecSearch(int fd);


	int ReleaseAlarmListReaderID(unsigned int ReaderID);


	int GetAlarmInfo(unsigned int read_alarm_id, ALARM_INFO_GB_S &AlarmInfo);


	int RequestAlarmListReaderID(unsigned int &ReaderID);


	void get_MainStream_info(int ch, Stream_gb28181_t &MainStream);


	void get_SubStream_info(int ch, Stream_gb28181_t &SubStream);


	int get_ptzChnCruiseTime(int chn, int num);


	int set_ptzChnCruiseTime(int chn, int num, int value);


	int do_PtzControl(int cmd, PTZ_CTRL_INFO_GB_S info);


	
	int do_PtzOperation(int cmd, PTZ_CTRL_INFO_GB_S info);


	int do_PtzPresetOperation(int cmd, PTZ_CTRL_INFO_GB_S info);


	unsigned char get_NTP_TimeZone();



	int get_TalkCh();


	
	unsigned char get_ipc_AudioEncode(int chn);


	int get_RecordParam(int ch, RecordParam_gb_t &param);


	int gb_SaveFlash(char *ip,void *newpara, int MsgSubType );



	void RestartMachine();


	 int GetStreamBitRates(bool type, unsigned char bite);



	 int GetIpcAb(int chn, FRONT_DEVS_ABILITY_GB_S &Abilitys);


	int GB28181CheckPara(GB28181Param_interface_s dataPtr, bool bModify);
	
	void Get_Manufacturer(char *manufacturer,      bool flag, int ch);
	
}
   