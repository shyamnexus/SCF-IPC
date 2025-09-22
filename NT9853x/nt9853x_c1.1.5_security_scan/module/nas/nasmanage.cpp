#define BOOST_BIND_GLOBAL_PLACEHOLDERS

#include "nasmanage.h"
#include "log.h"
#include "hdd_lib.h"
#ifdef _SUPPORT_INT_V3_
#include "aidbengine.h"
#include "acsdbengine.h"
#endif
#include <sys/types.h>
#include <dirent.h>
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
#include "cloudcontroller.h"
#endif

namespace ipccommon
{
	namespace videostorage
	{
		namespace nasstorage
		{
			bool 							nasManageCore::binit;
			std::shared_ptr<nasManageBase>	nasManageCore::ptrObj;

			RS_VOID nasManage::Init()
			{
				if(!m_binit)
				{
				    m_pCMainThread = MainThread::Instance();
					if(m_pCMainThread != nullptr)
					{
						m_pCRecordManage = CRecordManage::Instance();
						m_pCFileManager  = CFileManage::Instance();
						m_pCHddManage    = CHddManage::Instance();
					}

					if(m_pCMainThread && m_pCFileManager && m_pCRecordManage && m_pCHddManage)
					{
						/*add + 1 for test path*/
				        for(RS_S32 i = 0; i < MAX_NETHDD_PATH; ++i)
				        {
				        	RS_S8  s8PathRoot[128] = {0},s8PathName[128] = {0},s8DirName[128] = {0};
							rs_sprintf_s(s8PathRoot, sizeof(s8PathName), RFS_NAS_MOUNT_POINT, i);
						    rs_sprintf_s(s8DirName, sizeof(s8PathName), RFS_NAS_MOUNT_POINT"/common", i);
				            rs_sprintf_s(s8PathName, sizeof(s8PathName), RFS_NAS_MOUNT_POINT"/tag", i);
							m_vrootNasPath.push_back(string(s8PathRoot));
				            m_vTagNasPath.push_back(string(s8PathName));
							m_vstrNasPath.push_back(string(s8DirName));
							rs_memset_s(&m_nasHddinfo[i], sizeof(hddinfo_t), 0, sizeof(hddinfo_t));
				        }

					#ifndef USE_IOSERVICE_POOL
						NasManageService::async_call(std::bind(&nasManage::go, this));
					#else
						IoSThreadPool::async_call(std::bind(&nasManage::go, this));
					#endif
						m_binit = RS_TRUE;
					}
				}
			}

			RS_BOOL nasManage::isReloadNastoRfs(const RS_S32& hddid)
			{
				if(m_binit)
				{
					if(m_vstrNasEnableFg[HddidtoNasid(hddid)])
					{
						return 	m_curNasStatus[HddidtoNasid(hddid)] ==  NAS_ONLINE  ||\
								m_curNasStatus[HddidtoNasid(hddid)] ==  NAS_SIZECHANGE ? RS_TRUE:RS_FALSE;
					}
				}
				return RS_FALSE;
			}

			RS_VOID nasManage::ReloadNasHddInfo(const RS_S32& hddid, hddinfo_t& sthddinfo)
			{
				if(m_binit)
				{
					rs_memcpy_s(&sthddinfo, sizeof(sthddinfo), &m_nasHddinfo[HddidtoNasid(hddid)], sizeof(sthddinfo));
				}
			}

			
			RS_VOID nasManage::HandlechangeNasStatus(const RS_U8& u8NasId)
			{
				DEBUG("nas%d handleFg:%d curstatusFg:%d!!\n", u8NasId, m_bchangeNasStatus, m_curNasStatus[u8NasId]);
				if(m_bchangeNasStatus && m_vstrNasEnableFg[u8NasId])
				{
					NasManageLock lock(m_StatusChangeLock);
					nasChangeStart();
					switch(m_curNasStatus[u8NasId])
					{
						case NAS_OFFLINE:
							{
								if(m_vstrNasEnableFg[u8NasId] == RS_TRUE)
								{
									umountNas(u8NasId);
									upNasStatusTohddManage(u8NasId, NAS_OFFLINE);
								}
							}
						break;
						case NAS_ONLINE:
							{
								upNasStatusTohddManage(u8NasId, NAS_ONLINE);
							}
						break;
						case NAS_OVRESIZE:
							{
								upNasStatusTohddManage(u8NasId, NAS_OVRESIZE);
							}
						break;
						case NAS_SIZECHANGE:
							{
								upNasStatusTohddManage(u8NasId, NAS_SIZECHANGE);
								CHddManage::Instance()->SetFormatFlag(RS_TRUE);	
								HDD_FORMAT_PARAM_S stHDDFormat = {};
								stHDDFormat.UserInfo = NULL;
								stHDDFormat.State = HDD_FORMAT_STATE_FORMATTING;
								stHDDFormat.HddBitmap = static_cast<RS_U32>(0x1) << NasidtoHddid(u8NasId);
								stHDDFormat.data = (RS_VOID*)m_pCHddManage;
								CreateDetachedThread(formatNasThread, (RS_VOID *)&stHDDFormat);
								do
								{
									DEBUG("nas%d formating please wait...\n",u8NasId);
									mSleep(1000);
								}while(stHDDFormat.State != HDD_FORMAT_STATE_COMPLETED)	;
								
								CHddManage::Instance()->SetFormatFlag(RS_FALSE);
								m_curNasStatus[u8NasId] = NAS_ONLINE;
							}
						break;
						case NAS_PATHBAD:
							{
								rfs_delete_mac(u8NasId, m_vstrNasPath[u8NasId].c_str());
								umountNas(u8NasId);
								upNasStatusTohddManage(u8NasId, NAS_PATHBAD);
							}
						break;
						case NAS_PATHMULT:
							{
								/**
 								 */
								// rfs_delete_mac(u8NasId, m_vstrNasPath[u8NasId].c_str());
								umountNas(u8NasId);
								upNasStatusTohddManage(u8NasId, NAS_PATHMULT);
							}
						break;
						default:
							break;
					}
					nasChangeOver();
					m_bchangeNasStatus = RS_FALSE;
				}

			}



			RS_VOID nasManage::changeNasStatus(const RS_U8& u8NasId, const NasNetStatus_E& newNasStatus)
			{
				
				DEBUG("nas%d mountFg:%d newstatusFg:%d m_curNasStatus:%d !!\n", u8NasId, m_vstrNasEnableFg[u8NasId],newNasStatus,m_curNasStatus[u8NasId]);
				NasManageLock lock(m_StatusChangeLock);
				if(m_vstrNasEnableFg[u8NasId])
				{
					//if(m_curNasStatus[u8NasId] != newNasStatus)
					{
						m_curNasStatus[u8NasId] = newNasStatus;
						m_bchangeNasStatus = RS_TRUE;
					}
				}
				else
				{
					m_curNasStatus[u8NasId] = NAS_NONE;
				}
				
			}

			RS_VOID* nasManage::formatNasThread(RS_VOID *param)
			{
				prctl(PR_SET_NAME, (unsigned long)"formatNasThread", 0,0,0);
				HDD_FORMAT_PARAM_S* pstFormatHdd = (HDD_FORMAT_PARAM_S*)param;
				CHddManage* pCHddManage = (CHddManage*)pstFormatHdd->data;
				pCHddManage->FormatHddThreadBody(pstFormatHdd);
				return NULL;
			}

			RS_BOOL nasManage::NasTest(const IpcSysJsonPara::NetworkHddInfo_t* pstInfo)
			{
				if(m_binit && pstInfo != nullptr)
				{
					NasManageLock lock(m_NasTestLock);
				    if (0 == mountNas(pstInfo,  static_cast<RS_S32>(8)))
				    {
						if(0 == umountNas(static_cast<RS_S32>(8)))
						{
							DEBUG("nas mount test success!\n");
				       		return RS_TRUE;
						}
				    }    
				}
				DEBUG("nas mount test fail!\n");
			    return RS_FALSE;
			}

			RS_VOID nasManage::upNasStatusTohddManage(const RS_U8& u8NasId, const NasNetStatus_E& enNasNetState)
			{
				hddinfo_t& curhddinfo 		= m_nasHddinfo[u8NasId];
				hddinfo_t& hddinfobk 		= CHddManage::Instance()->getHddinfoSt(NasidtoHddid(u8NasId));
				const IpcSysJsonPara::NASDeviceInfo_t* pstNASDeviceInfo = NULL;
				GetStructPtrM(pstNASDeviceInfo, IpcSysJsonPara::NASDeviceInfo_t, IpcSysJsonPara::TYPE_NAS_DEVICE);
				const IpcSysJsonPara::NetworkHddInfo_t &stNetworkHddInfo = pstNASDeviceInfo->NetHddInfo[u8NasId];
				//const IpcSysJsonPara::NetworkHddInfo_t& stNetworkHddInfo = getNasInfo(u8NasId);
			    switch (enNasNetState)
			    {
					case NAS_SIZECHANGE:
						{
							curhddinfo.FreeSize  = 0;
							curhddinfo.TotalSize = stNetworkHddInfo.MountSize << 10;
						}
			        case NAS_ONLINE:
			        	{
			        		rs_sprintf_s(curhddinfo.model, sizeof(curhddinfo.model), "NAS%d", u8NasId + 1);
						    rs_sprintf_s(curhddinfo.fw_rev, sizeof(curhddinfo.fw_rev), "-");
						    rs_sprintf_s(curhddinfo.serial_no, sizeof(curhddinfo.serial_no), "-");
							rs_sprintf_s(curhddinfo.DevName, sizeof(curhddinfo.DevName), "%s", m_vstrNasPath[u8NasId].c_str());
							curhddinfo.status = HDDS_OK;
							curhddinfo.exist = RS_TRUE;
							curhddinfo.FreeSize  = 0;
							curhddinfo.TotalSize = stNetworkHddInfo.MountSize << 10;
			        	}
			        break;
			        case NAS_OFFLINE:
			        	{
							curhddinfo.FreeSize	= 0;
				            curhddinfo.TotalSize = 0;
				            curhddinfo.status = HDDS_OFFLINE;
				            curhddinfo.exist = RS_FALSE;
				            curhddinfo.active = RS_FALSE;
				          	curhddinfo.GroupNr = -1;
							curhddinfo.FreeSize  = 0;
			        	}
			        break;
			        case NAS_NORMAL:
			        	{
			        		curhddinfo.FreeSize  = 0;
			            	curhddinfo.status = HDDS_OK;
			        	}
			        break;
			        case NAS_PATHMULT:
			        	{
			        		curhddinfo.FreeSize  = 0;
				            curhddinfo.status = HDDS_MULTIDEV;
			        	}
					break;
					case NAS_OVRESIZE:
			        	{
			        		curhddinfo.FreeSize  = 0;
				            curhddinfo.status = HDDS_OVERSIZE;
			        	}
					break;
					case NAS_PATHBAD:
			        	{
			        		curhddinfo.FreeSize  = 0;
				            curhddinfo.status = HDDS_BAD;
			        	}
			        break;
			        default:break;
				}


				DEBUG("Nasmanage curhddinfo[0].exist=%d, DevName=<%s>,status=%d",
		                    curhddinfo.exist, curhddinfo.DevName, curhddinfo.status);
				DEBUG("Hddmanage hddinfobk[0].exist=%d, DevName=<%s>,status=%d",
		                    hddinfobk.exist, hddinfobk.DevName, hddinfobk.status);
			
				
				if(0 != memcmp(&curhddinfo, &hddinfobk, sizeof(hddinfo_t)))
				{
					rs_memcpy_s(&hddinfobk, sizeof(hddinfo_t), &curhddinfo, sizeof(hddinfo_t));
				}
			    return;
			}



			RS_BOOL nasManage::AutoAddNas(const RS_U8& u8NasId, const    IpcSysJsonPara::NetworkHddInfo_t *pstNASDev)
			{
			    
				m_preMountNasStatus[u8NasId] = m_curNasStatus[u8NasId];
				if (pstNASDev->Enable == RS_TRUE && m_curNasStatus[u8NasId] != NAS_PATHMULT)
			    {
			    	DEBUG("info:handle:AutoAddNas NasStatus:%d\n",m_curNasStatus[u8NasId]);
			        if (0 == mountNas(pstNASDev, u8NasId))
			        {
						if(0 == rfs_file_mode(m_vstrNasPath[u8NasId].c_str()))
				    	{
							vector<RS_BOOL> isOverSize = judgeNasSize(pstNASDev,u8NasId);//zy
							if(!isOverSize[u8NasId])
							{
			        			changeNasStatus(u8NasId, NAS_ONLINE);
							}
							else
							{
								changeNasStatus(u8NasId, NAS_OVRESIZE);
							}
							return RS_TRUE;
				    	}
						else
						{
							umountNas(u8NasId);
						}
			        }
					changeNasStatus(u8NasId, NAS_OFFLINE);
					return RS_TRUE;
			    }
				return RS_FALSE;
			}

			RS_U32 nasManage::NasFreeSize(const RS_U8& u8NasId)
			{
				if(m_vstrNasEnableFg[u8NasId])
				{
					return hd_nas_size(m_vrootNasPath[u8NasId].c_str());
				}
				return 0;
			}

			RS_S32 nasManage::mountNas(const IpcSysJsonPara::NetworkHddInfo_t *pstInfo, const RS_U8& u8NasId)
			{
				if(pstInfo == nullptr)
				{
					return -1;
				}
				NasManageLock lock(m_MountChangeLock);

				if(m_vstrNasEnableFg[u8NasId] == RS_FALSE)
				{
					IpcSysJsonPara::NetworkHddInfo_t* pInfo = const_cast<IpcSysJsonPara::NetworkHddInfo_t *>(pstInfo);
				    RS_S32 ret = rfs_mount(pInfo->MountIP, pInfo->MountDir,pInfo->MountType, pInfo->UserName, pInfo->Password, u8NasId);
				    if (ret < 0)
				    {
				    	m_vstrNasEnableFg[u8NasId] = RS_FALSE;
				        DEBUG("nas%d mount err!\n", u8NasId);
				        return -1;
				    }
					m_vstrNasEnableFg[u8NasId] = RS_TRUE;
				    DEBUG("nas%d mount success!\n", u8NasId);
				}
			    return 0;
			 }

			RS_S32 nasManage::umountNas(const RS_U8& u8NasId)
			{
				NasManageLock lock(m_MountChangeLock);
				if (rfs_Umount(m_vrootNasPath[u8NasId].c_str()) < 0)
			    {
			       DEBUG("NAS%d umount failed\n!", u8NasId);
			       return -1;
			    }
			    
			    m_vstrNasEnableFg[u8NasId] = RS_FALSE;
			    return 0;
			}

			RS_VOID nasManage::reflashAllNasSize(const IpcSysJsonPara::NetworkHddInfo_t* pstNetHddInfo)
			{
				RS_U8 u8tmpNasId = 0;
				vector<RS_BOOL> allnas = judgeNasSize(pstNetHddInfo,0);//zy
				for(BOOST_AUTO(ptr, allnas.begin()); ptr != allnas.end(); ++ptr,++u8tmpNasId)
				{
					/*up oversize*/
					if(*ptr)
					{	
						changeNasStatus(u8tmpNasId, NAS_OVRESIZE);
					}
				}

			}

			vector<RS_BOOL> nasManage::judgeNasSize(const IpcSysJsonPara::NetworkHddInfo_t* pstNetHddInfo,const RS_U8& u8NasId)
			{
			    RS_U32 UsedSize = 0, FreeSize = 0;
				vector<RS_BOOL> isOverSize(MAX_NETHDD_NR, RS_FALSE);
				if(0 == NasFreeSize(u8NasId))
				{	
					std::for_each(isOverSize.begin(), isOverSize.end(), [](RS_BOOL &b){ b = RS_TRUE; });
					return isOverSize;
				}

			    for (RS_S32 i = 0; i < MAX_NETHDD_NR; i++)
			    {
			       // num = 0;
			        UsedSize = 0;
			        for(RS_S32 j = 0; j <= i; j++)
			        {
			            if(0 == strcmp(pstNetHddInfo[i].MountIP, pstNetHddInfo[j].MountIP))
			            {
			                UsedSize += pstNetHddInfo[j].MountSize;
			            }

			        }
			        FreeSize = hd_nas_size(m_vstrNasPath[i].c_str());
			        if(FreeSize < UsedSize)
			        {
			            isOverSize[i] = RS_TRUE;
			            DEBUG("nas%d oversize!, UsedSize = %d, FreeSize = %d\n", i, UsedSize, FreeSize);
			        }

				}
				return isOverSize;
			}

			RS_BOOL nasManage::getNasChangeFg()
			{
				NasManageLock lock(m_StatusChangeLock);
				return m_bChange;
			}

			RS_BOOL nasManage::getNasAddEnable()const
			{
				return m_bManualChange == 0 ? RS_TRUE:RS_FALSE;
			}

			RS_VOID nasManage::setNasWritableState(RS_BOOL writableState)
			{
				m_writableState = writableState;
			}

            RS_VOID nasManage::nasChangeStart()
            {
                DEBUG("nas change startFg:%d\n", m_bChange);

                if (!m_bChange)
                {
#ifdef _SUPPORT_INT_V3_
                    if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
                    {
                        if (AIDBEngine::self() != NULL)
                            AIDBEngine::self()->stop();
                        if (ACSDBEngine::self() != NULL)
                            ACSDBEngine::self()->stop();
                    }
#endif
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
                    CloudController::block();
#endif
                    m_pCMainThread->StopRecordThread();
                    m_pCFileManager->FSM_StopRfsWork();
                    CHddManage::Instance()->RemoveAllDisk();
                    m_bChange = RS_TRUE;
                }
            }

            RS_VOID nasManage::nasChangeOver()
            {
                DEBUG("nas change startFg:%d\n", m_bChange);

                if (m_bChange)
                {
                    CHddManage::Instance()->InitHddManage();
                    m_pCRecordManage->ResetHdd();
                    m_pCMainThread->StartRecordThread();
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
                    if (CloudController::isBlocked())
                    {
                        CloudController::unblock();
                    }
#endif
#ifdef _SUPPORT_INT_V3_
                    if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
                    {
                        if (AIDBEngine::self() != NULL)
                            AIDBEngine::self()->start();
                        if (ACSDBEngine::self() != NULL)
                            ACSDBEngine::self()->start();
                    }
#endif
                    m_bChange = RS_FALSE;
                }
            }

            RS_VOID nasManage::nasDelete(const RS_U8& u8NasId)
			{
				if(m_binit)
				{
				    nasChangeStart();
				    rfs_delete_mac(u8NasId, m_vstrNasPath[u8NasId].c_str());
				    umountNas(u8NasId);
					m_vstrNasEnableFg[u8NasId] = RS_FALSE;
					rs_memset_s(&m_nasHddinfo[u8NasId], sizeof(hddinfo_t), 0, sizeof(hddinfo_t));
				    nasChangeOver();
					DEBUG("delete nas:%d success!!\n", u8NasId);
			    }
			}

			RS_VOID nasManage::getMacaddr(string &str_mac)
			{
				str_mac.reserve(RFS_DEV_MAC_SIZE_NAS);
				RS_S8 s8Mac[32] = {};
                const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
				GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
				rs_sprintf_s(s8Mac, sizeof(s8Mac), "%02X-%02X-%02X-%02X-%02X-%02X",
										(pKeyParam->MacAddr[0] & static_cast<RS_S8>(0xFF)), (pKeyParam->MacAddr[1] & static_cast<RS_S8>(0xFF)), \
										(pKeyParam->MacAddr[2] & static_cast<RS_S8>(0xFF)), (pKeyParam->MacAddr[3] & static_cast<RS_S8>(0xFF)), \
										(pKeyParam->MacAddr[4] & static_cast<RS_S8>(0xFF)), (pKeyParam->MacAddr[5] & static_cast<RS_S8>(0xFF)))


				str_mac = s8Mac;
			}

			RS_BOOL nasManage::getTagFile(const RS_U8& u8NasId, RS_S8 *ps8Tag)
			{
			    RS_S32 s32fd = -1;
			    
			    if ((s32fd = open(m_vTagNasPath[u8NasId].c_str(), O_RDONLY)) < 0)
			    {
			         return RS_FALSE;
			    }
			    
			    if (RFS_USEFLAG_POS_NAS != lseek(s32fd, RFS_USEFLAG_POS_NAS, SEEK_SET))
			    {
			        DEBUG( "lseek err!\n");
			        close(s32fd);
			        return RS_FALSE;
			    }
				
			    if (RFS_DATA_SIZE_NAS != read(s32fd, ps8Tag, RFS_DATA_SIZE_NAS))
			    {
			        DEBUG( "read err!, dev_tag:%s\n", ps8Tag);
			    }

			    close(s32fd);
			    return RS_TRUE;
			}

			RS_BOOL nasManage::isMultDevOnline(const RS_U8& u8NasId)
			{
				RS_S8 s8CH[2][RFS_DATA_SIZE_NAS] = {0};
			    getTagFile(u8NasId, s8CH[0]);
			    ho::thread::sleep(6000);
			    getTagFile(u8NasId, s8CH[1]);
			    DEBUG("ch[0]:%s, ch[1]:%s\n", s8CH[0], s8CH[1]);
			    if (strncmp(s8CH[0], s8CH[1], RFS_DATA_SIZE_NAS))
			    {
			        return RS_TRUE;
			    }
				return RS_FALSE;
			}

			NasNetStatus_E nasManage::tryLoadNas(const RS_U8& u8NasId, const IpcSysJsonPara::NetworkHddInfo_t* pstNetHddInfo)
			{
				string str_mac;
			    getMacaddr(str_mac);
			    
			    RS_S32 s32ret = rfs_write_mac(u8NasId, str_mac.c_str());
				if (s32ret > 1)
			    {
			        
			        if (isMultDevOnline(u8NasId))
			        {
			        	RS_S32 s32level = 0;
			            DEBUG("nas%d Multiple devices connect to the same hdd\n", u8NasId);
			           	return NAS_PATHMULT;
			        }
			    }
				else if(s32ret == 1)
				{
					//rfs_write_mac(u8NasId, str_mac.c_str(), 1);
					
				    RS_U64 old_size = rfs_nas_used_space(m_vstrNasPath[u8NasId].c_str());
					if(old_size < 0 || old_size != pstNetHddInfo->MountSize)
					{
						DEBUG("nas%d size change!!\n", u8NasId);
						return NAS_SIZECHANGE;
					}
					DEBUG("nas%d online !!\n", u8NasId);
					return NAS_ONLINE;
				}
				DEBUG("nas%d try add fail!!\n", u8NasId);
			    return NAS_OFFLINE;
			}



			RS_VOID nasManage::NasParam(const IpcSysJsonPara::NASDeviceInfo_t *pstOld, const IpcSysJsonPara::NASDeviceInfo_t *pstNew)
			{
				if(!m_binit || pstOld == nullptr || pstNew == nullptr)
				{
					return;
				}
				NasManageLock lock(m_ManualChangeLock);
				m_bManualChange = RS_TRUE;
				for(RS_S32 i = 0; i < MAX_NETHDD_NR; ++i)
				{
					NasNetStatus_E status = NAS_OFFLINE;
					if(pstNew->NetHddInfo[i].Enable)
					{
						if(pstOld->NetHddInfo[i].Enable)
						{
							if(0 == memcmp(&pstOld->NetHddInfo[i], &pstNew->NetHddInfo[i], sizeof(IpcSysJsonPara::NetworkHddInfo_t)))
			            	{
			            		continue;
			                }
						}
											
						status = handleManualNasParam(i, pstOld, pstNew);
					}
					else
					{
						if(m_vstrNasEnableFg[i])
						{
							nasDelete(i);
						}
						//m_vstrNasEnableFg[i] = RS_FALSE;
			       		continue;
					}
					
					changeNasStatus(i, status);
					HandlechangeNasStatus(i);
			    }

				//reflashAllNasSize(pstNew->NetHddInfo);
				m_bManualChange = RS_FALSE;
			}



			NasNetStatus_E nasManage::handleManualNasParam(const RS_U8& u8NasId, const IpcSysJsonPara::NASDeviceInfo_t *pstOld, const IpcSysJsonPara::NASDeviceInfo_t *pstNew)
			{
				NasNetStatus_E status = NAS_OFFLINE;
				if(0 == pstNew->NetHddInfo[u8NasId].MountSize)
				{
                   	if(pstNew->NetHddInfo[u8NasId].Enable)
					{
						if(!pstOld->NetHddInfo[u8NasId].Enable)
						{
							mountNas(&pstNew->NetHddInfo[u8NasId], u8NasId);
						}
					}

                    RS_U32 u32freeSize = NasFreeSize(u8NasId);
					if(0 == u32freeSize)
					{
						status = NAS_OVRESIZE;
					}
					else
					{
						IpcSysJsonPara::NASDeviceInfo_t* pstNASDeviceInfo = const_cast<IpcSysJsonPara::NASDeviceInfo_t*>(pstNew);
						pstNASDeviceInfo->NetHddInfo[u8NasId].MountSize = u32freeSize - 8;
						setNasInfo(u8NasId, pstNASDeviceInfo->NetHddInfo[u8NasId]);
					}
					
					DEBUG("nas%d set mountSize:0 usr defualt free size:%d!!\n", u8NasId, u32freeSize - 8);
				}

				if(0 != pstNew->NetHddInfo[u8NasId].MountSize)
				{
					if (  strcmp(pstOld->NetHddInfo[u8NasId].MountIP, pstNew->NetHddInfo[u8NasId].MountIP)
					   || strcmp(pstOld->NetHddInfo[u8NasId].MountDir, pstNew->NetHddInfo[u8NasId].MountDir)
					   || (pstOld->NetHddInfo[u8NasId].MountType != pstNew->NetHddInfo[u8NasId].MountType)
					   || strcmp(pstOld->NetHddInfo[u8NasId].UserName, pstNew->NetHddInfo[u8NasId].UserName)
					   || strcmp(pstOld->NetHddInfo[u8NasId].Password, pstNew->NetHddInfo[u8NasId].Password))
					{
						DEBUG("nas%d change dir mount !!\n", u8NasId);
						nasChangeStart();
			       		umountNas(u8NasId);
						if(0 == mountNas(&pstNew->NetHddInfo[u8NasId], u8NasId))
						{
		                	status = tryLoadNas(u8NasId, &pstNew->NetHddInfo[u8NasId]);
						}
						else
						{
							rs_memset_s(&m_nasHddinfo[u8NasId], sizeof(hddinfo_t), 0, sizeof(hddinfo_t));
							nasChangeOver();
						}
		            }
					else
					{
			            if(pstOld->NetHddInfo[u8NasId].MountSize != pstNew->NetHddInfo[u8NasId].MountSize)
			            {
			            	DEBUG("nas%d just change size !!\n", u8NasId);
							status = NAS_SIZECHANGE;
			            }
		            }
				}

				return status;
			}

			RS_S32 nasManage::isTagFileIllegalk(const RS_S32& u8NasId, RS_U32 &u32length)
			{
				RS_S32 s32fd = 0;
				string madaddr;
				getMacaddr(madaddr);
				if(0 == rfs_file_mode(m_vTagNasPath[u8NasId].c_str()))
				{
					s32fd = open(m_vTagNasPath[u8NasId].c_str(), O_RDWR);
				}

				if(s32fd == 0)
				{
					if (EFS_NAS_OFFLINE == rfs_write_mac(u8NasId, madaddr.c_str(), 1))
					{
						s32fd = 0;
					}
					else
					{
						s32fd = open(m_vTagNasPath[u8NasId].c_str(), O_RDWR);
					}
				}

				if(s32fd > 0)
				{
					u32length = lseek(s32fd, 0, SEEK_END);
					if (0 == u32length || u32length > 512) 
					{
						DEBUG("nas%d tag file lseek err!length=%d\n", u8NasId,u32length);
						if (EFS_NAS_OFFLINE == rfs_write_mac(u8NasId, madaddr.c_str(), 1))
						{
							close(s32fd);
							s32fd = 0;
						}

					}
				}

				return s32fd;
			}

			RS_BOOL nasManage::checkNas(const RS_U8& u8NasId, const RS_U8& u8tag)
			{
				DEBUG("info:handle:checkNas NasStatus:%d\n",m_curNasStatus[u8NasId]);
				RS_S32 s32Tag[3] = {0, u8tag, 0};

				if (RS_FALSE == isNasWritableState())
				{
					DEBUG("nas%d has removed\n", u8NasId);
					changeNasStatus(u8NasId, NAS_OFFLINE);
					return RS_FALSE;
				}
					
				if (isNasLinkandStatFault(u8NasId))
				{
					DEBUG("nas%d has removed\n", u8NasId);
					changeNasStatus(u8NasId, NAS_OFFLINE);
					return RS_FALSE;
				}

				if(isNasPathStatFault(u8NasId))
				{
					DEBUG("nas%d path has fault\n", u8NasId);
					changeNasStatus(u8NasId, NAS_OFFLINE);
					return RS_FALSE;
				}

				if(1)
				{	
					string madaddr;
					getMacaddr(madaddr);
					RS_S8 s8data[512] = {0};
					RS_U32 u32length = 0;
					RS_S32 fd = isTagFileIllegalk(u8NasId, u32length);
					if(0 != fd)
					{	 
						
						RS_S32 s32Ret = rfs_deal_nas_tag(fd, s8data, u32length);
						if (s32Ret >= 0)
						{
							if((0 != s32Ret) && strncmp(&s8data[RFS_ALL_MAC_POS_NAS], madaddr.c_str(), RFS_DEV_MAC_SIZE_NAS)) 
							{
								DEBUG("nas%d device conflict %s - %s!\n", u8NasId, &s8data[RFS_ALL_MAC_POS_NAS], madaddr.c_str());
								changeNasStatus(u8NasId, NAS_PATHMULT);
								close(fd);
								return RS_FALSE;
							}
							else if(0 == s32Ret && 0 == u32length && m_preMountNasStatus[u8NasId] != NAS_PATHBAD)
							{
								DEBUG("nas%d status is occupy! because another ipc use the same path\n", u8NasId);
								changeNasStatus(u8NasId, NAS_PATHMULT);
								close(fd);
								return RS_FALSE;
							}
							else
							{
								m_preMountNasStatus[u8NasId] = NAS_NONE;
                                 
								if (EFS_NAS_OFFLINE == rfs_write_nas_tag(fd, s32Tag, madaddr.c_str(), 4))
								{
									DEBUG("nas! device offine\n");
									changeNasStatus(u8NasId, NAS_OFFLINE);
									close(fd);
									return RS_FALSE;
								}
							}		
						}
						else if (EFS_NAS_OFFLINE == s32Ret)
						{
							DEBUG("nas! device offine\n");
							changeNasStatus(u8NasId, NAS_OFFLINE);
							close(fd);
							return RS_FALSE;
						}
						close(fd);
					}	 
					else
					{
						DEBUG("nas! device offine\n");
						changeNasStatus(u8NasId, NAS_OFFLINE);
						return RS_FALSE;
					}

				}

				if(isNasFlCntFault(u8NasId))
				{
					DEBUG("nas! path offine\n");
					changeNasStatus(u8NasId, NAS_PATHBAD);
					return RS_FALSE; 
				}
				
				return RS_TRUE; 
			}

			RS_BOOL nasManage::isNasLinkandStatFault(const RS_U8& u8NasId)
			{		
				bool islink = false;
				int cnt = 0;
				do
				{
					islink = _islinknas(u8NasId);
					if (islink)
					{
						return RS_FALSE;
					}
					DEBUG("nas cnt:%d,Link:%d\n",cnt,islink);
					sleep(1);
					cnt++;
				}
				while(cnt < 3);

				return RS_TRUE;
			}

			bool nasManage::_islinknas(const RS_U8& u8NasId)
			{
				const IpcSysJsonPara::NASDeviceInfo_t* pstNASDeviceInfo = NULL;
				GetStructPtrM(pstNASDeviceInfo, IpcSysJsonPara::NASDeviceInfo_t, IpcSysJsonPara::TYPE_NAS_DEVICE);
				const IpcSysJsonPara::NetworkHddInfo_t &stNetworkHddInfo = pstNASDeviceInfo->NetHddInfo[u8NasId];
				//const IpcSysJsonPara::NetworkHddInfo_t& stNetworkHddInfo = getNasInfo(u8NasId);
				int itmpFd = socket(AF_INET, SOCK_STREAM, 0);
				if (itmpFd < 0)
				{
					return false;
				}

				int itmpVal = fcntl(itmpFd, F_GETFL, 0);
				if (itmpVal < 0)
				{
					close(itmpFd);
					return false;
				}

				if (fcntl(itmpFd, F_SETFL, itmpVal | O_NONBLOCK) < 0)
				{
					close(itmpFd);
					return false;
				}

				int itmpPort = stNetworkHddInfo.MountType == 0 ? m_nfsSport:m_cifSport;
				struct sockaddr_in sttmpSvAddr;
				bzero(&sttmpSvAddr, sizeof(sttmpSvAddr));
				sttmpSvAddr.sin_family = AF_INET;
				sttmpSvAddr.sin_port = htons(itmpPort);

				char arctmpIp[64] = {};
			    rs_sprintf_s(arctmpIp, sizeof(arctmpIp), "%d.%d.%d.%d",
					            stNetworkHddInfo.MountIP[0],
					            stNetworkHddInfo.MountIP[1],
					            stNetworkHddInfo.MountIP[2],
					            stNetworkHddInfo.MountIP[3]);
				inet_aton(arctmpIp, &sttmpSvAddr.sin_addr);
				int itmpRet = connect(itmpFd, (struct sockaddr*)&sttmpSvAddr, sizeof(struct sockaddr_in));
				if (-1 != itmpRet || EINPROGRESS == errno)
				{
					fd_set cltmpRSet, cltmpWSet;
					FD_ZERO(&cltmpRSet);
					FD_ZERO(&cltmpWSet);
					FD_SET(itmpFd, &cltmpRSet);
					FD_SET(itmpFd, &cltmpWSet);
					struct timeval sttmpTm = {2, 0};  
					itmpRet = select(itmpFd + 1, &cltmpRSet, &cltmpWSet, NULL, &sttmpTm);
					if (itmpRet <= 0)
					{
						itmpRet = -1;
					}
					else
					{
						if (FD_ISSET(itmpFd, &cltmpRSet) && FD_ISSET(itmpFd, &cltmpWSet))
						{
							int itmpErr = -1;
							socklen_t itmpOptLen = sizeof(itmpErr);
							itmpRet = getsockopt(itmpFd, SOL_SOCKET, SO_ERROR, &itmpErr, &itmpOptLen);
							if (0 != itmpRet || 0 != itmpErr)
							{
								itmpRet = -1;
							}
							else
							{
								itmpRet = 0;
							}
						}
						else if (!FD_ISSET(itmpFd, &cltmpRSet) && FD_ISSET(itmpFd, &cltmpWSet))
						{
							itmpRet = 0;
						}
						else
						{
							itmpRet = -1;
						}
					}
				}

				close(itmpFd);
				return (0 == itmpRet) ? true:false;
			}

			RS_BOOL nasManage::isNasPathStatFault(const RS_U8& u8NasId)
			{
				return _isrepnas(u8NasId) ? RS_FALSE:RS_TRUE;
			}

			bool nasManage::_isrepnas(const RS_U8& u8NasId)
			{
			    struct stat sttmpStat;
			    int itmpRet = stat(m_vrootNasPath[u8NasId].c_str(), &sttmpStat);
			    if (-1 == itmpRet && ESTALE == errno)
			    {
			        return false;
			    }

				return true;
			}

			RS_BOOL nasManage::isNasFlCntFault(const RS_U8& u8NasId)
			{
				hddinfo_t& hddinf = CHddManage::Instance()->getHddinfoSt(u8NasId);
				if(hddinf.status == HDDS_OK)
				{
					RS_U32 itmpCrtCnt = rfs_get_disk_filenr(NasidtoHddid(u8NasId)) + static_cast<RS_U32>(RFSSOIDPART);
					unsigned int itmpGetCnt1 = _isGtFlCntnas(u8NasId);
					DEBUG("nas%d pathnum=%d itmpCrtCnt=%d has\n", u8NasId,itmpCrtCnt,itmpGetCnt1);
					return itmpCrtCnt == itmpGetCnt1 ? RS_FALSE:RS_TRUE;
				}
				return RS_FALSE;
			}

			unsigned int nasManage::_isGtFlCntnas(const RS_U8& u8NasId)
			{
				int itmpCnt = 0;
			    DIR* pstDir = opendir(m_vstrNasPath[u8NasId].c_str());
			    if (pstDir)
			    {
			        struct dirent *psttmpDirent = nullptr;
			        while (nullptr != (psttmpDirent = readdir(pstDir)))
			        {
			            if (0 == strncmp(psttmpDirent->d_name, "index", strlen("index"))
							|| 0 == strncmp(psttmpDirent->d_name, "file", strlen("file"))
			                || 0 == strncmp(psttmpDirent->d_name, "label", strlen("label"))
			                || 0 == strncmp(psttmpDirent->d_name, "log", strlen("log")))
			            {
			                itmpCnt++;
			      		}
			        }
					closedir(pstDir);
			    }		
				return itmpCnt;
			}

			RS_BOOL nasManage::isNasWritableState()
			{
				return m_writableState;
			}
		}
	}
}

