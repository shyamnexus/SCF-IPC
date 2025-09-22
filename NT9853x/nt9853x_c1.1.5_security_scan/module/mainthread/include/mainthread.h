/********************************************************
  File name: mainthread.h
  Author:wz gx
  Date: 2014/11/28
  Description:        
********************************************************/

#ifndef __MAIN_THREAD_H__
#define __MAIN_THREAD_H__
#include <boost/bind/bind.hpp>
#include <boost/function.hpp>

#include "commondef.h"
#include "commontype.h"
#if !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__)
#include "operationfocus.h"
#endif
#ifdef _SUPPORT_HKPROTOCOL_
#include "callback_wrapper.h"
#endif
#ifdef _SUPPORT_URMETHTTP_
#include "urmethttp.h"
#endif


#ifdef _SUPPORT_NETWORK_WIFI_
#include "type.h"
#include "comm_def.h"
#include "wpa_supplicant.h"
#include "RSNetProtocol.h"
#endif
#ifdef _SUPPORT_CUSTOM_CONFIG_
#include "customConfig.h"
#endif
#if defined(_SUPPORT_INT_V3_) && defined(__RS_DOME__)
#include "target_track.h"
#endif
#ifdef _SUPPORT_EVENTPUSH_
#include "eventpush.h"
#endif

#include "rs_securec.h"
#include "dome_public.h"
#ifndef __PLATFORM_MTK_SSC335X__
#include "simple_server.h"  
#endif
#include "json_param.h"
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "alarm.h"
#endif

#include "hl/certificate_manager.h"
#include "hl/http/server.h"

using namespace std;
class MediaServer;

class MainThread
{
public:
	static MainThread* Instance();
	RS_VOID Run();
	RS_VOID CheckConnectionCounts();
	 
	RS_VOID LoadConfig();
	 
	RS_VOID InitSystem();
     
	RS_VOID FeedDog();
	static RS_VOID *toFeedDog(RS_VOID *para);
	 
	RS_VOID StartMainThread();
	 
	RS_VOID StopMainThread();
	 
	RS_VOID StartRecordThread();
	 
	RS_VOID StopRecordThread();
     
	RS_VOID RestoreFactory();
	 
	static RS_VOID* DelayRebootThread(RS_VOID* para);
	RS_VOID DelayRebootSystem(int sec);
	RS_VOID RebootSystem(int res_code = -1);
	RS_VOID SoftDogRebootSystem(char rebootCode);
	void SetRebootSystemFlag(){m_RebootSystemFlag = 1;}
	bool GetRebootTimeout(int optCode, unsigned int& needTimeout);
	 
	RS_S32 WebUserOptWriteLog(RS_VOID *plog);
	 
	RS_S32 SetIPV6Addr(const IpcSysJsonPara::Ipv6setting_t *addr);
	 
	RS_S32 GetIPV6Addr(char *ipaddr, int bufSize);
	 
	RS_S32 GetIPV6GlobalAddr(char *ipaddr, int bufSize);
	 
	RS_S32 GetIPV6Addr_NEW(IpcSysJsonPara::Ipv6setting_t *addr,bool type);
	 
	RS_S32 Delipv6Addr(char * addr, int prelength = 0);
	void Initipv6Addr(const IpcSysJsonPara::Ipv6setting_t *pstIpv6ParamSet = NULL);
	 
	void GetIpv4DnsAddr(unsigned char *buf1, unsigned int buf1_sz, unsigned char *buf2, unsigned int buf2_sz);
	void GetIpv6DnsAddr(unsigned char *buf1, unsigned int buf1_sz, unsigned char *buf2, unsigned int buf2_sz);
	void SetIpv6Dns(RS_S8 * dns_addr);
	void SetIpv4Dns(RS_BOOL type);
	 
	RS_S32 getNetLinkState();
	 
	RS_S32 checkIPConflict(RS_S8 *pstr = NULL, const RS_S8 *tif = "eth0");
    RS_S32 getDeviceMacInfo(RS_U8 *pu8mac, const RS_S8 *tif = "eth0");
	RS_S32 CheckIPExist(string dstip);

#ifndef _SDK_FLASH_8M_
	 
	RS_S32 NewIPFilterSet(const IpcSysJsonPara::NewIPFilterParam_t* pIPFilterParam);
#endif

	 
	RS_VOID StopNetTranslate();
	 
	RS_VOID StartNetTranslate();
	 
	RS_BOOL GetMTStatus();
#ifdef _SUPPORT_NETWORK_P2PPUSH_
	 
	RS_S32 SaveP2pParam(IpcSysJsonPara::P2PParam_t *pP2Param);
#endif
	 
	MainboardType_E GetMainBoardType();

#ifdef __PLATFORM_MTK_SSC327DE__
    bool JudgeSteamParamNeedReboot(int s32Chn, void *param, void *paramBp, int type)
#endif
	 
	RS_VOID DealWithCameraParam(IpcSysJsonPara::JsonParamType_E eType, void *pOldParam, void *pNewParam, unsigned int u32ChangeChnParamBit);
	 
	RS_VOID CloseAllAiFunc(int ch);
	 
	RS_BOOL CheckAIFuncSchedule(int s32Chn);
#ifdef _SUPPORT_THERMAL_
    RS_VOID CloseAllThermalFunc();
    RS_BOOL CheckThermalFuncSchedule();
#endif
	 
	RS_BOOL SetFocusParam(RS_U32 u32Channel, RS_U32 u32Cmd, RS_S32 s32Param1, RS_S32 s32Param2 = 0);
	 
	RS_S32 SetNetParamter(IpcSysJsonPara::NetGeneralParam_t* pOldParam, IpcSysJsonPara::NetGeneralParam_t* pNewParam);
	RS_S32 DelaySetNetParamter(IpcSysJsonPara::NetGeneralParam_t* pOldParam, IpcSysJsonPara::NetGeneralParam_t* pNewParam);
	static RS_VOID *SetNetParamterThread(RS_VOID *para);
	static RS_VOID *setWifimodeThread(RS_VOID *para);
	RS_S32 setAPwifitoSTA(RS_VOID);

#if defined(__PLATFORM_NT9852X__)//chao guang jiao:98529
	RS_BOOL DillwithCGJCOVER(bool isCover);
#endif

	 
	RS_BOOL SetCgiFileParam();
#ifdef _SUPPORT_NETWORK_P2PPUSH_
	RS_BOOL OpenP2P();
	RS_BOOL CloseP2P();
	 
	RS_S32 GetP2pType(IpcSysJsonPara::P2PParam_t *pParam = NULL);
#endif
	RS_S32 InitTelnetSwitch();

#ifdef _SUPPORT_NETWORK_ONVIF_
	RS_BOOL InitOnvif();
#endif

	RS_VOID DeInitRtsp();
	MediaServer *GetMediaServer() const { return m_pMediaServ; }
	static RS_VOID *HandleNASDeviceParamThread(RS_VOID* param);
#ifdef _SUPPORT_HKPROTOCOL_
	 
	RS_BOOL StopHkProtocol();
#endif
	static RS_VOID blocked_restart_callback(bool async_writeVal) { MainThread::Instance()->m_bBlockedRestart = RS_FALSE; }

#ifdef _SUPPORT_NETWORK_WIFI_
	 
	RS_VOID ProcessNetBreak();
#endif
#ifdef _SUPPORT_RSPUSH_
	RS_BOOL CheckUUIDKey();
#endif

#ifdef _SUPPORT_HLS_STREAM_
	RS_VOID HlsStopAllMediaPreview();
#endif
	RS_VOID AlarmAudioPlayHandle(int status);

	RS_VOID ChangeAllStreamVolSwitch(const RS_U8& boldSwitch, const RS_U8& bnewSwitch);

	RS_S32 DfCtrl(RS_U32 u32Channel, RS_S32 s32Cmd, RS_S32 s32Index, RS_S32 s32Param2);
	RS_S32 HomeCarmaPanCtrl(RS_S32 s32Cmd, RS_S32 s32Index, RS_S32 s32Param2);
/*dome*/
#ifdef __RS_DOME__
	RS_VOID InitDomeManage();
#endif
	RS_VOID System(const char *code);
	RS_VOID ctrOsdStatus(int status, char *displaynum);
#if defined(_SUPPORT_INT_V3_) && defined(__RS_DOME__)
	RS_VOID InitTrackTarget();
	RS_VOID deInitTrackTarget();
	RS_VOID ctrCTargetTrack(const CTRC_TARGET_TRACK_T& stCtrcTargetTrack);
	RS_VOID getTrackTargetObjImp(int flag, INT_OBJ result_obj);
#endif
	RS_VOID TakeCoverCfgFromdome(const bool& enable, const int& covernum, const DomeRect_T &tstRotCoverRECT);
	RS_VOID SaveCoverCfgFromdome();
	RS_VOID GetWatchModeStatus(DomeWatchModeStatus_T& srcDomeWatchModeStatus);
	RS_VOID TakeCurrentToOriginalByRect(Rect_t &srcRect, Rect_t &dstRect);
	RS_VOID TakeIntelligentZoneCfgFromdome(const bool& isValid, const int& zoneNum, const Point_t *stPointZone, const int& curIntProcZone);
#ifdef _SUPPORT_NETHDD_
	RS_BOOL isNasChangeHdd();
#endif
	RS_U8 RecordGetRecStop();
	RS_BOOL CheckMcuSerialConnect();
	RS_FLOAT getFloodLightValRatio();
	
#ifdef _SUPPORT_NETWORK_IEEE8021X_  

template <typename T>
inline T align_up(T const &x, T const &a)
{
   return ((((x) + ((a) - 1)) / (a)) * (a));
}

RS_VOID Ieee8021xCtl(RS_BOOL restart = RS_FALSE);
#endif

#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
RS_VOID WriteSSHHost();
#endif

private:
	friend class RsApplyParams;
	#ifdef _SUPPORT_COMBINED_ALARM_
	friend class CombinedAlarm;
	#endif

	 
	RS_VOID AutoMaintain();
#ifdef _SUPPORT_NETWORK_P2PPUSH_
	 
	RS_S32 GetP2PConnectState();
	 
	static RS_VOID *GetP2PStateThread(RS_VOID *pPara);
	#ifdef USE_IOSERVICE_POOL
		void P2PReloadThreadEntry();
		void StartTimer_P2pReload();
		void OnTimer_P2pReload();
	#else
		static RS_VOID *P2PReloadThreadEntry(RS_VOID *pPara);
	#endif
#endif
#ifndef _SUPPORT_CORELIB_RTSP_
	 
	static RS_VOID *RestartRtspThread(RS_VOID *pPara);
#endif
	 
	RS_VOID HandleVFrameROI(int s32Chn);
	 
	static RS_VOID* InitBroadcastOnvif(RS_VOID* para);

public:
	RS_S32 GetLiveUserNums();
#ifdef _SUPPORT_NETWORK_WIFI_
public:
	RS_S32 ConnectWifiDone(RS_BOOL binit);
		
	RS_S32 DelaySetWifiParamter(Routpeat_t* pOldParam, Routpeat_t* pNewParam);
	RS_BOOL STA_StartP2PThread();
private:
	static RS_VOID *SetWifiParamterThread(RS_VOID *para);
#endif

	/*---------------------------------------------------INIT-----------------------------------*/
	 
	RS_BOOL InitSysParam();
	 
	RS_BOOL InitStorageDevice();
    static RS_VOID *InitHdd(RS_VOID *para);
	 
	RS_BOOL InitHAL();

	 
	RS_BOOL InitGPIO();
#ifdef _SUPPORT_SPECOHTTP_
	RS_BOOL InitSpeco();
#endif
#ifdef _SUPPORT_SNAP_
	 
	RS_BOOL InitSnap();
#endif
#ifdef _SUPPORT_IPEYE_
	 
	RS_BOOL InitIpEyeServer();
#endif
#ifdef _SUPPORT_DDNS_
	 
	RS_BOOL InitDdns();
    static RS_VOID DdnsGetReturnValue(RS_S32 ret, RS_VOID* para);
    RS_S32 DDNSTest();
#endif
#ifdef _SUPPORT_FTP_
	 
	RS_BOOL InitFtp();
#endif
#ifndef _SDK_FLASH_8M_
	 
	RS_BOOL InitIpFilter();
#endif
 	 
	RS_BOOL InitNetwork();
	 
	RS_BOOL InitNetConnection(RS_BOOL bReconnect = RS_FALSE, RS_BOOL bIpv4Change = RS_TRUE, RS_BOOL bIpv6Change = RS_TRUE, RS_BOOL bWifiChange = RS_TRUE);
	 
	RS_BOOL InitIpv6Set();
	 
	RS_BOOL InitRtsp(RS_BOOL bReInit = RS_FALSE);
	 
	RS_BOOL InitNtp();
	 

     
    RS_BOOL InitSimpleServer(); 

#ifdef _SUPPORT_NETWORK_P2PPUSH_
	 
	RS_BOOL InitP2PHandle();
	RS_BOOL InitP2P();
	void destroyP2p();
#endif
#ifdef _SUPPORT_RSP2P_
	RS_BOOL InitRSP2P();
#endif

#ifdef _SUPPORT_LILINHTTP_
	RS_BOOL InitLilin();
#endif
	 
	RS_S32 InitZoomFocus();

#ifdef __RS_DOME__
public:
	
	RS_VOID InspectAutoTrack(bool needSetTrackPoint);
	RS_VOID IntelligentPositionRefresh(IpcSysJsonPara::JsonParamType_E type, const RS_VOID* pIntelligentParam);  
#endif

#ifdef _SUPPORT_RS_FOCUS_
public:
	
	RS_VOID SetFocusMode(RS_S32 FocusMode);
	
	RS_S32 InitFocusMode();
#endif

#ifdef _SUPPORT_SNMPD_
	 
	RS_BOOL InitSnmpd();
#endif
#ifdef _SUPPORT_CLOUDSTORAGE_
	RS_BOOL InitCloudStorage();
#endif
#ifdef _SUPPORT_URMETHTTP_
	RS_BOOL InitUrmetHttp();
#endif
	 
	RS_BOOL InitRecManage();
	 
	RS_BOOL InitSensorCfg();
	 
	RS_BOOL InitCheckNet();
	 
	static RS_VOID *CheckNetStateThread(RS_VOID *para);
	RS_BOOL InitHttpServer();
	RS_BOOL InitHttp();

	int SET_SirenVolume_IN(RS_U8 t, bool isTalk);
	int SET_SirenVolume_OUT(RS_U8 t, bool isTalk);
		
#ifdef _SUPPORT_HKPROTOCOL_
	 
	RS_BOOL InitHkProtocol();

	 
	RS_BOOL InitHkNetDetect();
	 
	static RS_VOID* HkNetDetectThread(RS_VOID* para);
#endif

#ifndef _SDK_FLASH_8M_
	RS_BOOL DeInitHttps();
	RS_BOOL StopHttps();
	RS_BOOL StartHttps();
	RS_BOOL StopHttp();
	RS_BOOL StartHttp();
#endif
	RS_VOID InitRsBuffer();
#ifdef _SUPPORT_IPEYE_
	RS_VOID SetIPEyeStatus(IpcSysJsonPara::RtspParam_t *pRtsp);
#endif
#ifdef _SUPPORT_AUTHORIZATION_
	inline RS_VOID InitAuthorization();
#else
	inline RS_VOID InitNonAuthorization();
#endif

#ifdef _SUPPORT_NETWORK_P2PPUSH_
	RS_VOID InitP2PPush();
#endif

#ifdef _SUPPORT_RSPUSH_
	RS_VOID keydev_reset_cb(bool b_ret);
#endif
#ifdef _SUPPORT_NETWORK_WIFI_
    RS_VOID InitWirelessNetWork();
#endif
    void GetZoomPozition(unsigned char u8Chn, unsigned int &u32MaxZoom, unsigned int &u32CurZoom);

#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
	RS_U8 RS_AFKEY_OpenKeyVal(RS_VOID);
	RS_U8 RS_AFKEY_ReadKeyVal(RS_VOID);
	RS_U8 RS_AFKEY_CloseKeyVal(RS_VOID);
	FILE *fp_RS_AFKEY;
#endif
     
#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC339G__) || \
	defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_NT9852X__) || \
    defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_NT9853X__)
	static void* RS_KeyBoard_Thread(RS_VOID * pParam);
#endif
	 
	RS_S32 DelayGoAwayUser(IpcSysJsonPara::UserParam_t* pOldParam, IpcSysJsonPara::UserParam_t* pNewParam);
	RS_S32 GoAwayHttpAndHttpsUser();
	static RS_VOID *GoAwayUserThread(RS_VOID *para);

	 
	RS_VOID SetMinFreeBytes();

	MainThread();
	
public:
	RS_VOID GetAutoFocusMax(RS_U32 u32Channel, RS_U32 *ZoomPosMax, RS_U32 *FocusPosMax);
	RS_VOID GetAutoFocusCurCmd(RS_U32 u32Channel, RS_U32 &u32CurrentCmd);
    RS_VOID SetAutoFocusStopFvObtain(RS_U32 u32Channel);
	 
	RS_BOOL isNeedcustomerDivide();

	RS_BOOL InitSysDumper();
	int GetSshState(){ return m_bsshserver;}
	RS_VOID SetSshState(int sshstate){ m_bsshserver = sshstate;}

	void SetExShutterSpeed(RS_U8 ShutterSpeed){ExShutterSpeed = ShutterSpeed;};
	void SetExNightShutterSpeed(RS_U8 NightShutterSpeed){ExNightShutterSpeed = NightShutterSpeed;};
	RS_VOID SetSSHChangeState(RS_BOOL state){m_bChangeSSH = state;}
	RS_BOOL GetSSHChangeState(){return m_bChangeSSH;}
private:
	static MainThread* m_pInstance;
	RS_S32 			   m_NetBreak;	// eth0: 1 --> normal ;;; 0 --> offline

	IpcSysJsonPara::NetGeneralParam_t  m_OldNetParam, m_NewNetParam;
	RS_BOOL            m_bRun;               
	int            	   m_bsshserver;               
	MediaServer*       m_pMediaServ;
#ifdef _SUPPORT_NETWORK_P2PPUSH_
	P2pType_E          m_P2pType;            
#endif
	RS_BOOL            m_bChangeSSH;
    bool m_bZoomInit[MAX_CHN_NUM]{};    

#ifdef _SUPPORT_HKPROTOCOL_
	id m_hkUdpServer; 
	id m_hkTcpServer; 
#endif

public:
	RS_U16			   m_IPChangeFlag;
#ifdef _SUPPORT_NETWORK_ONVIF_
	AlarmInfo*         m_pAlarmInfo;
#endif
#ifdef _SUPPORT_NETWORK_WIFI_
    RsWpaCtrlAdapter* m_pCRsWpaCtrlAdapter;
    RS_BOOL m_isWifiConfigJoin;
    TestRsp m_stRemoteWifiStatus;
    CMutLock m_cRemoteWifiStatustLock;
#endif
	RS_BOOL			   m_bInitHddFlag;
#ifdef _SUPPORT_HANWHA_HTTPUPGRADE_
	HANWHA_AUTOUPGRADE* m_pHANWHA_AUTOUPGRADE;
#endif

	RS_U32			   m_RebootSystemFlag; 
#ifdef _SUPPORT_NETWORK_P2PPUSH_
	RS_BOOL			   m_P2PState; 
#endif
#ifdef	_SUPPORT_URMETHTTP_
	UrmetHttp*         m_pUrmetHttp;
#endif
#ifdef _SUPPORT_HKPROTOCOL_
	RS_BOOL		       m_HkNetParaState;
#endif
	RS_BOOL 		   m_bAudioWorking;
	RS_S32			   m_s32RebootDelayTime;
#ifdef _SUPPORT_NETWORK_ONVIF_
	RS_U8			   m_OnvifPtzCheckCount;	
#endif
#ifdef _SUPPORT_LILINHTTP_
	RS_BOOL			m_bAlarmOutputStatus;
#endif
#ifdef _SUPPORT_FTPUPGRADE_
	RS_BOOL 		m_IsFtpUpgrade;
#endif
	RS_BOOL			m_bBlockedRestart;	

	RS_BOOL			m_bPreviewAlarmChange;

#ifdef _SUPPORT_NETWORK_WIFI_
	Routpeat_t  	m_OldRoutParam, m_NewRoutParam;
#endif

#ifdef _SUPPORT_HLS_STREAM_
	RS_BOOL m_bHlsStreamLink;
	RS_U8  m_HlsChnStatus[BITS_TO_BYTES(MAX_CHN_NUM)];
	RS_U8  m_HlsChnMainStatus[BITS_TO_BYTES(MAX_CHN_NUM)];
	RS_U8  m_HlsEncTypeBackup[MAX_CHN_NUM];
	RS_U8  m_HlsMainEncTypeBackup[MAX_CHN_NUM];
#endif

	RS_BOOL 		m_bSystemReboot;

#if defined(_SUPPORT_RS_FOCUS_) && defined(__PLATFORM_MTK_SSC379G__)
	RS_BOOL m_bInitRsfocusState;
#endif

	std::vector<ANRInfo_t> m_veANRInfo; 
	IpcSysJsonPara::UserParam_t  m_OldUserParam[MAX_USER_NUM], m_NewUserParam[MAX_USER_NUM];
	
#ifndef __PLATFORM_MTK_SSC335X__
    SimpleServer::SERVER* m_simpleserver;
#endif

	RS_BOOL m_bRSP2PLogExport;

#if defined(_SUPPORT_COLLECTVOICE_)
	RS_BOOL 	m_bRSTestVoice;
#endif

    RS_U8	m_ChkRun;	
	RS_U8	getChkRun(){return m_ChkRun;}
	std::map<std::string, NVRSupportAbility_t> m_mapNVRSid;

	IpcSysJsonPara::SirenDataInfo_t m_SirenData;
	RS_BOOL Update_SirenData();
	RS_BOOL CheckLegitimacy_SirenData();

#ifdef _SUPPORT_NETWORK_GB28181_
	RS_S8 m_gb28181_status; //gb28181
	void start_gb28181_north(); //gb28181
    void gb28181_statu_cb(int state);//gb28181
    bool InitGb28181();
    unsigned char get_gb28181_state() {return m_gb28181_status;}
    void get_gb28181_state(unsigned char state) {m_gb28181_status = state;}
#endif

	RS_BOOL			m_focusState[MAX_CHN_NUM];	
	RS_BOOL			m_isTestPath;	
	RS_BOOL 		m_issupportNewSchedule;	 
	#if defined(_SDK_SC327DE_128M_) || defined(_SDK_SC335X_16M_)
	RS_BOOL			m_mdControlByRemote;		
	#endif

#ifdef _SUPPORT_DDNS_
	RS_S32 m_ddnsRetVal;
#endif
	RS_U8			ExShutterSpeed;
	RS_U8			ExNightShutterSpeed;
	unsigned long long blockDetectLastWorkTime{};
	pthread_mutex_t blockLock;

	void config56xWifi();
	RS_S32 		    m_sysLogInfoType; 
	RS_S32          m_apidetection;   

};
#endif

