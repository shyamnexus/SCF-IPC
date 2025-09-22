/************************************************************
	
	FileName: hddmanage.cpp
	Author:        Version :          Date:
	Description:    
	Version:         
	Function List:  
	1.  、U 、eSATA、SD        cpp  
	History:         
	<author>  <time>   <version >   <desc>
************************************************************/
#define BOOST_BIND_GLOBAL_PLACEHOLDERS
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/mount.h>
#include "alarmlist.h"
#include "commondebug.h"
#include "hddmanage.h"
#include "hdd_lib.h"
#include "mainthread.h"
#include "upgrade.h"
#include "bitoperation.h"
#include "mediamanage.h"
#include "filemanage.h"
#include "network_log.h"
#include "log.h"
#include "WatchDog.h"
#ifdef _SUPPORT_INT_V3_
#include "dbintf.h"
#include "aidbengine.h"
#include "acsdbengine.h"
#endif
#ifdef _SUPPORT_NETHDD_
#include "nasmanage.h"
#endif
#include "cmder.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_cloud.h"
#endif
#ifdef USE_IOSERVICE_POOL
#include "ioservice_pool.h"
#else
#include <hl/net_driver.h>
#endif
#include "alarmmanage.h"
#include "systimemanage.h"
#ifdef _SUPPORT_RSP2P_
#include "rs_p2p_intf.h"
#endif
#include "recordmanage.h"
#ifdef _SUPPORT_CLOUDSTORAGE_
#include "cloudcontroller.h"
#endif
#include "NewEventAlarm.h"

CHddManage* CHddManage::m_pInstance = NULL;
CHddManage *CHddManage::Instance()
{
    if(!m_pInstance)
    {
        m_pInstance = new CHddManage;
    }

    return m_pInstance;
}

static RS_VOID DealWithSpace(RS_S8 *src, RS_S8 *dst, int dst_sz)
{
	RS_S32 flag = 0;
	RS_S8 buf[64];
	RS_U32 i = 0, j = 0;

	rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
	for (i = 0; i < strlen(src); i++)
	{
		if (src[i] <= 0x20)
		{
			if (flag)
				break;
			continue;
		}
		else
		{
			buf[j++] = src[i];
			flag = 1;
		}
	}

	if (j)
	{
		rs_strcpy_s(dst, dst_sz, buf);
	}
}
RS_VOID CHddManage::GetPartitionDevName(const RS_S8 *hdddev, RS_S8 *ext2, int ext2_sz)
{
	RS_S8 s8Cmd[16] = {0};
#if defined(__PLATFORM_NT9852X__)
	rs_strcpy_s(ext2, ext2_sz, "/dev/mmcblk1p1");
	rs_strcpy_s(s8Cmd,sizeof(s8Cmd), "mdev -s");
#else
	rs_strcpy_s(ext2, ext2_sz, "/dev/mmcblk0p1");

	#if defined(__PLATFORM_MTK_SSC327DE__) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_MTK_SSC339G__) || \
        defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_NT9856X__)
	rs_strcpy_s(s8Cmd, sizeof(s8Cmd),"mdev -s");
	#else
	rs_strcpy_s(s8Cmd,sizeof(s8Cmd), "udevstart");
	#endif
#endif

#if defined(EXTEND_HDD_PARTITION)
    struct stat statbuf;
	if(lstat(ext2, &statbuf) == 0)
	{
		if(S_ISBLK(statbuf.st_mode))
		{
			//DEBUG("dev:%s is exist!", ext2);
		}
		else
		{
			DEBUG("dev:%s is not a block dev!", ext2);
		}
	}
	else
	{
		DEBUG("dev:%s is not exist!", ext2);
		Cmder::system(s8Cmd);
		sleep(2);
	}
#endif
}
RS_VOID CHddManage::GetRawPartitionDevName(const RS_S8 *hdddev, RS_S8 *ext2, int ext2_sz)
{
	RS_S8 s8Cmd[16] = {0};
#if defined(__PLATFORM_NT9852X__)
	rs_strcpy_s(ext2, ext2_sz, "/dev/mmcblk1p2");
	rs_strcpy_s(s8Cmd, sizeof(s8Cmd),"mdev -s");
#else 
	rs_strcpy_s(ext2, ext2_sz, "/dev/mmcblk0p2");
#if defined(__PLATFORM_MTK_SSC327DE__) || defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__)
	rs_strcpy_s(s8Cmd, sizeof(s8Cmd),"mdev -s");
	#else
	rs_strcpy_s(s8Cmd, sizeof(s8Cmd),"udevstart");
	#endif
#endif

#if defined(EXTEND_HDD_PARTITION)
    struct stat statbuf;
	if(lstat(ext2, &statbuf) == 0)
	{
		if(S_ISBLK(statbuf.st_mode))
		{
			//DEBUG("dev:%s is exist!", ext2);
		}
		else
		{
			DEBUG("dev:%s is not a block dev!", ext2);
		}
	}
	else
	{
		DEBUG("dev:%s is not exist!", ext2);
		Cmder::system(s8Cmd);
		sleep(2);
	}
#endif
}

CHddManage::CHddManage()
{
	pthread_mutex_init(&m_HddLock, NULL);
	pthread_mutex_init(&m_HddFormatFlagLock, NULL);
	pthread_mutex_init(&m_HddInfoLock, NULL);
	rs_memset_s(m_aMountStat, (MAX_USB_NR + MAX_ESATA_NR) * MOUNT_DIR_NR, 0, (MAX_USB_NR + MAX_ESATA_NR) * MOUNT_DIR_NR);
	rs_memset_s(m_HddInfo, sizeof(hddinfo_t)*MAX_REC_HDD_NUM, 0, sizeof(hddinfo_t)*MAX_REC_HDD_NUM);
	m_bHddFormat = RS_FALSE;
	m_bRfsInit = RS_FALSE;
	m_s32EncoderBytesPerSec = 0;
	m_HDDFormatPercent = 0;
	m_HDDSFreeSizeLimits = RS_FALSE;
}

CHddManage::~CHddManage()
{
	pthread_mutex_destroy(&m_HddLock);
	pthread_mutex_destroy(&m_HddFormatFlagLock);
	pthread_mutex_destroy(&m_HddInfoLock);
}

RS_BOOL CHddManage::ProbeHardDiskForUdev(RS_S32 HddId, char *ps8DevName, char *ps8Ext2Name)
{
    struct stat statbuf;
	RS_S8 path[128]={0};
#if defined(__PLATFORM_NT9852X__)
	rs_strcpy_s(path, sizeof(path), "/dev/mmcblk1");
#else 
	rs_strcpy_s(path, sizeof(path), "/dev/mmcblk0");
#endif
	if (lstat(path, &statbuf) == 0)
	{
		if (S_ISBLK(statbuf.st_mode))
		{
            if (ps8DevName)
            {
                rs_strncpy_s(ps8DevName, MAX_HDDDEVNAME_LEN, path, MAX_HDDDEVNAME_LEN - 1);
                if (ps8Ext2Name)
                {
                    GetPartitionDevName(ps8DevName, ps8Ext2Name, MAX_HDDDEVNAME_LEN);
                }
            }
			return RS_TRUE;
		}
		else
		{
			DEBUG("%s is not exist!", path);
			return RS_FALSE;
		}
	}
	return RS_FALSE;
}

RS_S32 CHddManage::UpdateHddStatus()
{	
	RS_S32 i, active,count=0;
	disk_status_t ds = {0};
	static int oldstatus[MAX_REC_HDD_NUM] = {-1};
	static int oldexit[MAX_REC_HDD_NUM] = {-1};
	bool needPush = false;
	if(GetFormatFlag() == RS_TRUE)
	{
		DEBUG("[SDCARD] UpdateHddStatus failed");
		return -1;
	}
	pthread_mutex_lock(&m_HddLock);
	for (i = 0; i < GetMaxHddNum(); i++)
	{
		if(m_HddInfo[i].exist == RS_FALSE)
		{
			if(oldexit[i] != m_HddInfo[i].exist)
			{
				oldexit[i] = m_HddInfo[i].exist;
				DEBUG("oldexit[i]:%d",oldexit[i]);
				needPush = true;	
			}
			continue;
		}
		if(m_HddInfo[i].status >= HDDS_OK && m_HddInfo[i].status <= HDDS_BAD)
		{
			rfs_get_disk_status(i, &ds, &active);
			pthread_mutex_lock(&m_HddInfoLock);
			m_HddInfo[i].FreeSize = ds.free_size;
			m_HddInfo[i].active = active ? RS_TRUE : RS_FALSE;
			switch (ds.status)
			{
                case RFS_DISK_STATUS_OK:
					m_HddInfo[i].status = HDDS_OK;
					break;
                case RFS_DISK_STATUS_OVERWRITE:
					m_HddInfo[i].status = HDDS_FULL;
					break;
                case RFS_DISK_STATUS_RDONLY:
					m_HddInfo[i].status = HDDS_RDONLY;
					break;
                case RFS_DISK_STATUS_BAD:
					m_HddInfo[i].status = HDDS_BAD;
					break;
                case RFS_DISK_STATUS_OFFLINE:
                    if(i<1)
					    m_HddInfo[i].status = HDDS_CONNECTING;
					break;
				default:
					m_HddInfo[i].status = HDDS_NONE;
					break;
			}
			if (m_HddInfo[i].status > HDDS_OK)
			{
				count++;
			}

			if (m_HddInfo[i].status == HDDS_FULL && m_HddInfo[i].FreeSize > 0)
			{
				m_HddInfo[i].status = HDDS_OK;
			}
			pthread_mutex_unlock(&m_HddInfoLock);
			
			if(oldstatus[i] != (int)m_HddInfo[i].status)
			{
				DEBUG("OLD HDD STATUS = %d, NEW HDD STATUS = %d", oldstatus[i], (int)m_HddInfo[i].status);
				oldstatus[i] = (int)m_HddInfo[i].status;
				needPush = true;
			}
			if(oldexit[i] != m_HddInfo[i].exist)
			{
				oldexit[i] = m_HddInfo[i].exist;
				needPush = true;	
			}
	
		}
	}
	pthread_mutex_unlock(&m_HddLock);
	
	if(needPush)
	{
	#ifdef _SUPPORT_RS_CLOUD_
		RsCloud::Instance()->PushDevStatus();
	#endif
	}
	return 0;
}

RS_U64 CHddManage::GetHddSize(RS_S32 s32HddId)
{
	return hd_get_disksize(m_HddInfo[s32HddId].DevName);
}

RS_BOOL CHddManage::GetHddStateInfo(RS_S32 HddId, HDD_STATE_E *pState,
		RS_U64 *pTotalSize, RS_U64 *pTotalTime, RS_U64 *pFreeSpace, RS_U64 *pFreeTime, RS_S32 *pactive)
{	
	if (HddId < 0 || HddId >= GetMaxHddNum() || pState == NULL ||\
		pTotalSize == NULL || pFreeSpace == NULL || pFreeTime == NULL)
	{
		return RS_FALSE;
	}

	RS_S32 s32TotalEncoderBytesPerSec = 0;

	pthread_mutex_lock(&m_HddInfoLock);
	*pState = m_HddInfo[HddId].status;
	*pTotalSize = (RS_U64)m_HddInfo[HddId].TotalSize << 20;
	*pFreeSpace = (RS_U64)m_HddInfo[HddId].FreeSize << 20;
	if (pactive)
	{
		*pactive = m_HddInfo[HddId].active ? 1 : 0;
	}
	pthread_mutex_unlock(&m_HddInfoLock);

    const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
	GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
	if(pRecGenParam->RecStreamMode == 0)
	{
        const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
		GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);	
		for(RS_S32 i = 0; i < GetMaxChnNum(); i++)
		{
			if(pMainStream[i].BitrateMode == 0)
			{
				s32TotalEncoderBytesPerSec += MediaManage::GetMainStreamBitrate((MAIN_BitrateMode_E)pMainStream[i].Bitrate);
			}
			else
			{
				s32TotalEncoderBytesPerSec += pMainStream[i].CustomBitrate;
			}
		}
	}
	else
	{
        const IpcSysJsonPara::SubStreamParam_t* pSubStream = NULL;
		GetStructPtrM(pSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);	
		for(RS_S32 i = 0; i < GetMaxChnNum(); i++)
		{
			if(pSubStream[i].BitrateMode == 0)
			{
				s32TotalEncoderBytesPerSec += MediaManage::GetSubStreamBitrate((SUB_BitrateMode_E)pSubStream[i].Bitrate);
			}
			else
			{
				s32TotalEncoderBytesPerSec += pSubStream[i].CustomBitrate;
			}
		}
		
	}
	
	s32TotalEncoderBytesPerSec = (s32TotalEncoderBytesPerSec / 8)*1024;

	m_s32EncoderBytesPerSec = s32TotalEncoderBytesPerSec;
	if(s32TotalEncoderBytesPerSec == 0)
	{
		s32TotalEncoderBytesPerSec = (GetMaxChnNum() * (2 << 20) / 8);
	}
	
	*pFreeTime = (*pFreeSpace) / s32TotalEncoderBytesPerSec;
	*pTotalTime = (*pTotalSize) / s32TotalEncoderBytesPerSec;

	return RS_TRUE;
}

RS_VOID CHddManage::SetSDStatus(HDD_STATE_E enStatus)
{
	pthread_mutex_lock(&m_HddInfoLock);

	if(m_HddInfo[0].exist)
	{
		m_HddInfo[0].status = enStatus;
	}
	
	pthread_mutex_unlock(&m_HddInfoLock);
}

RS_S32 CHddManage::GetValidHddNum()
{
	RS_S32 validHddNum = 0;
	pthread_mutex_lock(&m_HddInfoLock);
	validHddNum = m_ValidHdd;
	pthread_mutex_unlock(&m_HddInfoLock);
	return validHddNum;
}

RS_VOID CHddManage::SetHddLocked(bool b)
{
	if (b) 
	{
		pthread_mutex_lock(&m_HddLock);
	}
	else
	{
		pthread_mutex_unlock(&m_HddLock);
	}
}

RS_BOOL CHddManage::GetHddState(HDD_STATE_E *pState)
{	
	RS_S32 i = 0;
	if (pState)
	{
		pthread_mutex_lock(&m_HddInfoLock);
		for (i = 0; i < GetMaxHddNum(); i++)
		{
			pState[i] = m_HddInfo[i].status;
		}
		pthread_mutex_unlock(&m_HddInfoLock);
		return RS_TRUE;
	}
	return RS_FALSE;
}

RS_S32 CHddManage::GetDiskIdentity(RS_S32 HddId, RS_S8 model[40], RS_S8 fw_rev[8], RS_S8 serial_no[20])
{
	if (m_HddInfo[HddId].exist)
	{
		rs_memcpy_s(model, 40, m_HddInfo[HddId].model, 40);
		rs_memcpy_s(fw_rev, 8, m_HddInfo[HddId].fw_rev, 8);
		rs_memcpy_s(serial_no, 20, m_HddInfo[HddId].serial_no, 20);
		return 0;
	}
	
	DEBUG("disk:%d not exist!\n", HddId);
	return -1;
}

RS_S32 CHddManage::FormatHddThreadBody(RS_VOID *para)
{
	prctl(PR_SET_NAME, (unsigned long)"FormatHddBody", 0,0,0);
	RS_S32 s32HddId;
	RS_S32 s32formatHddNum = 0;
	RS_S32 s32Result = 0;
	HDD_FORMAT_PARAM_S *pHddFormat = (HDD_FORMAT_PARAM_S *)para;

	if(NULL == CFileManage::Instance())
	{
		DEBUG( "m_pFileManager error!\n");
		return -1;
	}
	
#if defined(EXTEND_HDD_PARTITION)
	RS_U64 DiskSize = 0;
	RS_U64 part_percent[2] = {0};
	RS_U64 part_size[2] = {0};
	RS_U8 part_type[4] = {1};
#endif
	
	pHddFormat->State = HDD_FORMAT_STATE_FORMATTING;
	ALARM_INFO_S stAlarmInfo;
	rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
	stAlarmInfo.AlarmType = STORAGE_DISK_REFRESH_E;

	CFileManage::Instance()->FSM_StopRfsWork();
	
	RemoveAllDisk();
	
	pthread_mutex_lock(&m_HddLock);
	for (s32HddId = 0; s32HddId < MAX_HDD_NUM; s32HddId++)
	{
		 
		WatchDog::Instance()->feed();
		 
		if(CHK_BIT(&pHddFormat->HddBitmap, s32HddId) && m_HddInfo[s32HddId].exist)
		{
			s32formatHddNum++;
			pHddFormat->ActiveHdd = s32HddId;

			RS_U64 reserve_size = 0;
			
			if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
			{
	        	DiskSize = hd_get_disksize(m_HddInfo[s32HddId].DevName);

	        	if (0 == DiskSize) 
	        	{
					pHddFormat->Percent = 100;
					pHddFormat->Result[s32HddId] = HFR_FAILED;
					DEBUG("hd get disk %s size failed!\n", m_HddInfo[s32HddId].DevName);
	        		continue;
	        	}

				 
	        	if(DiskSize <= 2*1024*1024*1024LL)
	        	{
					reserve_size = EXT4_PARTITION_SIZE;

					IpcSysJsonPara::FuncSwitch_t* pstTmpFuncSwitch = const_cast<IpcSysJsonPara::FuncSwitch_t*>(pIpcJParmManage().getFuncSwitch());
					pstTmpFuncSwitch->SupportAIv2Analisys = RS_FALSE;
	        	}
	        	else
	        	{
					reserve_size = DiskSize/4;

					 
					if(reserve_size > EXT4_PARTITION_MAX_SIZE)
					{
						reserve_size = EXT4_PARTITION_MAX_SIZE;
					}
				}
			}
			else
			{
				reserve_size = EXT4_PARTITION_SIZE;
			}
			
			HDD_STATE_E eHddState = m_HddInfo[s32HddId].status;
			m_HddInfo[s32HddId].status = HDDS_FORMATTING;
			newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
			if (hd_format_disk_to_rfs(m_HddInfo[s32HddId].DevName, FS_TYPE_RAW, 32, 0, reserve_size, 0) > 0)
			{
				DEBUG("rfs_format(%s) success!\n", m_HddInfo[s32HddId].DevName);
				sync();
			}
			else
			{
				DEBUG("rfs_format(%s) failed!\n", m_HddInfo[s32HddId].DevName);
				pHddFormat->Percent = 100;
				pHddFormat->Result[s32HddId] = HFR_FAILED;
				s32Result = -1;
				continue;
			}
#if defined(EXTEND_HDD_PARTITION)
			RS_S32 part_count = 1;
			
			if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
			{
				part_count = 2;

				 
				part_percent[0] = DiskSize - reserve_size;
				part_size[0] = reserve_size/4;

				 
				part_percent[1] = DiskSize - ((reserve_size * 3) / 4);
				part_size[1] = reserve_size*3/4;
			}
			else
			{
				DiskSize = hd_get_disksize(m_HddInfo[s32HddId].DevName);
	        	if (0 == DiskSize) 
	        	{
					pHddFormat->Percent = 100;
					pHddFormat->Result[s32HddId] = HFR_FAILED;
					DEBUG("hd get disk %s size failed!\n", m_HddInfo[s32HddId].DevName);
	        		continue;
	        	}

				part_percent[0] = DiskSize - EXT4_PARTITION_SIZE;
				part_size[0] = EXT4_PARTITION_SIZE;
			
				DEBUG("EXT4_PARTITION_SIZE:%lld\n", (long long)EXT4_PARTITION_SIZE);
			}

		#if defined(__PLATFORM_AX620__) //|| defined(__PLATFORM_NT9856X__)
			if (hd_fdisk(m_HddInfo[s32HddId].DevName, part_count, part_percent, part_type, part_size, DiskSize,1))
		#else
			if (hd_fdisk(m_HddInfo[s32HddId].DevName, part_count, part_percent, part_type, part_size, DiskSize))
		#endif
			{
				pHddFormat->Percent = 100;
				pHddFormat->Result[s32HddId] = HFR_FAILED;
				DEBUG("hd parted %s failed!\n", m_HddInfo[s32HddId].DevName);
        		s32Result = -1;
        		continue;
        	}

			sleep(5);
			GetPartitionDevName(m_HddInfo[s32HddId].DevName, m_HddInfo[s32HddId].Ext2PartitionDevName, sizeof(m_HddInfo[s32HddId].Ext2PartitionDevName));

			if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
			{
				GetRawPartitionDevName(m_HddInfo[s32HddId].DevName, m_HddInfo[s32HddId].RawPartitionDevName, sizeof(m_HddInfo[s32HddId].DevName));
			}

#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
#ifdef __PLATFORM_MTK_SSC369G__
            if (hd_format_partition(m_HddInfo[s32HddId].Ext2PartitionDevName, FS_TYPE_EXT4, 4) ||
                (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys &&
                 rfs::format(m_HddInfo[s32HddId].RawPartitionDevName, std::string(), rfs::BlockSizeE::_256)))
#else
            if (hd_format_partition(m_HddInfo[s32HddId].Ext2PartitionDevName, FS_TYPE_EXT4) ||
                (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys &&
                 rfs::format(m_HddInfo[s32HddId].RawPartitionDevName, std::string(), rfs::BlockSizeE::_256)))
#endif
#else
#if defined(_SDK_SC335X_16M_) || defined(__PLATFORM_NT9856X__)
            if (hd_format_partition(m_HddInfo[s32HddId].Ext2PartitionDevName, FS_TYPE_FAT))
#elif defined(__PLATFORM_MTK_SSC369G__)
            if (hd_format_partition(m_HddInfo[s32HddId].Ext2PartitionDevName, FS_TYPE_EXT4, 4))
#else
            if (hd_format_partition(m_HddInfo[s32HddId].Ext2PartitionDevName, FS_TYPE_EXT4))
#endif
#endif
            {
                pHddFormat->Percent = 100;
                pHddFormat->Result[s32HddId] = HFR_FAILED;
                DEBUG("hd format %s failed!\n", m_HddInfo[s32HddId].Ext2PartitionDevName);
                s32Result = -1;
                continue;
            }
#endif

            pHddFormat->Percent = 100;
			pHddFormat->Result[s32HddId] = HFR_OK;
			m_HddInfo[s32HddId].status = eHddState;
			newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
			
			DEBUG("done.\n\n");
		}
	}

	for(s32HddId = MAX_HDD_NUM; s32HddId < GetMaxHddNum(); s32HddId++)
	{	
		 
		WatchDog::Instance()->feed();
		if(CHK_BIT(&pHddFormat->HddBitmap, s32HddId) && m_HddInfo[s32HddId].exist)
		{
			s32formatHddNum++;
			pHddFormat->ActiveHdd = s32HddId;
			HDD_STATE_E eHddState = m_HddInfo[s32HddId].status;
			m_HddInfo[s32HddId].status = HDDS_FORMATTING;
			newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
			if (hd_format_disk_to_rfs(m_HddInfo[s32HddId].DevName, FE_TYPE_NAS, 32, 0, 0, 0, m_HddInfo[s32HddId].TotalSize >> 10) > 0)
			{
				DEBUG("rfs_format(%s) success!\n", m_HddInfo[s32HddId].DevName);
				sync();
			}
			else
			{
				DEBUG("rfs_format(%s) failed!\n", m_HddInfo[s32HddId].DevName);
				pHddFormat->Percent = 100;
				pHddFormat->Result[s32HddId] = HFR_FAILED;
				s32Result = -1;
				continue;
			}
		
			pHddFormat->Percent = 100;
			pHddFormat->Result[s32HddId] = HFR_OK;
			m_HddInfo[s32HddId].status = eHddState;
			newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
			DEBUG("done.\n\n");
		}
	}

	pHddFormat->State = HDD_FORMAT_STATE_COMPLETED;
	pthread_mutex_unlock(&m_HddLock);

	return s32Result;
}

RS_BOOL CHddManage::CheckSdCard()
{
    struct stat statNamebuf;
	struct stat statPatironbuf;
	if (lstat(DEVICE_SDCARD_PATH, &statNamebuf) == 0)
	{
		if (S_ISBLK(statNamebuf.st_mode))
		{
			if (lstat(DEVICE_SDCARD_NAME, &statPatironbuf) == 0)
			{
				if (S_ISBLK(statPatironbuf.st_mode))
				{
					return RS_TRUE;
				}
			}
		}
	}
	return RS_FALSE;
}

RS_S32 CHddManage::RemoveHdd()
{
	 
	pthread_mutex_lock(&m_HddLock);
	 
	for (RS_S32 s32HddId = 0; s32HddId < MAX_HDD_NUM; s32HddId++)
	{
		if (m_HddInfo[s32HddId].status >= HDDS_OK)
		{
			if (0 == rfs_remove_disk(s32HddId, m_HddInfo[s32HddId].DevName))
			{
				DEBUG("rfs_remove_disk hdd(%s) ok!\n", m_HddInfo[s32HddId].DevName);
			}
			else
			{
				DEBUG("rfs_remove_disk hdd(%s) failed!\n", m_HddInfo[s32HddId].DevName);
			}
#if defined(EXTEND_HDD_PARTITION)
			if (hd_umount_partition(m_HddInfo[s32HddId].Ext2MountDir))
			{
				DEBUG("hd umount partition (%s) failed!\n", m_HddInfo[s32HddId].Ext2MountDir);
			}
			else
			{
				DEBUG("hd umount partition (%s) sucess!\n", m_HddInfo[s32HddId].Ext2MountDir);
			}
#endif
			m_HddInfo[s32HddId].status = HDDS_NONE;
		}
	}
	pthread_mutex_unlock(&m_HddLock);
	sleep(2);

	return 0;
}

RS_S32 CHddManage::RemoveAllDisk()
{
	 
	pthread_mutex_lock(&m_HddLock); 
	 
	for (RS_S32 s32HddId = 0; s32HddId < GetMaxHddNum(); s32HddId++)
	{
		if (m_HddInfo[s32HddId].status >= HDDS_OK)
		{
			if (0 == rfs_remove_disk(s32HddId, m_HddInfo[s32HddId].DevName))
			{
				DEBUG("rfs_remove_disk hdd(%s) ok!\n", m_HddInfo[s32HddId].DevName);
			}
			else
			{
				DEBUG("rfs_remove_disk hdd(%s) failed!\n", m_HddInfo[s32HddId].DevName);
			}
#if defined(EXTEND_HDD_PARTITION)
			if(s32HddId < MAX_HDD_NUM)
			{
				const int maxAttempts = 3;
				for (int attempt = 1; attempt <= maxAttempts; ++attempt) 
				{
					if (hd_umount_partition(m_HddInfo[s32HddId].Ext2MountDir)) 
					{
						mSleep(500);
						DEBUG("hd umount partition (%s) failed,trying again!\n", m_HddInfo[s32HddId].Ext2MountDir);
					} 
					else
					{
						DEBUG("hd umount partition (%s) sucess!\n", m_HddInfo[s32HddId].Ext2MountDir);
						break;
					}
				}
			}
#endif
			m_HddInfo[s32HddId].status = HDDS_NONE;
		}
	}
	pthread_mutex_unlock(&m_HddLock);
	return 0;
}

RS_S32 CHddManage::CheckDiskPart(char *partname, char *mountdir, int length)
{
	if (!partname || length < 9 || strncmp(partname, "/dev/mmcblk", 11))
	{
		printf("param err, length=%d\n", length);
		return -1;
	}
	
	if (mountdir)
		umount(mountdir);

	char cmd[64] = {0};
	if (sprintf_s(cmd, sizeof(cmd), "checke2 %s", partname) < 0)
		DEBUG("sprintf error!\n");

	FILE *stream;
	stream = popen(cmd, "r");
	if(NULL == stream)
	{
		DEBUG("popen error!%s\n", cmd);
		return -1;
	}
	char buf[256] = {0};
	while (fgets(buf, sizeof(buf), stream) != NULL)
	{
		fprintf(stdout, "%s",buf);
	}

	int ret = pclose(stream);
	if (0 == ret)
	{
		if (sprintf_s(cmd, sizeof(cmd), "fsck.ext2 -y -v %s", partname) < 0)
		{
			DEBUG("sprintf error!\n");
			return -1;
		}

		if (Cmder::system(cmd))
		{
			usleep(200000);
			Cmder::system(cmd);
		}
	}

	if(ret)
	{
		DEBUG("pclose err ret:%d!\n",ret);
		usleep(300000);
		return -1;
	}

	return 1;
}


RS_S32 CHddManage::InitHddManage()
{
	RS_S32 i, ret;
	
#if defined(EXTEND_HDD_PARTITION)
	RS_S32 j = 0;
#endif

	RS_U64 DiskSize;
	RS_BOOL	unnormalstatus = RS_FALSE;
	
	disk_identity_t stDiskInfo = {0};

	m_ValidHdd = 0;
	rs_memset_s(m_HddInfo, sizeof(m_HddInfo), 0, sizeof(m_HddInfo));

	pthread_mutex_lock(&m_HddInfoLock);
	for (i = 0; i < GetMaxHddNum(); i++)
	{
		m_HddInfo[i].exist = RS_FALSE;
		m_HddInfo[i].status = HDDS_NONE;
	}
	pthread_mutex_unlock(&m_HddInfoLock);

    //const IpcSysJsonPara::StorageDevParam_t* pstStorageDev = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::StorageDevParam_t>(IpcSysJsonPara::TYPE_STORAGE_DEVICE);
    const IpcSysJsonPara::StorageDevParam_t* pstStorageDev = NULL;
	GetStructPtrM(pstStorageDev, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);

	 
	if (RS_FALSE == m_bRfsInit)
	{
#if defined(__PLATFORM_NT9856X__)
		if (0 != rfs_init(MAX_CHN_NUM, 72, "IPC", true))
#elif defined(RFS_MOAREA)
		if (0 != rfs_init(MAX_CHN_NUM, 72, "IPC", true))//gwq_cloud
#else
		if (0 != rfs_init(MAX_CHN_NUM, NULL, true))
#endif
		{
			DEBUG("rfs_init failed!\n");
			m_ValidHdd = 0;
			return -1;
		}
		else
		{
			DEBUG( "rfs_init ok\n");
			m_bRfsInit = RS_TRUE;
		}
	}

    rfs_set_log_system_mode(false); 

	rfs_attr_t attr;
	attr.disk_full_handle = pstStorageDev->OverWriteSwitch ? RFS_DISK_LOOP_WRITE : RFS_DISK_WARN_ONLY;
	attr.rec_del_time     = pstStorageDev->OverWritePeriod;
    attr.clean_data       = RFS_NOT_CLEAN_DATA;
	rfs_set_attr(&attr);

	for (i = 0; i < MAX_HDD_NUM; i++)
	{
		m_HddInfo[i].exist = ProbeHardDiskForUdev(i, m_HddInfo[i].DevName, m_HddInfo[i].Ext2PartitionDevName);
		DEBUG("Init HddManage m_HddInfo[%d].exist=%d, DevName=<%s>, MountDir=<%s>\n",
					i, m_HddInfo[i].exist, m_HddInfo[i].DevName, m_HddInfo[i].Ext2MountDir);
	}
#ifdef _SUPPORT_NETHDD_	
	pthread_mutex_lock(&m_HddInfoLock);
	for(i = MAX_HDD_NUM; i < GetMaxHddNum(); i++)
	{
		NasManage::Instance()->ReloadNasHddInfo(i, m_HddInfo[i]);
		DEBUG("ReloadNasHddInfo m_HddInfo[%d].exist=%d, DevName=<%s>,status=%d",i, m_HddInfo[i].exist, m_HddInfo[i].DevName, m_HddInfo[i].status);
	}
	pthread_mutex_unlock(&m_HddInfoLock);
#endif
	for (i = 0; i < GetMaxHddNum(); i++)
	{
		if (m_HddInfo[i].exist)
		{
			m_ValidHdd++;
		}
	}

	if (0 == m_ValidHdd)
	{
		DEBUG("no hdd!!!\n");
		return -1;
	}

	for (i = 0; i < MAX_HDD_NUM; i++)
	{
		if (m_HddInfo[i].exist)
		{
			hd_get_disk_identity(m_HddInfo[i].DevName, stDiskInfo);
			DealWithSpace(stDiskInfo.model, m_HddInfo[i].model, sizeof(m_HddInfo[i].model));
			DealWithSpace(stDiskInfo.fw_rev, m_HddInfo[i].fw_rev, sizeof(m_HddInfo[i].fw_rev));
			DealWithSpace(stDiskInfo.serial_no, m_HddInfo[i].serial_no, sizeof(m_HddInfo[i].serial_no));
			DiskSize = hd_get_disksize(m_HddInfo[i].DevName);
			m_HddInfo[i].TotalSize = DiskSize >> 20;

			 
        	if(DiskSize <= 2*1024*1024*1024LL)
        	{
        		const float oneGBytes = 1024 * 1024 * 1024;
        		
        		DEBUG("TotalSize = %fGB, SupportAIv2Analisys = RS_FALSE!\n", DiskSize / oneGBytes);
        		
				IpcSysJsonPara::FuncSwitch_t* pstTmpFuncSwitch = const_cast<IpcSysJsonPara::FuncSwitch_t*>(pIpcJParmManage().getFuncSwitch());
				pstTmpFuncSwitch->SupportAIv2Analisys = RS_FALSE;
        	}
		
			ret = rfs_add_disk(i, m_HddInfo[i].DevName, DISK_TYPE_RW, 0);
			if (ret)
			{
				m_HddInfo[i].status = HDDS_UNFORMAT;
				DEBUG("hdd:%s not formatted!\n", m_HddInfo[i].DevName);
				continue;
			}
			else
			{
				DEBUG("add hdd:%s ok\n",m_HddInfo[i].DevName);
				m_HddInfo[i].status = HDDS_OK;
			}
			
			for (RS_S32 ch = 0; ch < MAX_CHN_NUM; ++ch)
			{
				ret = rfs_add_chn(ch, DISK_GROUP_TYPE_RW,0);
				if (ret)
				{
					DEBUG("rfs_add_chn fail!\n");
				}
				else
				{
					DEBUG("rfs_add_chn ok!\n");
				}
			}

		#if defined(EXTEND_HDD_PARTITION)
            rs_sprintf_s(m_HddInfo[i].Ext2MountDir, sizeof(m_HddInfo[i].Ext2MountDir), "%s", EXTEND_MOUNT_DIR);
            MakeDirectory(m_HddInfo[i].Ext2MountDir);

			DEBUG("Ext Partition DevName:%s mount on %s\n", m_HddInfo[i].Ext2PartitionDevName, m_HddInfo[i].Ext2MountDir);
	#if !defined(__PLATFORM_MTK_SSC335X__) && !defined(__PLATFORM_NT9856X__)
			if(1 == CheckDiskPart(m_HddInfo[i].Ext2PartitionDevName, m_HddInfo[i].Ext2MountDir, MAX_HDDDEVNAME_LEN))
			{
            	if(hd_mount_partition(m_HddInfo[i].Ext2PartitionDevName, m_HddInfo[i].Ext2MountDir, FS_TYPE_EXT4))
				{
					DEBUG("FS_TYPE_EXT4 hd mount partition (%s) failed\n", m_HddInfo[i].Ext2PartitionDevName);
					m_HddInfo[i].status = HDDS_UNFORMAT;
					rfs_remove_disk(i, m_HddInfo[i].DevName);
					continue;
				}
				else
				{
					DEBUG("hd mount partition (%s) sucess by FS_TYPE_EXT4\n", m_HddInfo[i].Ext2PartitionDevName);
				}
			}
			else
	#endif			
			{
				if(hd_mount_partition(m_HddInfo[i].Ext2PartitionDevName, m_HddInfo[i].Ext2MountDir, FS_TYPE_FAT))
				{
					DEBUG("FS_TYPE_FAT hd mount partition (%s) failed\n", m_HddInfo[i].Ext2PartitionDevName);
					m_HddInfo[i].status = HDDS_UNFORMAT;
					rfs_remove_disk(i, m_HddInfo[i].DevName);
            		continue;
				}
				else
				{
					DEBUG("hd mount partition (%s) sucess by FS_TYPE_FAT\n", m_HddInfo[i].Ext2PartitionDevName);
				}
			}
            j++; 
		#endif
		}
	}
#ifdef _SUPPORT_NETHDD_	
	for(i = MAX_HDD_NUM; i < GetMaxHddNum(); i++)
	{
		if(m_HddInfo[i].exist)
		{
			if(NasManage::Instance()->isReloadNastoRfs(i))
			{
				ret = rfs_add_disk(i, m_HddInfo[i].DevName, DISK_TYPE_RW, 0);
				if (ret)
				{
					m_HddInfo[i].status = HDDS_UNFORMAT;
					DEBUG("hdd:%s not formatted!\n", m_HddInfo[i].DevName);
					continue;
				}
				else
				{
					DEBUG("add hdd:%s ok\n",m_HddInfo[i].DevName);
					m_HddInfo[i].status = HDDS_OK;
				}
				for (RS_S32 ch = 0; ch < MAX_CHN_NUM; ++ch)
				{
					ret = rfs_add_chn(ch, DISK_GROUP_TYPE_RW, 0);
					if (ret)
					{
						DEBUG("rfs_add_chn fail!\n");
					}
					else
					{
						DEBUG("rfs_add_chn ok!\n");
					}	
				}
			}
		}
	}
#endif
	m_ValidHdd = 0;
	for (i = 0; i < GetMaxHddNum(); i++)
	{
		if (HDDS_OK == m_HddInfo[i].status || HDDS_FULL == m_HddInfo[i].status)
		{
			m_ValidHdd++;
		}
	}

	UpdateHddStatus();

	
	DEBUG("Init hddmanage Finished\n");
	
	return 0;
}

RS_BOOL CHddManage::ProbeDVDDisk()
{
	return RS_FALSE;
}

RS_S32 CHddManage::MobileDevFormatBody(mobiledev_name_t *pName)
{ 
	unsigned long long TotalSize, size;
	unsigned long long persent[4] = {0};
	unsigned long long PartSize[4] = {0};
	unsigned char type[4] = {0};
	char partName[MAX_HDDDEVNAME_LEN];
	char DevName[128];
	UmountMobileDev(pName);

	rs_sprintf_s(DevName, sizeof(DevName), "%s%c", DEV_NAME(pName->type), (pName->Name >> 4) + 'a');

	if ((pName->Name & 0xf) == 0) 
	{
		TotalSize = hd_get_disksize(DevName);
		if (0 == TotalSize)
		{
			DEBUG("esata get disk size err\n");
			return -1;
		}

		size = TotalSize >> 20;/*MB*/
		if (size > MAX_USBHDD_SIZE)
		{
			persent[0] = MAX_USBHDD_SIZE * 100 / size;
		}
		else
		{
			persent[0] = 100;
		}
		type[0] = 1;

		if (hd_fdisk(DevName, 1, persent, type, PartSize, TotalSize))
		{
			DEBUG("hd fdisk err!\n");
			return -1;
		}

		pName->minor = 1;
		pName->Name = pName->Name | 1;
	}
	
	rs_sprintf_s(partName, sizeof(partName), "%s%c", DevName, (pName->Name & 0xf) + '0');

#ifdef __PLATFORM_MTK_SSC369G__
    if (hd_format_partition(partName, FS_TYPE_EXT4, 4))
#else
	if (hd_format_partition(partName, FS_TYPE_FAT))
#endif
	{
		DEBUG("hd format_partition err!\n");
		return -1;
	}
	
	return 0;
}

RS_S32 CHddManage::GetMobileDevInfo(UI_MOBILEDEV_PART_S *pPartInfo)
{
	RS_S32 i, j;
	RS_S32 DevNr = 0, PartNr = 0, InfoNr = 0;
	RS_S8 Dev[MAX_DEV_NR][MAX_PART_NR];
	RS_S32 DevType;

	UmountAllMobileDev();
	for (DevType = USB_MOBILE_DEV; DevType < INVALID_MOBILE_DEV; DevType++)
	{
		rs_memset_s(Dev, sizeof(Dev), 0, sizeof(Dev));
		switch (DevType)
		{
			case USB_MOBILE_DEV:
				ProbeUsbDiskForUdev(Dev, &DevNr);
				break;
			case ESATA_MOBILE_DEV:
				ProbeeSATADiskForUdev(Dev, &DevNr);
				break;
		}

		for (i = 0; i < DevNr; i++)
		{
			PartNr = 0;
			for (j = 1; j <= MAX_PART_NR; j++)
			{
				if ((j < MAX_PART_NR && Dev[i][j] == 1) || (j == MAX_PART_NR && PartNr == 0))
				{
					PartNr++;
					pPartInfo[InfoNr].MainInx.type = DevType;
					pPartInfo[InfoNr].MainInx.major = i + 1;
					pPartInfo[InfoNr].MainInx.minor = PartNr;
					pPartInfo[InfoNr].MainInx.Name = (Dev[i][0] - 'a') << 4;
					if (j < MAX_PART_NR)
						pPartInfo[InfoNr].MainInx.Name |= j;
					getMobileDevPartInfo(&(pPartInfo[InfoNr].MainInx), &(pPartInfo[InfoNr].Info));
					InfoNr++;
					
					if (PartNr > PRINT_NR)
						break;
				}
			}
		}
	}

	return InfoNr;
}

RS_S32 CHddManage::GetMaxHddNum()
{
	return (pIpcJParmManage().getFuncSwitch()->NasEnable ? MAX_REC_HDD_NUM : MAX_HDD_NUM); 
}


RS_BOOL CHddManage::ProbeUsbDiskForUdev(RS_S8 (*pDev)[MAX_PART_NR], RS_S32 *pDevNr)
{
	*pDevNr = 0;
	RS_S32 i;

	DIR *pDir = opendir("/dev/");
	if(pDir == NULL)
	{
		DEBUG("opendir(/dev/)failed.\n");
		return RS_FALSE;
	}

	struct dirent *pDirent;
	while ((pDirent = readdir(pDir)) != NULL)
	{
		if (strlen(pDirent->d_name) == strlen("udisksda"))
		{
			if (0 == strncmp(pDirent->d_name, "udisksd", strlen("udisksd")))
			{
				for (i = 0; i < (*pDevNr); i++)
				{
					if (pDev[i][0] == pDirent->d_name[7])
						break;
				}
				
				if (i >= (*pDevNr))
				{
					if (*pDevNr >= MAX_USB_NR)
						continue;
					pDev[*pDevNr][0] = pDirent->d_name[7];
					(*pDevNr)++;
				}
				
			}
		}
		else if (strlen(pDirent->d_name) == strlen("udisksda1") &&
		pDirent->d_name[8] >= '0' && pDirent->d_name[8] <='9')
		{
			if (0 == strncmp(pDirent->d_name, "udisksd", strlen("udisksd")))
			{
				for (i = 0; i < (*pDevNr); i++)
				{
					if (pDev[i][0] == pDirent->d_name[7])
						break;
				}
				if (i >= (*pDevNr))
				{
					if (*pDevNr >= MAX_USB_NR)
						continue;
					pDev[*pDevNr][0] = pDirent->d_name[7];
					(*pDevNr)++;
					
				}
				
				pDev[i][pDirent->d_name[8] - '0'] = 1;
			}
		}
	}

	closedir(pDir);
	pDir = NULL;
	
	return RS_TRUE;
}

RS_BOOL CHddManage::ProbeeSATADiskForUdev(RS_S8 (*pDev)[MAX_PART_NR], RS_S32 *pDevNr)
{
	const RS_S8 *HddNode = "/sys/bus/scsi/devices/";
	RS_S8 path[128], name[16]; 
	RS_S8 node[MAX_ESATA_NR][16] = ESATA_INIT;
	DIR *pDir;
	struct dirent *pDirent;
	struct stat statbuf;
	RS_S32 i;
	*pDevNr = 0;
#if 0	
	for (i = 0; i < MAX_ESATA_NR; i++)
	{
		rs_sprintf_s(path, sizeof(path), "%s%s/block", HddNode, node[i]);
		if ((pDir = opendir(path)) == NULL)
		{
			DEBUG("open %s err\n", path);
			continue;
		}

		while((pDirent = readdir(pDir)) != NULL)
		{
			if (strlen(pDirent->d_name) == strlen("sda") && 
					(pDirent->d_name[0] == 's') && 
					(pDirent->d_name[1] == 'd'))
			{
				rs_memset_s(name, sizeof(name), 0, sizeof(name));
				rs_strcpy_s(name, sizeof(name),pDirent->d_name);

				 
				rs_sprintf_s(path,  sizeof(path), "/dev/%s", name); 
				if (lstat(path, &statbuf) == 0)
				{
					if (S_ISBLK(statbuf.st_mode))
					{
						pDev[*pDevNr][0] = pDirent->d_name[2];
						
						(*pDevNr)++;
					}
				}
				break;
			}
		}
		
		closedir(pDir);
	}
#endif

	if (!(*pDevNr))
	{
		return RS_TRUE;
	}

	if ((pDir = opendir("/dev/")) == NULL)
	{
		DEBUG("open err\n");
		return RS_TRUE;
	}
	
	while ((pDirent = readdir(pDir)) != NULL)
	{
		if ((pDirent->d_name[0] == 's') && (pDirent->d_name[1] == 'd') 
			&& strlen(pDirent->d_name) == strlen("sda1") && 
			pDirent->d_name[3] >= '0' && pDirent->d_name[3] <= '9')
		{
			for (i = 0; i < (*pDevNr); i++)
			{
				DEBUG("%c-%c\n", pDev[i][0], pDirent->d_name[2]);
				if (pDev[i][0] == pDirent->d_name[2])
				{
					pDev[i][pDirent->d_name[3] - '0'] = 1;
					break;
				}
			}
		}
	}

	closedir(pDir);

	return RS_TRUE;
}

RS_S32 CHddManage::getMobileDevPartInfo(mobiledev_name_t *pName, mobiledev_info_t *pInfo)
{
	RS_S32 Index;
	RS_S8 MountDir[MAX_HDDDEVNAME_LEN] = {0}, DevPath[MAX_HDDDEVNAME_LEN] = {0};
	struct statfs st;

	rs_sprintf_s(DevPath, sizeof(DevPath), "%s%c", DEV_NAME(pName->type), 'a' + (pName->Name >> 4));
	rs_sprintf_s(MountDir, sizeof(MountDir), "%s%d", MOUNT_DIR(pName->type), pName->major);

	if (pName->Name & 0xf)
		rs_sprintf_s(DevPath,  sizeof(DevPath),"%s%c", DevPath, (pName->Name & 0xf) + '0');
	if (pName->minor)
		rs_sprintf_s(MountDir, sizeof(MountDir),"%s-%d",  MountDir, pName->minor);
			
	MakeDirectory(MountDir);
	if (hd_mount_partition(DevPath, MountDir, FS_TYPE_FAT))
	{
		pInfo->Formatted = 0;
		DEBUG("mount faild\n");
		return 0;
	}

	if (statfs(MountDir, &st))
	{
		pInfo->Formatted = 0;
		DEBUG("statfs faild\n");
		return 0;
	}

	pInfo->Formatted = 1;
	Index = pName->type * (MAX_USB_NR * MOUNT_DIR_NR) + (pName->major - 1) * MOUNT_DIR_NR + pName->minor;
	m_aMountStat[Index] = 1;
	pInfo->TotalSize = (long long)st.f_blocks * (long long)st.f_bsize;
	pInfo->FreeSize = (long long)st.f_bfree * (long long)st.f_bsize;	

	return 0;
}

RS_S32 CHddManage::UmountAllMobileDev()
{
	RS_S32 i, j;
	mobiledev_name_t Name;
	for (i = 0; i < (MAX_USB_NR + MAX_ESATA_NR); i++)
	{
		for (j = 0; j < MOUNT_DIR_NR; j++)
		{	
			Name.type = (i < MAX_USB_NR)?0:1;
			Name.major = i - Name.type * MAX_USB_NR + 1;
			Name.minor = j;
			UmountMobileDev(&Name);
		}
	}

	return 0;
}

RS_S32 CHddManage::UmountMobileDev(mobiledev_name_t *pName)
{
	RS_S32 Index;
	RS_S8 MountDir[MAX_HDDDEVNAME_LEN] = {0};

	rs_sprintf_s(MountDir, sizeof(MountDir), "%s%d", MOUNT_DIR(pName->type), pName->major);
	if (pName->minor)
	{
		rs_sprintf_s(MountDir, sizeof(MountDir), "%s-%d", MountDir, pName->minor);
	}

	Index = pName->type * (MAX_USB_NR * MOUNT_DIR_NR) + (pName->major - 1) * MOUNT_DIR_NR + pName->minor;
	//if (m_aMountStat[Index])
	{
		umount(MountDir);
		m_aMountStat[Index] = 0;
	}

	return 0;
}

RS_VOID CHddManage::SetFormatFlag(RS_BOOL bFormating)
{
	pthread_mutex_lock(&m_HddFormatFlagLock);
	m_bHddFormat = bFormating;
	pthread_mutex_unlock(&m_HddFormatFlagLock);
}

RS_BOOL CHddManage::GetFormatFlag()
{
	RS_BOOL bHddFormat = RS_FALSE;
	pthread_mutex_lock(&m_HddFormatFlagLock);
	bHddFormat = m_bHddFormat;
	pthread_mutex_unlock(&m_HddFormatFlagLock);
	return bHddFormat;
}

RS_BOOL CHddManage::IsDiskRecording(const RS_U8& u8HddId)
{
    RS_S32 s32ID = -1;
    rfs_get_curworking_diskid(&s32ID, DISK_GROUP_TYPE_RW, 0);
    if(s32ID != u8HddId)
    {
        if (0 == rfs_remove_disk(u8HddId, m_HddInfo[u8HddId].DevName))
        {
            DEBUG("rfs_remove_disk hdd(%s) ok!\n", m_HddInfo[u8HddId].DevName);
        }
        else
        {
            DEBUG("rfs_remove_disk hdd(%s) failed!\n", m_HddInfo[u8HddId].DevName);
        }
        return RS_FALSE;
    }

   if(0 == m_s32EncoderBytesPerSec) 
   {
        rfs_set_disk_stat(u8HddId, RFS_DISK_STATUS_OFFLINE);
        if (rfs_change_working_partition(DISK_GROUP_TYPE_RW, 0, 1) < 0)
        {
            return RS_TRUE;
        }

        DEBUG("deal dropped network hard%d drives ok!\n", u8HddId);
        return RS_FALSE;
   }

   return RS_TRUE;
}

void CHddManage::InitHddManageThread()
{
    CreateDetachedThread(HddManageThread, this);
}


void *CHddManage::HddManageThread(void *p)
{
    prctl(PR_SET_NAME, (unsigned long)"HddManageThread", 0, 0, 0);

    CHddManage *pHddManage = (CHddManage *)p;
    unsigned int u32CurSec = 0, u32LastUpdateSec = 0,
                 u32CurHddState[MAX_REC_HDD_NUM]{}, u32LastHddState[MAX_REC_HDD_NUM]{},
                 u32LastOverWriteSwitch[MAX_REC_HDD_NUM]{};

    bool bCurHddExist = false, bLastHddExist = false;

    while (1)
    {
        
        if (pHddManage->GetFormatFlag())
        {
            sleep(1);
            continue;
        }

        
        bCurHddExist = pHddManage->ProbeHardDiskForUdev(0);

        if (bCurHddExist != bLastHddExist)
        {
            if (false == Upgrade::Instance()->IsUpgrading())
            {
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
                CloudController::block();
#endif

#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
                if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
                {
                    if (AIDBEngine::self() != NULL)
                        AIDBEngine::self()->stop();
                    if (ACSDBEngine::self() != NULL)
                        ACSDBEngine::self()->stop();
                }
#endif

                MainThread::Instance()->StopRecordThread();

                if (CFileManage::Instance())
                {
                    CFileManage::Instance()->FSM_StopRfsWork();
                }

                pHddManage->RemoveAllDisk();
                pHddManage->InitHddManage();
                pHddManage->SetFormatFlag(RS_FALSE);

                if (pHddManage->GetValidHddNum() > 0)
                {
                    CRecordManage::Instance()->ResetHdd();
                    MainThread::Instance()->StartRecordThread();

#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
                    if (CloudController::isBlocked())
                    {
                        CloudController::unblock();
                    }
#endif

#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
                    if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
                    {
                        if (AIDBEngine::self() != NULL)
                            AIDBEngine::self()->start();
                        if (ACSDBEngine::self() != NULL)
                            ACSDBEngine::self()->start();
                    }
#endif
                }
            }

            bLastHddExist = bCurHddExist;
        }

		//if (bCurHddExist)
        {
            u32CurSec = SysTimeManage::GetClockMonotonicSec();

            
            if (u32CurSec - u32LastUpdateSec >= 5)
            {
                pHddManage->UpdateHddStatus();
                u32LastUpdateSec = u32CurSec;
            }
        }

        const IpcSysJsonPara::StorageDevParam_t *pstStorageDev = NULL;
        GetStructPtrM(pstStorageDev, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);

        bool bAlarm = true, bStatusChange = false;
        pHddManage->GetHddState((HDD_STATE_E *)u32CurHddState);

        
        for (int i = 0; i < MAX_REC_HDD_NUM; i++)
        {
            
            if ((u32CurHddState[i] != u32LastHddState[i]) ||
                (u32LastOverWriteSwitch[i] != pstStorageDev->OverWriteSwitch))
            {
                bStatusChange = true;

                
                if (pIpcJParmManage().getFuncSwitch()->LogEnable &&
                    ((u32CurHddState[i] == HDDS_FULL) || (u32CurHddState[i] == HDDS_BAD)))
                {
                    IpcLog_t stLog{};
                    stLog.MainType = LOG_STORAGE;
                    stLog.SubType = (u32CurHddState[i] == HDDS_FULL) ? STOR_NOSPACE : STOR_ERR;
                    stLog.Operation = (u32CurHddState[i] == HDDS_FULL) ? STORAGE_NOSPACE : STORAGE_ERR;
                    Log::Instance()->WriteLog(stLog);
                }

                u32LastHddState[i] = u32CurHddState[i];
                u32LastOverWriteSwitch[i] = pstStorageDev->OverWriteSwitch;
            }

            if ((pHddManage->GetValidHddNum() > 0) &&
                ((u32CurHddState[i] == HDDS_OK) ||
                 ((u32CurHddState[i] == HDDS_FULL) && pstStorageDev->OverWriteSwitch)))
            {
                bAlarm = false;
            }
        }

        
        if (bStatusChange)
        {
#ifdef _SUPPORT_RSP2P_
            app_agent::dev_status_change();
#endif
        }

        
        if (bAlarm)
        {
            AlarmManage::Instance()->UploadAlarm(ALARM_HDD_STATUS, true);

            
            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                AlarmManage::Instance()->UploadAlarm(ALARM_NORMAL_RECORD, false, s32Chn);
            }
        }
        else
        {
            AlarmManage::Instance()->UploadAlarm(ALARM_HDD_STATUS, false);

            
            const IpcSysJsonPara::RecGeneralParam_t *pstRecGenParam = NULL;
            GetStructPtrM(pstRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);

            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                if ((pstRecGenParam[s32Chn].ChnSwitch == SWITCH_ON) &&
                    pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_REC_NORMAL, s32Chn))
                {
                    AlarmManage::Instance()->UploadAlarm(ALARM_NORMAL_RECORD, true, s32Chn);
                }
                else
                {
                    AlarmManage::Instance()->UploadAlarm(ALARM_NORMAL_RECORD, false, s32Chn);
                }
            }
        }

        sleep(1);
    }
}
