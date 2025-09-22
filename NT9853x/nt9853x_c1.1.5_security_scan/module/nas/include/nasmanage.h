#pragma once

//#include "rfs.h"
#include "hdd_lib.h"
#include "rs_securec.h"
#include "commontype.h"
#include "commondef.h"
#include "commonenum.h"
#include "commondebug.h"

#include "mainthread.h"
#include "recordthread.h"
#include "recordmanage.h"
#include "filemanage.h"

#ifdef USE_IOSERVICE_POOL
#include "ioservice_pool.h"
#else
#include <hl/net_driver.h>
#endif
#include <boost/function.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/bind.hpp>
#include "json_param_manage.h"

namespace ipccommon
{
	namespace videostorage
	{
		namespace nasstorage
		{

			#define RFS_SOIDPARTBASE 	(6)
			#ifdef  RFS_LABEL
			#define RFSSOIDPART 		(RFS_SOIDPARTBASE + 2)
			#else
			#define RFSSOIDPART 		(RFS_SOIDPARTBASE)
			#endif
			#define NASCIFSPORT 		(445)
			#define NASNFSPORT 			(2049)
			#define MAX_NETHDD_PATH	 	(MAX_NETHDD_NR + 1)


			typedef enum
			{
				NAS_NONE,
				NAS_ONLINE,
				NAS_OFFLINE,
				NAS_NORMAL,
				NAS_PATHMULT,
				NAS_OVRESIZE,
				NAS_SIZECHANGE,
				NAS_PATHBAD,
			}NasNetStatus_E;

			class nasManageBase
			{
				public:
					nasManageBase* Instance(){ return this;}
				public:
					virtual RS_VOID Init(){
						DEBUG("This func no enable !!! \n");
						return ;}
					virtual RS_BOOL isReloadNastoRfs(const RS_S32& hddid){
						DEBUG("This func no enable !!! \n");
						return RS_FALSE;}
					virtual RS_VOID ReloadNasHddInfo(const RS_S32& hddid, hddinfo_t& sthddinfo){
						DEBUG("This func no enable !!! \n");
						return ;}
					virtual RS_BOOL NasTest(const IpcSysJsonPara::NetworkHddInfo_t* pstInfo){
						DEBUG("This func no enable !!! \n");
						return RS_FALSE;}
					virtual RS_VOID NasParam(const IpcSysJsonPara::NASDeviceInfo_t *pstOld, const IpcSysJsonPara::NASDeviceInfo_t *pstNew){
						DEBUG("This func no enable !!! \n");
						return ;}
					virtual RS_BOOL getNasChangeFg(){
						DEBUG("This func no enable !!! \n");
						return RS_FALSE;}
					virtual RS_BOOL getNasAddEnable() const{
						DEBUG("This func no enable !!! \n");
						return RS_FALSE;}
					virtual RS_VOID setNasWritableState(RS_BOOL writableState){
						DEBUG("This func no enable !!! \n");
						return ;}
					nasManageBase()
					{
					}
					~nasManageBase()
					{
					}
			};

			class nasManage :public nasManageBase
			{
#ifndef USE_IOSERVICE_POOL
				struct _nasmanage_service_;
				typedef ho::net_service2<_nasmanage_service_> 	NasManageService;
#endif
				typedef ho::mutex								NasManageMutex;
				typedef ho::lock_guard							NasManageLock;

			public:
				nasManage* Instance(){ return this;}
				//static nasManage* Instance(){static nasManage obj; return &obj;}
			public:
				RS_VOID Init();
				RS_BOOL isReloadNastoRfs(const RS_S32& hddid);
				RS_VOID ReloadNasHddInfo(const RS_S32& hddid, hddinfo_t& sthddinfo);
				RS_BOOL NasTest(const IpcSysJsonPara::NetworkHddInfo_t* pstInfo);
				RS_VOID NasParam(const IpcSysJsonPara::NASDeviceInfo_t *pstOld, const IpcSysJsonPara::NASDeviceInfo_t *pstNew);
				RS_BOOL getNasChangeFg();
				RS_BOOL getNasAddEnable() const;
				RS_VOID setNasWritableState(RS_BOOL writableState);
			public:
#ifndef USE_IOSERVICE_POOL
				nasManage():	m_timer(NasManageService::get_io_service()),m_s32tag(0),\
								m_bstop(RS_FALSE),m_binit(RS_FALSE),m_bChange(RS_FALSE),m_bchangeNasStatus(RS_FALSE),m_bManualChange(RS_FALSE),\
								m_vstrNasEnableFg(MAX_NETHDD_PATH, RS_FALSE),m_curNasStatus(MAX_NETHDD_PATH, NAS_NONE),m_preMountNasStatus(MAX_NETHDD_PATH, NAS_NONE),m_nasHddinfo(MAX_NETHDD_PATH),\
								m_pCMainThread(nullptr),m_pCFileManager(nullptr),m_pCHddManage(nullptr),m_pCRecordManage(nullptr),\
								m_cifSport(NASCIFSPORT),m_nfsSport(NASNFSPORT),m_writableState(RS_TRUE)
#else
				nasManage():m_timer(IoSThreadPool::get_io_service()),m_s32tag(0),\
								m_bstop(RS_FALSE),m_binit(RS_FALSE),m_bChange(RS_FALSE),m_bchangeNasStatus(RS_FALSE),m_bManualChange(RS_FALSE),\
								m_vstrNasEnableFg(MAX_NETHDD_PATH, RS_FALSE),m_curNasStatus(MAX_NETHDD_PATH, NAS_NONE),m_preMountNasStatus(MAX_NETHDD_PATH, NAS_NONE),m_nasHddinfo(MAX_NETHDD_PATH),\
								m_pCMainThread(nullptr),m_pCFileManager(nullptr),m_pCHddManage(nullptr),m_pCRecordManage(nullptr),\
								m_cifSport(NASCIFSPORT),m_nfsSport(NASNFSPORT),m_writableState(RS_TRUE)
#endif
				{}
				~nasManage()
				{}
			private:
				const IpcSysJsonPara::NetworkHddInfo_t& getNasInfo(const RS_U8& u8NasId) const {
					//const IpcSysJsonPara::NASDeviceInfo_t *pstNASDeviceInfo = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NASDeviceInfo_t>(IpcSysJsonPara::TYPE_NAS_DEVICE);
					const IpcSysJsonPara::NASDeviceInfo_t* pstNASDeviceInfo = NULL;
					GetStructPtrM(pstNASDeviceInfo, IpcSysJsonPara::NASDeviceInfo_t, IpcSysJsonPara::TYPE_NAS_DEVICE);
					return pstNASDeviceInfo->NetHddInfo[u8NasId];
				}

				RS_VOID setNasInfo(const RS_U8& u8NasId, const IpcSysJsonPara::NetworkHddInfo_t &pstNetworkHddInfo)
				{
					IpcSysJsonPara::NASDeviceInfo_t stDeviceParam = {};
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stDeviceParam);
					stDeviceParam.NetHddInfo[u8NasId] = pstNetworkHddInfo;
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stDeviceParam, true);
				}
				/*tool*/
				RS_VOID getMacaddr(string &str_mac);
				RS_BOOL getTagFile(const RS_U8& u8NasId, RS_S8 *ps8Tag);
			private:
				/*add*/
				RS_VOID nasDelete(const RS_U8& u8NasId);
				RS_BOOL AutoAddNas(const RS_U8& u8NasId, const IpcSysJsonPara::NetworkHddInfo_t *pstNASDev);
				/*status exchange*/
				RS_VOID HandlechangeNasStatus(const RS_U8& u8NasId);
				RS_VOID changeNasStatus(const RS_U8& u8NasId, const NasNetStatus_E& newNasStatus);
				RS_VOID upNasStatusTohddManage(const RS_U8& u8NasId, const NasNetStatus_E& enNasNetState);
				static RS_VOID* formatNasThread(RS_VOID *param);
				/*id exchange*/
				static constexpr RS_S32 NasidtoHddid(const RS_U8& u8NasId)  {
					return static_cast<RS_S32>(static_cast<RS_U8>(MAX_HDD_NUM) + u8NasId);
				}

				static constexpr RS_U8 HddidtoNasid(const RS_S32& s32HddId)  {
					return static_cast<RS_U8>(s32HddId - static_cast<RS_S32>(MAX_HDD_NUM));
				}

				RS_U32 NasFreeSize(const RS_U8& u8NasId);
				/*mount*/
				RS_S32 mountNas(const IpcSysJsonPara::NetworkHddInfo_t *pstInfo, const RS_U8& u8NasId);
				RS_S32 	umountNas(const RS_U8& u8NasId);
				/*size*/
				vector<RS_BOOL> judgeNasSize(const IpcSysJsonPara::NetworkHddInfo_t* pstNetHddInfo,const RS_U8& u8NasId);
				RS_VOID reflashAllNasSize(const IpcSysJsonPara::NetworkHddInfo_t* pstNetHddInfo);
				/*main handle*/
				RS_VOID nasChangeStart();
				RS_VOID nasChangeOver();
				/*manual parm*/
				NasNetStatus_E handleManualNasParam(const RS_U8& u8NasId, const IpcSysJsonPara::NASDeviceInfo_t *pstOld, const IpcSysJsonPara::NASDeviceInfo_t *pstNew);
				NasNetStatus_E tryLoadNas(const RS_U8& u8NasId, const IpcSysJsonPara::NetworkHddInfo_t* pstNetHddInfo);
				RS_BOOL isMultDevOnline(const RS_U8& u8NasId);
				/*net link*/
				RS_S32 isTagFileIllegalk(const RS_S32& u8NasId, RS_U32 &u32length);
				RS_BOOL checkNas(const RS_U8& u8NasId, const RS_U8& u8tag);
				/*base net link*/
				RS_BOOL isNasLinkandStatFault(const RS_U8& u8NasId);
				bool _islinknas(const unsigned char& u8NasId);
				RS_BOOL isNasPathStatFault(const RS_U8& u8NasId);
				bool _isrepnas(const RS_U8& u8NasId);
				RS_BOOL isNasFlCntFault(const RS_U8& u8NasId);
				unsigned int _isGtFlCntnas(const RS_U8& u8NasId);
				RS_BOOL isNasWritableState();
			private:
				RS_VOID start_timer()
				{
					if(!is_suspend())
					{
						for (RS_U8 u8NasId = 0; u8NasId < MAX_NETHDD_NR; ++u8NasId)
						{
							if(is_needcheck(u8NasId))
							{
								if(RS_FALSE == checkNas(u8NasId, m_s32tag))
								{
									HandlechangeNasStatus(u8NasId);
								}
							}
							else
							{
								const IpcSysJsonPara::NASDeviceInfo_t* pstNASDeviceInfo = NULL;
								GetStructPtrM(pstNASDeviceInfo, IpcSysJsonPara::NASDeviceInfo_t, IpcSysJsonPara::TYPE_NAS_DEVICE);
								if(AutoAddNas(u8NasId, &pstNASDeviceInfo->NetHddInfo[u8NasId]))
								{
									HandlechangeNasStatus(u8NasId);
									setNasWritableState(RS_TRUE);
								}
							}
						}
						m_timer.expires_after(boost::asio::chrono::seconds(30));
					}
					else
					{
						m_timer.expires_after(boost::asio::chrono::seconds(10));
					}

					m_s32tag >= 5 ? m_s32tag = 0:m_s32tag++;
					m_timer.async_wait(boost::bind(&nasManage::on_timer, this));
				}

				RS_VOID on_timer()
				{
					if(!m_bstop)
					{
						return start_timer();
					}
					m_timer.cancel();
					m_bstop = RS_FALSE;
					delete this;
				}

				RS_BOOL is_suspend()
				{
					NasManageLock lock(m_ManualChangeLock);
					return ((m_pCMainThread->GetMTStatus() == 0) 			||\
							(m_pCHddManage->GetFormatFlag() == RS_TRUE) 	||\
							m_bManualChange) ? RS_TRUE:RS_FALSE;
				}

				RS_BOOL is_needcheck(const RS_U8& u8NasId)
				{
					return m_vstrNasEnableFg[u8NasId] ? RS_TRUE:RS_FALSE;
				}

				RS_VOID go()
				{
					return start_timer();
				}

				RS_VOID stop()
				{
					m_bstop = RS_TRUE;		
				}

			private:
			    boost::asio::steady_timer		m_timer;
				RS_S32 							m_s32tag;
				RS_BOOL							m_bstop;
				RS_BOOL							m_binit;
				RS_BOOL 						m_bChange;
				RS_BOOL 						m_bManualChange;
				RS_BOOL							m_bchangeNasStatus;
				vector<RS_BOOL>					m_vstrNasEnableFg;
				vector<string> 					m_vrootNasPath;
				vector<string> 					m_vTagNasPath;
			    vector<string>  				m_vstrNasPath;
				vector<NasNetStatus_E>			m_curNasStatus;
				vector<NasNetStatus_E>			m_preMountNasStatus;
			    vector<hddinfo_t>  				m_nasHddinfo;
				
				NasManageMutex					m_ManualChangeLock;
				NasManageMutex					m_StatusChangeLock;
				NasManageMutex					m_MountChangeLock;
				NasManageMutex					m_NasTestLock;

				MainThread*						m_pCMainThread;
				CFileManage*       				m_pCFileManager;
				CHddManage*        				m_pCHddManage;
				CRecordManage*					m_pCRecordManage;

				const RS_U32 					m_cifSport;
				const RS_U32					m_nfsSport;
				RS_BOOL							m_writableState;
			};
			
			class nasManageCore
			{
				nasManageCore()
				{
				}
				~nasManageCore()
				{
				}
				public:
					static nasManageCore& Instance()
					{
						static nasManageCore obj;	
						if(!binit)
						{
							try
							{
#ifdef _SUPPORT_NETHDD_
								ptrObj = std::make_shared<nasManage>();
#else
								ptrObj = std::make_shared<nasManageBase>(); 				
#endif
							}
							catch(...)
							{
								DEBUG("new nas base fail !!! \n");
							}
							
							if(ptrObj)
							{
								binit = true;
							}
						}
						return obj;
					}
					nasManageBase* operator ->()
					{
						if(binit && ptrObj)
						{
							return ptrObj.get();
						}
						return nullptr;
					}	

				private:
					static bool 										binit;
					static std::shared_ptr<nasManageBase>				ptrObj;
			};
		}
	}
}

//#ifdef _SUPPORT_NETHDD_
typedef ipccommon::videostorage::nasstorage::nasManageCore 		NasManage;
//#else
//typedef ipccommon::videostorage::nasstorage::nasManage_null NasManage;
//#endif
