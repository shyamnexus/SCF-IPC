#pragma once

#ifdef USE_IOSERVICE_POOL
#include "ioservice_pool.h"
#else
#include <hl/net_driver.h>
#endif
#include <boost/function.hpp>
#include <boost/asio/steady_timer.hpp>
#include "commondef.h"
#include "bitoperation.h"
#include "ircutmanage.h"

typedef struct
{
	unsigned char num;
	struct
	{
		char name[128];
		unsigned int pos;
		unsigned char reserved[4];
		unsigned long int size[2];                      /* 0: uncompressed; 1: compressed */
		unsigned char integrality[32];    
	}data[8];
}tmpSirenDataInfo_t;

class LightSiren_Manager
{
#ifndef USE_IOSERVICE_POOL
	struct _manager_handle_service_;
	typedef ho::net_service2<_manager_handle_service_> ManagerHandleService;

	struct _floodlight_process_service_;
	typedef ho::net_service2<_floodlight_process_service_> FloodLightPorcessService;
		
    struct _enforcerlight_process_service_;
	typedef ho::net_service2<_enforcerlight_process_service_> EnforcerlightPorcessService;

#endif

public:
	typedef enum _lightsirenmanager_type_e_
	{
		LSM_MOTION_E = 0,
		LSM_IO_E,
		LSM_LCD_E,
		LSM_SOD_E,
		LSM_PID_E,
		LSM_PD_E = 5,
		LSM_FD_E,
		LSM_CC_E,
		LSM_PIR_E,
		LSM_AD_E,	
		LSM_CD_E = 10,
		LSM_QD_E,
		LSM_LPD_E,	
		LSM_RSD_E,	
		LSM_VT_E,
		LSM_INTRUSION_E	= 15,
		LSM_REGIONENTRANCE_E,
		LSM_REGIONEXITING_E,
        LSM_FIRE_E,
        LSM_MEASURE_E,
        LSM_COMBINED_E,
		LSM_MULTITYPE_E,
		LSM_MAX		
	}LSM_Type_E;

	typedef enum _floodlight_mode_e_
	{
		FLT_SUPPLEMENT_MODE_E,
		FLT_ALARM_MODE_E,
		FLT_MODE_MAX
	}FLT_Mode_E;
	
	LightSiren_Manager();
	~LightSiren_Manager();
	static LightSiren_Manager* Instance();
    void Init();
    bool is_ignore_md_alarm(int s32Chn);
	void update_deterrence_status(LSM_Type_E eLSMType);
    unsigned int check_flt_ignore_motion_count(unsigned int u32Index);
    unsigned int remote_check_floodlight_appliedmode(unsigned int u32Index);
	int remote_check_floodlight_status(unsigned int u32Index);
	void remote_config_floodlight(unsigned int u32Index, unsigned char u8Status, bool isAutonomousControl = true, bool bUseSetTime = false, unsigned int u32SetTime = 0);
	void remote_config_siren(unsigned char u8Status, bool isAutonomousControl = true, bool bUseSetTime = false, unsigned int u32SetTime = 0);
	void processFloodLightOn(unsigned int u32Index);
	void processFloodLightOff(unsigned int u32Index);
	bool IsColorImageControl(unsigned int u32Index);
	unsigned int check_eft_ignore_motion_count();
	int remote_check_enforcerlight_status();
	int remote_check_siren_status();
	void remote_config_enforcerlight(unsigned char u8Status, bool isAutonomousControl = true, bool bUseSetTime = false, unsigned int u32SetTime = 0);
	void processEnforcerLightOn();
	void processEnforcerLightOff();

	bool AdaptaudioHead(std::shared_ptr<IpcSysJsonPara::SirenDataInfo_t> newSirenHead, unsigned char filePathIndex);
	bool CheckaudioHead(std::shared_ptr<IpcSysJsonPara::SirenDataInfo_t> ptrHeadInfo, unsigned char fIndex);
	
	void openSirenFile(unsigned char filePathIndex = 0);
	int WriteUserVoice(std::string &file_type,std::string &file_name, const std::string &Data, const int num);
    bool DeleteUserVoice(const int DeleteNum);
    bool WriteVoiceToFlash(std::vector<char> &vData, const unsigned int first_pos);
    void CheckLastUserVoice(unsigned char *last_num);
	
	void processSirenOn();
    void processSirenOff();
#ifdef __RS_DOME__
	void processPtzLinkageOn(int ptzlinkagename, int ptzlinkagenum);
    void processPtzLinkageOff();
	void remote_config_PtzLinkage(int ptzlinkagename, int ptzlinkagenum, int ptzlinkagetime);
#endif
private:
	struct manager_handle
	{
		manager_handle(boost::asio::io_service &_ios, LightSiren_Manager *_cb);
		~manager_handle();

	private:
		void go();
		void start_timer();
        void on_timer();

    private:
    	LightSiren_Manager *m_pLightSiren;
        boost::asio::steady_timer handle_timer;
        RS_U8 m_u8NetBreak;                                         /* eth0: 1 --> offline ;;; 0 --> normal */
        RS_U8 m_u8IpPusable;                                        /* eth0: 1 --> ippusable ;;; 0 --> normal */
        RS_U8 m_u8Wlan0IpPusable;                                   /* wlan0: 1 --> ippusable ;;; 0 --> normal */

	public:
        struct AlarmTriggerInfo{
	        bool _bWorking;                         
            unsigned int _u32AlarmChn[LSM_MAX];     
	    };
        
		/* Flood Light */
		std::map<unsigned int, ho::mutex> m_hmxFloodLightTime;       
		std::map<unsigned int, RS_U8> m_u8FloodLightAppliedMode;     
		std::map<unsigned int, RS_U32> m_u32FloodLightTime;          
	    std::map<unsigned int, AlarmTriggerInfo> m_stFloodLight;     
		std::map<unsigned int, RS_U8> m_u8FLTIgnoreMDCount;          
	    std::map<unsigned int, RS_U8> m_u8FLTProcessStatus;          

		/* Enforcer Light */
		ho::mutex m_hmxEnforcerLightTime;	 
		RS_U32 m_u32EnforcerLightTime;       
	    RS_U32 m_u32EnforcerLight;           
	    RS_U8 m_u8EFTIgnoreMDCount;        	 			
    	RS_U8 m_u8EFTProcessStatus;			 
    	
		/* Siren */
        ho::mutex m_hmxSirenTime;      		 
    	RS_U32 m_u32SirenTime;         		 
    	RS_U32 m_u32Siren;             		 
    	RS_U8 m_u8SirenProcessStatus;		 
 	#ifdef __RS_DOME__
		/*PTZ Linkage*/
		ho::mutex m_hmxPtzLinkageTime;       
    	RS_U32 m_u32PtzLinkageTime;          
    	RS_U32 m_u32PtzLinkage;              
	#endif
	};

	struct floodlight_process_handle
	{
		floodlight_process_handle(boost::asio::io_service &_ios, LightSiren_Manager *_cb, unsigned int _u32Index);
        ~floodlight_process_handle();

    private:
		void go();
		void start_timer(RS_BOOL bStatus);
		void on_timer(RS_BOOL bStatus);
        void processFloodLight();

    private:
    	LightSiren_Manager *m_pLightSiren;
        boost::asio::steady_timer handle_timer;
        RS_U8 m_u8NetBreak;                                         /* eth0: 1 --> offline ;;; 0 --> normal */
        RS_U8 m_u8IpPusable;                                        /* eth0: 1 --> ippusable ;;; 0 --> normal */
        RS_U8 m_u8Wlan0IpPusable;                                   /* wlan0: 1 --> ippusable ;;; 0 --> normal */

	public:
	    unsigned int m_u32Index;             
		RS_U8 m_u8FloodLightMode;			 
	    RS_U8 m_u8FloodLightFrq;			 
	    RS_U8 m_u8FloodLightValue;			 
		RS_U8 m_u8FloodLightValue2;			 
	    RS_BOOL	m_bColorImageCtrl;			 
	};

    struct enforcerlight_process_handle
    {
    	enforcerlight_process_handle(boost::asio::io_service &_ios, LightSiren_Manager *_cb);
        ~enforcerlight_process_handle();

    private:
		void go();
		void start_timer(bool bStatus);
		void on_timer(bool bStatus);

    private:
    	LightSiren_Manager *m_pLightSiren;
        boost::asio::steady_timer enforcer_timer;
	public:
		RS_U8 m_u8EnforcerLightMode;			 
    };

	public:
		struct manager_handle *pstManagerHandle;
        std::map<unsigned int, floodlight_process_handle *> mapFloodLightHandle;
		struct enforcerlight_process_handle *pstEnforcerLightHandle;
	
	
	private:
		/* Siren */
		std::string file_path;				 
		std::mutex m_mutexDecData;
		std::mutex m_mutexSirenFd;
		std::mutex m_mutexEnforcer;
		std::mutex m_mutexFloodlight;
		timespec m_lastTs;
	};

#if 0
    struct siren_process_handle
    {
        siren_process_handle(boost::asio::io_service &_ios, LightSiren_Manager *_cb);
        ~siren_process_handle();
		
    private:
		void go();
		void start_timer(RS_BOOL bStatus);
		void on_timer(RS_BOOL bStatus);

    private:
    	LightSiren_Manager *m_pLightSiren;
        boost::asio::steady_timer Siren_timer;
	public:
		RS_U8 m_u8SirenType;			 
    };
	
public:
	struct manager_handle *pstManagerHandle;
	struct floodlight_process_handle *pstFloodLightHandle;
    struct enforcerlight_process_handle *pstEnforcerLightHandle;

private:
	/* Siren */
	std::string file_path;				 
	std::mutex m_mutexDecData;
	std::mutex m_mutexSirenFd;
	std::mutex m_mutexEnforcer;			
	std::mutex m_mutexFloodlight;         
	timespec m_lastTs;
};
#endif	

