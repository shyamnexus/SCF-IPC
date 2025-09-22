#include <rsparammanage.h>
#if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_UPGRADE_ENCRYPTION_)
	#include "ciphermanage.h"
#endif
#if defined(_SUPPORT_PARAM_COMPRESS_) || defined(_SUPPORT_PARAM_ENCRYPTION_)
	#include "config_store.h"
	#ifdef __cplusplus
	extern "C" {
	#endif
    	extern int compress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
   	 	extern int uncompress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
	#ifdef __cplusplus
	}
	#endif
#endif
#include "flashmanage.h"
#include "rsdefaultparams.h"
#include "mainthread.h"
#include "rscheckparams.h"
#include "parameter.h"
#include "cmder.h"

using namespace ipccommon;
#define ASYNCSTROAGEFLAG1 "Thisis64bitsof"
#define ASYNCSTROAGEFLAG2 "'sasynchronousstorageenablementflgconfirm"

rsParamManage::rsParamManage()
{
	m_pstRsIpcParam = new RsIpcParamOld_t;
	pthread_rwlock_init(&m_paraLock, NULL);
	pthread_rwlock_init(&m_paraJsonLock, NULL);
}

rsParamManage::~rsParamManage()
{
	pthread_rwlock_destroy(&m_paraLock);
	pthread_rwlock_destroy(&m_paraJsonLock);
	delete m_pstRsIpcParam;
}

void rsParamManage::InitManageSys()
{
	DEBUG("\033[1m\033[31;43m<%s>(%d) InitManageSys   \033[0m\n", __func__, __LINE__);
	config_store::init(SyncGetStorageBlockSize, SyncWriteParam, SyncReadParam, SyncEncryptParam, SyncDecryptParam);
	SyncOldVerParam();
}

void rsParamManage::SyncKeyParam(RsIpcParamOld_t* pParam)
{
	if(!pParam)
	{
		return;
	}
	const RS_S8 *pKeyMagic = KEY_USED_MAGIC;
	pParam->KeyParam.KeyUsedMagic[sizeof(pParam->KeyParam.KeyUsedMagic) -1] = 0;
	pParam->Size = (RS_U32)TYPE_MAX_OLD;
	pParam->KeyParam.LanguageMask = pIpcJParmManage().getFuncSwitch()->LanguageMask;
	pParam->KeyParam.ExtendIELangMask = pIpcJParmManage().getFuncSwitch()->LanguageMaskExtend;
	pParam->KeyParam.IECustom = pIpcJParmManage().getFuncSwitch()->IECustomer;
	pParam->KeyParam.TvSystem = 1; // NTSC
	pParam->KeyParam.SupportSdCard= pIpcJParmManage().getFuncSwitch()->RecToFileEnable;
	if(strcmp(pParam->KeyParam.KeyUsedMagic, pKeyMagic) != 0)
	{
		pParam->KeyParam.CurLanguage  = pIpcJParmManage().getFuncSwitch()->CurLanguage;
		rs_strncpy_s(pParam->KeyParam.DeviceName, sizeof(pParam->KeyParam.DeviceName), "CH29XH3_16M",     sizeof(pParam->KeyParam.DeviceName));
		rs_strncpy_s(pParam->KeyParam.DeviceType, sizeof(pParam->KeyParam.DeviceType), "IP CAMERA",	  sizeof(pParam->KeyParam.DeviceType));
		rs_memset_s(pParam->KeyParam.KeyUsedMagic, sizeof(pParam->KeyParam.KeyUsedMagic), 0 ,sizeof(pParam->KeyParam.KeyUsedMagic));
		rs_memcpy_s(pParam->KeyParam.KeyUsedMagic, sizeof(pParam->KeyParam.KeyUsedMagic), pKeyMagic, strlen(pKeyMagic));
	}
	rs_memcpy_s(pParam->KeyParam.LogoVer, sizeof(pParam->KeyParam.LogoVer),  pIpcJParmManage().getFuncSwitch()->LogoVersion,    sizeof(pParam->KeyParam.LogoVer));
	rs_memcpy_s(pParam->KeyParam.AppVer,  sizeof(pParam->KeyParam.AppVer),  pIpcJParmManage().getFuncSwitch()->AppVersion,     sizeof(pParam->KeyParam.AppVer));
	rs_memcpy_s(pParam->KeyParam.IEVer,   sizeof(pParam->KeyParam.IEVer),  pIpcJParmManage().getFuncSwitch()->IEVersion,      sizeof(pParam->KeyParam.IEVer));

	CheckKeyPara(&pParam->KeyParam, RS_TRUE);
}

 
bool rsParamManage::CompressParam(HandleFlashType_E type, const void *pstParam, int stSize, std::string jsParam, SGVector<char> &allParam)
{
#if defined(_SUPPORT_PARAM_COMPRESS_) || defined(_SUPPORT_PARAM_ENCRYPTION_)
	if(NULL == pstParam)
		return false;
	RS_ULONG uLBlockSize = IpcParameter::Instance()->GetParamBlockSize(type);
	RS_ULONG uLOffset = 0;
	if(FLASH_DATA_LOG != type)
	{
		uLOffset = sizeof(RS_U32) * (MAX_PARAMETER_NUM * 3 + MAX_PARAMETER_NUM_EX * 3 + 2) + sizeof(KeyParamOld_t);
	}
	RS_ULONG uLstComprSize = ALIGN_UP(stSize, 64); 
	RS_ULONG uLJsComprSize = 0;
	SGVector<char> struct_param(uLstComprSize, 0x0);
	SGVector<char> json_param{};
	
	DEBUG("uLOffset = %ld stSize = %d", uLOffset, stSize);
	if(compress((RS_U8 *)struct_param.data(), &uLstComprSize, (RS_U8 *)pstParam + uLOffset, stSize - uLOffset))
	{
		DEBUG("param compress error ...");
		return false;
	}
	DEBUG("uLOffset = %ld stSize = %d uLstComprSize = %ld", uLOffset, stSize, uLstComprSize);
	if(0 != jsParam.size())
	{
		uLJsComprSize = ALIGN_UP(jsParam.size(), 64);	
		json_param.resize(uLJsComprSize);
		if(compress((RS_U8 *)json_param.data(), &uLJsComprSize, (RS_U8 *)jsParam.data(), jsParam.size()))
		{
			DEBUG("json param compress error ...");
			return false;
		}
	}

	if((uLstComprSize + uLJsComprSize) > (uLBlockSize - uLOffset))
	{
		DEBUG("u64ComprSize & u64JsonComprSize(%lu) is too biger ...", (uLstComprSize + uLJsComprSize));
		return false;
	}
	allParam.resize(uLOffset + uLstComprSize + uLJsComprSize);
	if(FLASH_DATA_LOG != type)
	{
		RsIpcParamOld_t *pstIpcParam = (RsIpcParamOld_t *)const_cast<RS_VOID *>(pstParam);		
		pstIpcParam->KeyParam.IpcParamComprSize = uLstComprSize;
		pstIpcParam->keyParamCrc = GenerateCrc(0, struct_param.data(), uLstComprSize);
		pstIpcParam->KeyParam.u32JsonParamSize[0] = jsParam.size();
        pstIpcParam->KeyParam.u32JsonParamSize[1] = ALIGN_UP(uLJsComprSize, 64);
		rs_memcpy_s(allParam.data(), allParam.size(), pstIpcParam, uLOffset);
	}
	rs_memcpy_s(allParam.data() + uLOffset, uLstComprSize, struct_param.data(), uLstComprSize);
	if(!json_param.empty())
	{
		rs_memcpy_s(allParam.data() + uLOffset + uLstComprSize, uLJsComprSize, json_param.data(), uLJsComprSize);
	}
#endif
	return true;
}

bool rsParamManage::writeToFlash(const char *CallerName,int line,HandleFlashType_E writeType, const void *pvBuff, int size, void (*cb)(bool))
{
	CDEBUG(DBG_COLOR_YELLOW, "CallerName is: %s  line is:%d ", CallerName,line);
	RsIpcParamOld_t* pstSavePara = (RsIpcParamOld_t *)pvBuff;
	if(!pstSavePara)
	{
		pstSavePara = m_pstRsIpcParam;
	}
	std::string ori_json_param{};
	if(FLASH_PARAM_NORMAL == writeType || FLASH_PARAM_BACKUP == writeType || FLASH_PARAM_ALL == writeType)
	{
	    pthread_rwlock_rdlock(&m_paraJsonLock);
		ori_json_param.resize(m_vcjRsIpcParam.size());
		ori_json_param = m_vcjRsIpcParam;		
	    pthread_rwlock_unlock(&m_paraJsonLock);
		//SyncKeyParam(pstParam);
		#ifdef _SUPPORT_PARAM_ENCRYPTION_
		pstSavePara->KeyParam.ParamType = ParamType_EncryptCompress;
		#elif defined(_SUPPORT_PARAM_COMPRESS_)
		pstSavePara->KeyParam.ParamType = ParamType_Compress;
		#else
		pstSavePara->KeyParam.ParamType = ParamType_NO;
		#endif
		rs_memcpy_s(pstSavePara->KeyParam.u8JsonParamMask, sizeof(pstSavePara->KeyParam.u8JsonParamMask), PARAM_JSON_MAGIC, sizeof(pstSavePara->KeyParam.u8JsonParamMask));
        SGVector<char> write_param{};
		SyncKeyParam(pstSavePara);
		CompressParam(writeType, pstSavePara, size, ori_json_param, write_param);

		 
		if(m_pstRsIpcParam != pstSavePara)
		{
			/* sync to m_pstRsIpcParam before write */
			pthread_rwlock_wrlock(&m_paraLock);
			rs_memcpy_s(m_pstRsIpcParam, sizeof(RsIpcParamOld_t), pstSavePara, sizeof(RsIpcParamOld_t));
			pthread_rwlock_unlock(&m_paraLock);
		}	
		config_store::async_write(write_param.data(), write_param.size(), cb);
	}
	else if(FLASH_DATA_LOG == writeType)
	{
		SGVector<char> write_log{};
		CompressParam(writeType, pstSavePara, size, ori_json_param, write_log);
		if(!FlashManage::Instance()->WriteFlash(FlashManage::LogData_E, (RS_VOID *)write_log.data(), write_log.size()))
		{
			CDEBUG(DBG_COLOR_RED, "write DATA_LOG flash failed !!");
			return false;
		}
		//sync();
	}
	else
	{
		CDEBUG(DBG_COLOR_RED, "write flash Type failed !!");
	}

	return true;
}

bool rsParamManage::readFromFlash(HandleFlashType_E readType, void *pvBuff, int size)
{
	if(!pvBuff)
	{
		CDEBUG(DBG_COLOR_RED, "null ptr");
		return false;
	}
	RS_ULONG uLUncomprSize = 0;
	SGVector<char> common_param{};
	if(FLASH_PARAM_NORMAL== readType || FLASH_PARAM_BACKUP == readType)
	{
		uLUncomprSize = sizeof(RsIpcParamOld_t);
        hl::shared_buffer read_buff = ipccommon::config_store::sync_read();
        if(!read_buff.size())
        {
			CDEBUG(DBG_COLOR_RED, "sync_read error ...");
			return false;
        }
		RsIpcParamOld_t *pstIpcParam = (RsIpcParamOld_t *)read_buff.data();
		RS_ULONG uLOffset = sizeof(RS_U32) * (MAX_PARAMETER_NUM * 3 + MAX_PARAMETER_NUM_EX * 3 + 2) + sizeof(KeyParamOld_t);

		if((pstIpcParam->KeyParam.ParamType == ParamType_Compress) || (pstIpcParam->KeyParam.ParamType == ParamType_EncryptCompress))
		{
            if(pstIpcParam->KeyParam.IpcParamSize > uLUncomprSize)
            {
                uLUncomprSize = ALIGN_UP(pstIpcParam->KeyParam.IpcParamSize, 64);
            }
			common_param.resize(uLUncomprSize);

			if(uncompress((RS_U8 *)common_param.data(), &uLUncomprSize, (RS_U8 *)read_buff.data() + uLOffset, \
									pstIpcParam->KeyParam.IpcParamComprSize))
			{
				CDEBUG(DBG_COLOR_RED, "param uncompress error ...");
				return false;
			}
									
			RsIpcParamOld_t *pstParamBuff = new RsIpcParamOld_t;
			rs_memcpy_s((RS_U8 *)pstParamBuff, uLOffset, (RS_U8 *)pstIpcParam, uLOffset);
            rs_memcpy_s((RS_U8 *)pstParamBuff + uLOffset, sizeof(RsIpcParamOld_t)-uLOffset , (RS_U8 *)common_param.data(), (((uLUncomprSize + uLOffset) > sizeof(RsIpcParamOld_t)) ? (sizeof(RsIpcParamOld_t) - uLOffset) : uLUncomprSize));
			rs_memcpy_s((RS_U8 *)pvBuff, size, (RS_U8 *)pstParamBuff, size);
            /* if support json param */
            if((0 == memcmp(pstParamBuff->KeyParam.u8JsonParamMask, PARAM_JSON_MAGIC, sizeof(pstParamBuff->KeyParam.u8JsonParamMask))) && \
                (0 != pstParamBuff->KeyParam.u32JsonParamSize[0]) && (0 != pstParamBuff->KeyParam.u32JsonParamSize[1]))
            {
                RS_ULONG uLUncomprJsSize = ALIGN_UP(pstIpcParam->KeyParam.u32JsonParamSize[0], 64);
                SGVector<char> json_param(uLUncomprJsSize, 0x0);
				
				DEBUG("%d %d...", pstIpcParam->KeyParam.u32JsonParamSize[0], pstIpcParam->KeyParam.u32JsonParamSize[1]);
    			
                if((pstParamBuff->KeyParam.u32JsonParamSize[0] < strlen("{}")) || \
    			    uncompress((RS_U8 *)json_param.data(), &uLUncomprJsSize, (RS_U8 *)read_buff.data() + uLOffset + pstIpcParam->KeyParam.IpcParamComprSize, \
    									pstParamBuff->KeyParam.u32JsonParamSize[1]))
    			{
    				CDEBUG(DBG_COLOR_RED, "json param error, default all json param ...");
					
 					DefaultAllJsParameter();
					#if 0
					pthread_rwlock_wrlock(&m_paraJsonLock);
					IpcSysJsonPara::IpcJsonParamData::Instanc()->Binarydata2StrJson(m_vcjRsIpcParam);
					pthread_rwlock_unlock(&m_paraJsonLock);
					#endif
    			}
    			else
			    {
                    pthread_rwlock_wrlock(&m_paraJsonLock);
                    m_vcjRsIpcParam.resize(json_param.size());
                    m_vcjRsIpcParam = json_param.data();
                    pthread_rwlock_unlock(&m_paraJsonLock);
                }
            }
			delete pstParamBuff;
		}
		else if(pstIpcParam->KeyParam.ParamType < ParamType_Compress)
		{
			DEBUG("pIpcParam->KeyParam.ParamType < ParamType_Compress, not compress or Encrypt, copy it directly ...");
			rs_memcpy_s(pvBuff, size, pstIpcParam, size);
		}
	}
	else if(FLASH_DATA_LOG == readType)
	{	
		RS_ULONG uLBlockSize = IpcParameter::Instance()->GetParamBlockSize(readType);
		SGVector<char> log_param(uLBlockSize, 0x0);
		if(!FlashManage::Instance()->ReadFlash(FlashManage::LogData_E, (void *)log_param.data(), uLBlockSize))
		{
			DEBUG("read DATA_LOG flash failed ...");
			return false;
		}
		common_param.resize(uLBlockSize);
		if(uncompress((RS_U8 *)common_param.data(), &uLUncomprSize, (RS_U8 *)log_param.data(), uLBlockSize))
		{
			DEBUG("log uncompress error ...");
			return false;
		}
		rs_memcpy_s(pvBuff, size, common_param.data(), size);
	}
	return true;
}

void rsParamManage::SyncOldVerParam()
{
	SGVector<char> device_param(2048, 0x0);
	if(!FlashManage::Instance()->ReadFlash(FlashManage::MainNormalParam_E, (RS_VOID *)device_param.data(), device_param.size()))
	{
		DEBUG("read error, default all param ...");
		DefaultAllStParameter(m_pstRsIpcParam);
		WRITE_TO_FLASH(rsParamManage::Instance(),FLASH_PARAM_ALL, m_pstRsIpcParam, sizeof(RsIpcParamOld_t),NULL);
		return;
	}

	RsIpcDeviceParamOld_t * pstIpcDeviceParam = (RsIpcDeviceParamOld_t *)device_param.data();

	bool bAsynStorageFlag = true;
	if(0 == strncmp((char *)pstIpcDeviceParam->u8AsyncFlag, ASYNCSTROAGEFLAG1, strlen(ASYNCSTROAGEFLAG1)))
	{
		if(0 == strncmp((char *)pstIpcDeviceParam->u8AsyncFlag + strlen(ASYNCSTROAGEFLAG1) + 8, ASYNCSTROAGEFLAG2, strlen(ASYNCSTROAGEFLAG2)))
		{
			bAsynStorageFlag = false;
		}
	}

	//if(0 != memcmp(pstIpcDeviceParam->u8AsyncFlag, ASYNCSTROAGEFLAGE, sizeof(ASYNCSTROAGEFLAGE)))
	if(bAsynStorageFlag)
	{
		DEBUG("  SyncOldVerParam  bAsynStorageFlag = false!!!   ");

		/*********************************************************************************************
 		*
 
		*
		**********************************************************************************************/

		SGVector<char> system_param(NORMAL_PARAM_SIZE, 0x0);
		if(!FlashManage::Instance()->ReadFlash(FlashManage::MainNormalParam_E, (RS_VOID *)system_param.data(), NORMAL_PARAM_SIZE))
		{
			DEBUG("read error, default all param ...");
			goto SyncError;
		}

		RsIpcParamOld_t * pstIpcParam = (RsIpcParamOld_t *)system_param.data();

		RS_ULONG u64Offset = sizeof(RS_U32) * (MAX_PARAMETER_NUM * 3 + MAX_PARAMETER_NUM_EX * 3 + 2) + sizeof(KeyParamOld_t);

		switch(pstIpcParam->KeyParam.ParamType)
		{
#ifdef _SUPPORT_PARAM_ENCRYPTION_
			case ParamType_EncryptCompress:
			{
				if(pstIpcParam->KeyParam.IpcParamComprSize + u64Offset >= NORMAL_PARAM_SIZE || \
					pstIpcParam->KeyParam.IpcParamComprSize == 0 || \
					pstIpcParam->KeyParam.IpcParamComprSize == 0xffffffff)
				{
					DEBUG("check encrypt&compress param size failed, default all param ...");
					goto SyncError;
				}

				RS_U32 u32IpcParamCrc = GenerateCrc(0, (const RS_S8 *)pstIpcParam + u64Offset, pstIpcParam->KeyParam.IpcParamComprSize);
				if(pstIpcParam->keyParamCrc != 0 && pstIpcParam->keyParamCrc != 0xffffffff && pstIpcParam->keyParamCrc != u32IpcParamCrc)
				{
					DEBUG("check encrypt&compress param crc failed, default all param ...");
					goto SyncError;
				}

				RS_ULONG u64UncomprSize = sizeof(RsIpcParamOld_t);
				SGVector<char> struct_param(u64UncomprSize, 0x0);

				RsCipherParamOld_t stCipherParam = {0};
				rs_memcpy_s(stCipherParam.GcmSalt, sizeof(stCipherParam.GcmSalt), pstIpcParam->KeyParam.GcmSalt, sizeof(stCipherParam.GcmSalt));
				rs_memcpy_s(stCipherParam.GcmTag, sizeof(stCipherParam.GcmTag), pstIpcParam->KeyParam.GcmTag, sizeof(stCipherParam.GcmTag));

				if (1 != CCipherManange::Instance()->RsCipherDecrypt(RsAES_GCM_CT, (unsigned char *)system_param.data() + u64Offset, \
					(unsigned char *)system_param.data() + u64Offset, pstIpcParam->KeyParam.IpcParamComprSize, stCipherParam.GcmTag, NULL, NULL, stCipherParam.GcmSalt, NULL, 0))
				{
					DEBUG("param decrypt error ...");
					goto SyncError;
				}

				if(uncompress((RS_U8 *)struct_param.data(), &u64UncomprSize, (unsigned char *)system_param.data() + u64Offset, \
					pstIpcParam->KeyParam.IpcParamComprSize))
				{
					DEBUG("param uncompress error ...");
					goto SyncError;
				}

				RsIpcParamOld_t *pstParamBuff = new RsIpcParamOld_t;
				rs_memcpy_s((RS_U8 *)pstParamBuff, u64Offset, (RS_U8 *)pstIpcParam, u64Offset);
				rs_memcpy_s((RS_U8 *)pstParamBuff + u64Offset, sizeof(RsIpcParamOld_t)-u64Offset, (RS_U8 *)struct_param.data(), (((u64UncomprSize + u64Offset) > sizeof(RsIpcParamOld_t)) ? (sizeof(RsIpcParamOld_t) - u64Offset) : u64UncomprSize));

				WRITE_TO_FLASH(rsParamManage::Instance(),FLASH_PARAM_ALL, pstParamBuff, sizeof(RsIpcParamOld_t),NULL);
				delete pstParamBuff;
			}
				break;
#endif
			case ParamType_Compress:
			{
				if(pstIpcParam->KeyParam.IpcParamComprSize + u64Offset >= NORMAL_PARAM_SIZE || \
					pstIpcParam->KeyParam.IpcParamComprSize == 0 ||\
					pstIpcParam->KeyParam.IpcParamComprSize == 0xffffffff)
				{
					DEBUG("check compress param size failed, default all param ...");
					goto SyncError;
				}

				RS_U32 u32IpcParamCrc = GenerateCrc(0, (const RS_S8 *)pstIpcParam + u64Offset, pstIpcParam->KeyParam.IpcParamComprSize);
				if(pstIpcParam->keyParamCrc != 0 && pstIpcParam->keyParamCrc != 0xffffffff && pstIpcParam->keyParamCrc != u32IpcParamCrc)
				{
					DEBUG("check compress param crc failed, default all param ...");
					goto SyncError;
				}

				RS_ULONG u64UncomprSize = sizeof(RsIpcParamOld_t);
				SGVector<char> struct_param(u64UncomprSize, 0);

				if(uncompress((RS_U8 *)struct_param.data(), &u64UncomprSize, (unsigned char *)system_param.data() + u64Offset, \
					pstIpcParam->KeyParam.IpcParamComprSize))
				{
					DEBUG("param uncompress error ...");
					goto SyncError;
				}

				RsIpcParamOld_t *pstParamBuff = new RsIpcParamOld_t;
				rs_memcpy_s((RS_U8 *)pstParamBuff, u64Offset, (RS_U8 *)pstIpcParam, u64Offset);
				rs_memcpy_s((RS_U8 *)pstParamBuff + u64Offset, sizeof(RsIpcParamOld_t)-u64Offset, (RS_U8 *)struct_param.data(), (((u64UncomprSize + u64Offset) > sizeof(RsIpcParamOld_t)) ? (sizeof(RsIpcParamOld_t) - u64Offset) : u64UncomprSize));

				WRITE_TO_FLASH(rsParamManage::Instance(),FLASH_PARAM_ALL, pstParamBuff, sizeof(RsIpcParamOld_t),NULL);
				delete pstParamBuff;
			}
				break;
			case ParamType_NO:
			case ParamType_Max:
			{
				if(pstIpcParam->KeyParam.IpcParamSize >= NORMAL_PARAM_SIZE || pstIpcParam->KeyParam.IpcParamSize == 0 ||\
					pstIpcParam->KeyParam.IpcParamSize == 0xffffffff)
				{
					hl::shared_buffer read_buff = ipccommon::config_store::sync_read();
					if(!read_buff.size())
					{
						DEBUG("check encrypt&compress param size failed...");
						if(pstIpcParam->KeyParam.IpcParamSize >= NORMAL_PARAM_SIZE || pstIpcParam->KeyParam.IpcParamSize == 0 ||\
							pstIpcParam->KeyParam.IpcParamSize == 0xffffffff)
						{
							rs_memcpy_s(m_pstRsIpcParam, sizeof(RsIpcParamOld_t), pstIpcParam, (sizeof(RsIpcParamOld_t) > NORMAL_PARAM_SIZE ? NORMAL_PARAM_SIZE : sizeof(RsIpcParamOld_t)));
						}
						else
						{
							rs_memcpy_s(m_pstRsIpcParam, sizeof(RsIpcParamOld_t), pstIpcParam, pstIpcParam->KeyParam.IpcParamSize);
						}

						DefaultAllJsParameter();
						rs_memcpy_s(m_pstRsIpcParam->KeyParam.u8JsonParamMask, sizeof(m_pstRsIpcParam->KeyParam.u8JsonParamMask), PARAM_JSON_MAGIC, sizeof(m_pstRsIpcParam->KeyParam.u8JsonParamMask));

						return;
					}
					else
					{
						if(!readFromFlash(FLASH_PARAM_NORMAL, m_pstRsIpcParam, sizeof(RsIpcParamOld_t)))
						{
							goto SyncError;
						}
					}
				}
			}
				break;
			default:
			{
				DEBUG("unused param type, default all param ...");
				goto SyncError;
			}
				break;
		}
	}
	else
	{
		if(!readFromFlash(FLASH_PARAM_NORMAL, m_pstRsIpcParam, sizeof(RsIpcParamOld_t)))
		{
			goto SyncError;
		}
	}

	DEBUG("OK");
	return;

SyncError:
	DEBUG("Syn Param Error, default all param and reboot system...");
	DefaultAllStParameter(m_pstRsIpcParam);
	DefaultAllJsParameter();
	MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
	WRITE_TO_FLASH(rsParamManage::Instance(),FLASH_PARAM_ALL, m_pstRsIpcParam, sizeof(RsIpcParamOld_t), MainThread::blocked_restart_callback);
	while(MainThread::Instance()->m_bBlockedRestart)	sleep(2);

	Cmder::system("reboot -f");
	return;
}

RS_VOID rsParamManage::InitParamIndex(void* pvParam)
{
	RsIpcParamOld_t* pParam = (RsIpcParamOld_t*)pvParam;
	if(!pParam)
	{
		return ;
	}
	/*
 
 
		  Parameter[0][2]  = 0x51907000
		  Parameter[1][2]  = 0x51907099
		  Parameter[2][2]  = 0x51907001
		  ...
	*/

 
	pParam->Parameter[TYPE_KEY_OLD][0]= sizeof(RS_U32) + sizeof(RS_U32) + sizeof(RS_U32)*MAX_PARAMETER_NUM*3  ; 
	pParam->Parameter[TYPE_KEY_OLD][1]= sizeof(KeyParamOld_t);   
	pParam->Parameter[TYPE_KEY_OLD][2]= KEY_PARAM;           
 
	pParam->Parameter[TYPE_SYSTEM_GENERAL_OLD][0]= pParam->Parameter[TYPE_KEY_OLD][0] + pParam->Parameter[TYPE_KEY_OLD][1]+sizeof(RS_U32)*MAX_PARAMETER_NUM_EX*3;
	pParam->Parameter[TYPE_SYSTEM_GENERAL_OLD][1]= sizeof(SysGeneralParamOld_t);
	pParam->Parameter[TYPE_SYSTEM_GENERAL_OLD][2]= SYSTEM_GENERAL;

	pParam->Parameter[TYPE_SYSTEM_USER_OLD][0]= pParam->Parameter[TYPE_SYSTEM_GENERAL_OLD][0] + pParam->Parameter[TYPE_SYSTEM_GENERAL_OLD][1];
	pParam->Parameter[TYPE_SYSTEM_USER_OLD][1]= sizeof(UserParamOld_t)*MAX_USER_NUM;
	pParam->Parameter[TYPE_SYSTEM_USER_OLD][2]= SYSTEM_USER;

	pParam->Parameter[TYPE_SYSTEM_NTP_OLD][0]= pParam->Parameter[TYPE_SYSTEM_USER_OLD][0] + pParam->Parameter[TYPE_SYSTEM_USER_OLD][1];
	pParam->Parameter[TYPE_SYSTEM_NTP_OLD][1]= sizeof(NtpParamOld_t);
	pParam->Parameter[TYPE_SYSTEM_NTP_OLD][2]= SYSTEM_NTP;

	pParam->Parameter[TYPE_SYSTEM_DST_OLD][0]= pParam->Parameter[TYPE_SYSTEM_NTP_OLD][0] + pParam->Parameter[TYPE_SYSTEM_NTP_OLD][1];
	pParam->Parameter[TYPE_SYSTEM_DST_OLD][1]= sizeof(DstParamOld_t);
	pParam->Parameter[TYPE_SYSTEM_DST_OLD][2]= SYSTEM_DST;

	pParam->Parameter[TYPE_SYSTEM_CAMERA_OLD][0]= pParam->Parameter[TYPE_SYSTEM_DST_OLD][0] + pParam->Parameter[TYPE_SYSTEM_DST_OLD][1];
	pParam->Parameter[TYPE_SYSTEM_CAMERA_OLD][1]= sizeof(CameraParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_SYSTEM_CAMERA_OLD][2]= SYSTEM_CAMERA;

	pParam->Parameter[TYPE_AUTOFOCUS_INFO_OLD][0]= pParam->Parameter[TYPE_SYSTEM_CAMERA_OLD][0] + pParam->Parameter[TYPE_SYSTEM_CAMERA_OLD][1];
	pParam->Parameter[TYPE_AUTOFOCUS_INFO_OLD][1]= sizeof(AUTO_FOCUS_INFO_OLD_T);
	pParam->Parameter[TYPE_AUTOFOCUS_INFO_OLD][2]= AUTOFOCUS_INFO;

	pParam->Parameter[TYPE_SYSTEM_USER_EX_OLD][0]= pParam->Parameter[TYPE_AUTOFOCUS_INFO_OLD][0] + pParam->Parameter[TYPE_AUTOFOCUS_INFO_OLD][1];
	pParam->Parameter[TYPE_SYSTEM_USER_EX_OLD][1]= sizeof(UserParamExOld_t)*MAX_USER_NUM;
	pParam->Parameter[TYPE_SYSTEM_USER_EX_OLD][2]= SYSTEM_USER_EX;

	pParam->ParameterEx[TYPE_SYSTEM_CAMERA_NIGHT_OLD][0]= pParam->Parameter[TYPE_SYSTEM_USER_EX_OLD][0] + pParam->Parameter[TYPE_SYSTEM_USER_EX_OLD][1];
	pParam->ParameterEx[TYPE_SYSTEM_CAMERA_NIGHT_OLD][1]= sizeof(CameraParamOld_t)*MAX_CHN_NUM;
	pParam->ParameterEx[TYPE_SYSTEM_CAMERA_NIGHT_OLD][2]= SYSTEM_CAMERA_NIGHT;

	pParam->ParameterEx[TYPE_SYSTEM_NTPEX_OLD][0] = pParam->ParameterEx[TYPE_SYSTEM_CAMERA_NIGHT_OLD][0]+pParam->ParameterEx[TYPE_SYSTEM_CAMERA_NIGHT_OLD][1];
	pParam->ParameterEx[TYPE_SYSTEM_NTPEX_OLD][1] = sizeof(NtpParamExOld_t);
	pParam->ParameterEx[TYPE_SYSTEM_NTPEX_OLD][2] = SYSTEM_NTPEX;

 
	pParam->Parameter[TYPE_SCHEDULE_OLD][0]= pParam->ParameterEx[TYPE_SYSTEM_NTPEX_OLD][0] + pParam->ParameterEx[TYPE_SYSTEM_NTPEX_OLD][1];
	pParam->Parameter[TYPE_SCHEDULE_OLD][1]= sizeof(ScheduleParamOld_t);
	pParam->Parameter[TYPE_SCHEDULE_OLD][2]= SCHEDULE;
 
	pParam->Parameter[TYPE_STREAM_MAIN_OLD][0]= pParam->Parameter[TYPE_SCHEDULE_OLD][0] + pParam->Parameter[TYPE_SCHEDULE_OLD][1];
	pParam->Parameter[TYPE_STREAM_MAIN_OLD][1]= sizeof(MainStreamParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_STREAM_MAIN_OLD][2]= STREAM_MAIN;

	pParam->Parameter[TYPE_STREAM_SUB_OLD][0]= pParam->Parameter[TYPE_STREAM_MAIN_OLD][0] + pParam->Parameter[TYPE_STREAM_MAIN_OLD][1];
	pParam->Parameter[TYPE_STREAM_SUB_OLD][1]= sizeof(SubStreamParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_STREAM_SUB_OLD][2]= STREAM_SUB;

	pParam->Parameter[TYPE_STREAM_MOBILE_OLD][0]= pParam->Parameter[TYPE_STREAM_SUB_OLD][0] + pParam->Parameter[TYPE_STREAM_SUB_OLD][1];
	pParam->Parameter[TYPE_STREAM_MOBILE_OLD][1]= sizeof(MobileStreamParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_STREAM_MOBILE_OLD][2]= STREAM_MOBILE;

	pParam->Parameter[TYPE_STREAM_AREA_OLD][0]= pParam->Parameter[TYPE_STREAM_MOBILE_OLD][0] + pParam->Parameter[TYPE_STREAM_MOBILE_OLD][1];
	pParam->Parameter[TYPE_STREAM_AREA_OLD][1]= sizeof(CutAreaStreamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_STREAM_AREA_OLD][2]= STREAM_CUTAREA;

	pParam->Parameter[TYPE_STREAM_ALARM_OLD][0]= pParam->Parameter[TYPE_STREAM_AREA_OLD][0] + pParam->Parameter[TYPE_STREAM_AREA_OLD][1];
	pParam->Parameter[TYPE_STREAM_ALARM_OLD][1]= sizeof(MainStreamParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_STREAM_ALARM_OLD][2]= STREAM_ALARM;

	pParam->ParameterEx[TYPE_STREAM_FOURTH_OLD][0]= pParam->Parameter[TYPE_STREAM_ALARM_OLD][0] + pParam->Parameter[TYPE_STREAM_ALARM_OLD][1];
	pParam->ParameterEx[TYPE_STREAM_FOURTH_OLD][1]= sizeof(MobileStreamParamOld_t)*MAX_CHN_NUM;
	pParam->ParameterEx[TYPE_STREAM_FOURTH_OLD][2]= STREAM_FOURTH;

 
	pParam->Parameter[TYPE_RECORD_GENERAL_OLD][0]= pParam->ParameterEx[TYPE_STREAM_FOURTH_OLD][0] + pParam->ParameterEx[TYPE_STREAM_FOURTH_OLD][1];
	pParam->Parameter[TYPE_RECORD_GENERAL_OLD][1]= sizeof(RecGeneralParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_RECORD_GENERAL_OLD][2]= RECORD_GENERAL;

	pParam->Parameter[TYPE_RECORD_COLOR_OLD][0]= pParam->Parameter[TYPE_RECORD_GENERAL_OLD][0] + pParam->Parameter[TYPE_RECORD_GENERAL_OLD][1];
	pParam->Parameter[TYPE_RECORD_COLOR_OLD][1]= sizeof(ColorParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_RECORD_COLOR_OLD][2]= RECORD_COLOR;

	pParam->Parameter[TYPE_BLACKWHITE_COLOR_OLD][0]= pParam->Parameter[TYPE_RECORD_COLOR_OLD][0] + pParam->Parameter[TYPE_RECORD_COLOR_OLD][1];
	pParam->Parameter[TYPE_BLACKWHITE_COLOR_OLD][1]= sizeof(BlackWhiteColorParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_BLACKWHITE_COLOR_OLD][2]= RECORD_BWCOLOR;

	pParam->Parameter[TYPE_RECORD_SMARTRECORD_OLD][0]= pParam->Parameter[TYPE_BLACKWHITE_COLOR_OLD][0] + pParam->Parameter[TYPE_BLACKWHITE_COLOR_OLD][1];
	pParam->Parameter[TYPE_RECORD_SMARTRECORD_OLD][1]= sizeof(SmartRecordParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_RECORD_SMARTRECORD_OLD][2]= RECORD_SMARTRECORD;

	pParam->Parameter[TYPE_RECORD_TIMINGSNAP_OLD][0]= pParam->Parameter[TYPE_RECORD_SMARTRECORD_OLD][0] + pParam->Parameter[TYPE_RECORD_SMARTRECORD_OLD][1];
	pParam->Parameter[TYPE_RECORD_TIMINGSNAP_OLD][1]= sizeof(TimingSnapParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_RECORD_TIMINGSNAP_OLD][2]= RECORD_TIMINGSNAP;

	pParam->Parameter[TYPE_RECORD_VOLUME_OLD][0]= pParam->Parameter[TYPE_RECORD_TIMINGSNAP_OLD][0] + pParam->Parameter[TYPE_RECORD_TIMINGSNAP_OLD][1];
	pParam->Parameter[TYPE_RECORD_VOLUME_OLD][1]= sizeof(VolumeParamOld_t);
	pParam->Parameter[TYPE_RECORD_VOLUME_OLD][2]= RECORD_VOLUME;

	pParam->ParameterEx[TYPE_RECORD_CAPTURE_OLD][0]= pParam->Parameter[TYPE_RECORD_VOLUME_OLD][0] + pParam->Parameter[TYPE_RECORD_VOLUME_OLD][1];
	pParam->ParameterEx[TYPE_RECORD_CAPTURE_OLD][1]= sizeof(CaptureParamOld_t)*MAX_CHN_NUM;
	pParam->ParameterEx[TYPE_RECORD_CAPTURE_OLD][2]= RECORD_CAPTURE;
 
	pParam->Parameter[TYPE_LIVE_GENERAL_OLD][0]= pParam->ParameterEx[TYPE_RECORD_CAPTURE_OLD][0] + pParam->ParameterEx[TYPE_RECORD_CAPTURE_OLD][1];
	pParam->Parameter[TYPE_LIVE_GENERAL_OLD][1]= sizeof(LiveGeneralParamOld_t);
	pParam->Parameter[TYPE_LIVE_GENERAL_OLD][2]= LIVE_GENERAL;

	pParam->Parameter[TYPE_LIVE_OSD_OLD][0]= pParam->Parameter[TYPE_LIVE_GENERAL_OLD][0] + pParam->Parameter[TYPE_LIVE_GENERAL_OLD][1];
#ifdef _SUPPORT_THERMAL_
	pParam->Parameter[TYPE_LIVE_OSD_OLD][1]= sizeof(OSDParamOld_t)*MAX_OSD_NUM*MAX_CHN_NUM;
#else
	pParam->Parameter[TYPE_LIVE_OSD_OLD][1]= sizeof(OSDParamOld_t)*8*MAX_CHN_NUM;
#endif
	pParam->Parameter[TYPE_LIVE_OSD_OLD][2]= LIVE_OSD;

	pParam->ParameterEx[TYPE_LIVE_NEWOSD_OLD][0]= pParam->Parameter[TYPE_LIVE_OSD_OLD][0] + pParam->Parameter[TYPE_LIVE_OSD_OLD][1];
#ifdef _SUPPORT_THERMAL_
	pParam->ParameterEx[TYPE_LIVE_NEWOSD_OLD][1]= sizeof(NewOSDParamOld_t)*MAX_OSD_NUM*MAX_CHN_NUM;
#else
	pParam->ParameterEx[TYPE_LIVE_NEWOSD_OLD][1]= sizeof(NewOSDParamOld_t)*8*MAX_CHN_NUM;
#endif
	pParam->ParameterEx[TYPE_LIVE_NEWOSD_OLD][2]= LIVE_NEWOSD;

	pParam->Parameter[TYPE_LIVE_COVER_OLD][0]= pParam->ParameterEx[TYPE_LIVE_NEWOSD_OLD][0] + pParam->ParameterEx[TYPE_LIVE_NEWOSD_OLD][1];
	pParam->Parameter[TYPE_LIVE_COVER_OLD][1]= sizeof(CoverParamOld_t)*4*MAX_CHN_NUM;
	pParam->Parameter[TYPE_LIVE_COVER_OLD][2]= LIVE_COVER;
	// 2016.03.09
	pParam->Parameter[TYPE_LIVE_INT_MANAGE_OLD][0]= pParam->Parameter[TYPE_LIVE_COVER_OLD][0] + pParam->Parameter[TYPE_LIVE_COVER_OLD][1];
	pParam->Parameter[TYPE_LIVE_INT_MANAGE_OLD][1]= sizeof(IntManageParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_LIVE_INT_MANAGE_OLD][2]= LIVE_INT_MANAGE;
	pParam->Parameter[TYPE_PREVIEW_CTRL_OLD][0]= pParam->Parameter[TYPE_LIVE_INT_MANAGE_OLD][0] + pParam->Parameter[TYPE_LIVE_INT_MANAGE_OLD][1];
	pParam->Parameter[TYPE_PREVIEW_CTRL_OLD][1]= sizeof(PreviewCtrlOld_t);
	pParam->Parameter[TYPE_PREVIEW_CTRL_OLD][2]= PREVIEW_CTRL;

	pParam->Parameter[TYPE_MULIT_ROW_OSD_OLD][0]= pParam->Parameter[TYPE_PREVIEW_CTRL_OLD][0] + pParam->Parameter[TYPE_PREVIEW_CTRL_OLD][1];

	pParam->Parameter[TYPE_MULIT_ROW_OSD_OLD][1]= sizeof(MULIT_ROW_OSDParamOld_t);
	pParam->Parameter[TYPE_MULIT_ROW_OSD_OLD][2]= MULIT_ROW_OSD;

	 
	pParam->Parameter[TYPE_NETWORK_GRNERAL_OLD][0]= pParam->Parameter[TYPE_MULIT_ROW_OSD_OLD][0] + pParam->Parameter[TYPE_MULIT_ROW_OSD_OLD][1];
	pParam->Parameter[TYPE_NETWORK_GRNERAL_OLD][1]= sizeof(NetGeneralParamOld_t);
	pParam->Parameter[TYPE_NETWORK_GRNERAL_OLD][2]= NETWORK_GRNERAL;

	pParam->Parameter[TYPE_NETWORK_3G_OLD][0]= pParam->Parameter[TYPE_NETWORK_GRNERAL_OLD][0] + pParam->Parameter[TYPE_NETWORK_GRNERAL_OLD][1];
	pParam->Parameter[TYPE_NETWORK_3G_OLD][1]= sizeof(Net3GParamOld_t);
	pParam->Parameter[TYPE_NETWORK_3G_OLD][2]= NETWORK_3G;

	pParam->Parameter[TYPE_NETWORK_WIFI_OLD][0]= pParam->Parameter[TYPE_NETWORK_3G_OLD][0] + pParam->Parameter[TYPE_NETWORK_3G_OLD][1];
	pParam->Parameter[TYPE_NETWORK_WIFI_OLD][1]= sizeof(WifiParamOld_t);
	pParam->Parameter[TYPE_NETWORK_WIFI_OLD][2]= NETWORK_WIFI;

	pParam->Parameter[TYPE_NETWORK_PLATFORM_OLD][0]= pParam->Parameter[TYPE_NETWORK_WIFI_OLD][0] + pParam->Parameter[TYPE_NETWORK_WIFI_OLD][1];
	pParam->Parameter[TYPE_NETWORK_PLATFORM_OLD][1]= sizeof(PlatformParamOld_t);
	pParam->Parameter[TYPE_NETWORK_PLATFORM_OLD][2]= NETWORK_PLATFORM;

	pParam->Parameter[TYPE_NETWORK_MOBILE_OLD][0]= pParam->Parameter[TYPE_NETWORK_PLATFORM_OLD][0] + pParam->Parameter[TYPE_NETWORK_PLATFORM_OLD][1];
	pParam->Parameter[TYPE_NETWORK_MOBILE_OLD][1]= sizeof(MobileParamOld_t);
	pParam->Parameter[TYPE_NETWORK_MOBILE_OLD][2]= NETWORK_MOBILE;

	pParam->Parameter[TYPE_NETWORK_EMAIL_OLD][0]= pParam->Parameter[TYPE_NETWORK_MOBILE_OLD][0] + pParam->Parameter[TYPE_NETWORK_MOBILE_OLD][1];
	pParam->Parameter[TYPE_NETWORK_EMAIL_OLD][1]= sizeof(EmailParamOld_t);
	pParam->Parameter[TYPE_NETWORK_EMAIL_OLD][2]= NETWORK_EMAIL;

	pParam->Parameter[TYPE_NETWORK_DDNS_OLD][0]= pParam->Parameter[TYPE_NETWORK_EMAIL_OLD][0] + pParam->Parameter[TYPE_NETWORK_EMAIL_OLD][1];
	pParam->Parameter[TYPE_NETWORK_DDNS_OLD][1]= sizeof(DdnsParamOld_t);
	pParam->Parameter[TYPE_NETWORK_DDNS_OLD][2]= NETWORK_DDNS;

	pParam->Parameter[TYPE_NETWORK_RTSP_OLD][0]= pParam->Parameter[TYPE_NETWORK_DDNS_OLD][0] + pParam->Parameter[TYPE_NETWORK_DDNS_OLD][1];
	pParam->Parameter[TYPE_NETWORK_RTSP_OLD][1]= sizeof(RtspParamOld_t);
	pParam->Parameter[TYPE_NETWORK_RTSP_OLD][2]= NETWORK_RTSP;

	pParam->Parameter[TYPE_NETWORK_FTP_OLD][0]= pParam->Parameter[TYPE_NETWORK_RTSP_OLD][0] + pParam->Parameter[TYPE_NETWORK_RTSP_OLD][1];
	pParam->Parameter[TYPE_NETWORK_FTP_OLD][1]= sizeof(FtpParamOld_t);
	pParam->Parameter[TYPE_NETWORK_FTP_OLD][2]= NETWORK_FTP;

	pParam->Parameter[TYPE_NETWORK_CLOUD_OLD][0]= pParam->Parameter[TYPE_NETWORK_FTP_OLD][0] + pParam->Parameter[TYPE_NETWORK_FTP_OLD][1];
	pParam->Parameter[TYPE_NETWORK_CLOUD_OLD][1]= sizeof(CloudStorageParamOld_t);
	pParam->Parameter[TYPE_NETWORK_CLOUD_OLD][2]= NETWORK_CLOUD;

	pParam->Parameter[TYPE_NETWORK_P2P_OLD][0]= pParam->Parameter[TYPE_NETWORK_CLOUD_OLD][0] + pParam->Parameter[TYPE_NETWORK_CLOUD_OLD][1];
	pParam->Parameter[TYPE_NETWORK_P2P_OLD][1]= sizeof(P2PParamOld_t);
	pParam->Parameter[TYPE_NETWORK_P2P_OLD][2]= NETWORK_P2P;

	pParam->Parameter[TYPE_NETWORK_IPFILTER_OLD][0]= pParam->Parameter[TYPE_NETWORK_P2P_OLD][0] + pParam->Parameter[TYPE_NETWORK_P2P_OLD][1];
	pParam->Parameter[TYPE_NETWORK_IPFILTER_OLD][1]= sizeof(IPFilterParamOld_t);
	pParam->Parameter[TYPE_NETWORK_IPFILTER_OLD][2]= NETWORK_IPFILTER;

	pParam->Parameter[TYPE_NETWORK_GB28181_OLD][0]= pParam->Parameter[TYPE_NETWORK_IPFILTER_OLD][0] + pParam->Parameter[TYPE_NETWORK_IPFILTER_OLD][1];
	pParam->Parameter[TYPE_NETWORK_GB28181_OLD][1]= sizeof(GB28181ParamOld_t);
	pParam->Parameter[TYPE_NETWORK_GB28181_OLD][2]= NETWORK_GB28181;

	pParam->ParameterEx[TYPE_NETWORK_GB28181_NEW_OLD][0]= pParam->Parameter[TYPE_NETWORK_GB28181_OLD][0] + pParam->Parameter[TYPE_NETWORK_GB28181_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_GB28181_NEW_OLD][1]= sizeof(NewGB28181ParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_GB28181_NEW_OLD][2]= NETWORK_GB28181_NEW;

	pParam->Parameter[TYPE_NETWORK_FTPUPGRADE_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_GB28181_NEW_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_GB28181_NEW_OLD][1];
	pParam->Parameter[TYPE_NETWORK_FTPUPGRADE_OLD][1]= sizeof(FtpUpgradeParamOld_t);
	pParam->Parameter[TYPE_NETWORK_FTPUPGRADE_OLD][2]= NETWORK_FTPUPGRADE;

	pParam->Parameter[TYPE_NETWORK_PUSH_OLD][0]= pParam->Parameter[TYPE_NETWORK_FTPUPGRADE_OLD][0] + pParam->Parameter[TYPE_NETWORK_FTPUPGRADE_OLD][1];
	pParam->Parameter[TYPE_NETWORK_PUSH_OLD][1]= sizeof(PushInfoParamOld_t)*MAX_PUSH_NUM;
	pParam->Parameter[TYPE_NETWORK_PUSH_OLD][2]= NETWORK_PUSH;

	pParam->Parameter[TYPE_NETWORK_IPV6_OLD][0]= pParam->Parameter[TYPE_NETWORK_PUSH_OLD][0] + pParam->Parameter[TYPE_NETWORK_PUSH_OLD][1];
	pParam->Parameter[TYPE_NETWORK_IPV6_OLD][1]= sizeof(Ipv6settingOld_t);
	pParam->Parameter[TYPE_NETWORK_IPV6_OLD][2]= NETWORK_IPV6;

	pParam->Parameter[TYPE_NETWORK_EPLAT_OLD][0]= pParam->Parameter[TYPE_NETWORK_IPV6_OLD][0] + pParam->Parameter[TYPE_NETWORK_IPV6_OLD][1];
	pParam->Parameter[TYPE_NETWORK_EPLAT_OLD][1]= sizeof(Eplateform_info_Old_t);
	pParam->Parameter[TYPE_NETWORK_EPLAT_OLD][2]= NETWORK_EPLAT;

	pParam->Parameter[TYPE_NETWORK_ONVIF_OLD][0]= pParam->Parameter[TYPE_NETWORK_EPLAT_OLD][0] + pParam->Parameter[TYPE_NETWORK_EPLAT_OLD][1];
	pParam->Parameter[TYPE_NETWORK_ONVIF_OLD][1]= sizeof(OnvifParamOld_t);
	pParam->Parameter[TYPE_NETWORK_ONVIF_OLD][2]= NETWORK_ONVIF;

	pParam->Parameter[TYPE_NETWORK_IPEYE_OLD][0]= pParam->Parameter[TYPE_NETWORK_ONVIF_OLD][0] + pParam->Parameter[TYPE_NETWORK_ONVIF_OLD][1];
	pParam->Parameter[TYPE_NETWORK_IPEYE_OLD][1]= sizeof(IpeyeParamOld_t);
	pParam->Parameter[TYPE_NETWORK_IPEYE_OLD][2]= NETWORK_IPEYE;

	pParam->ParameterEx[TYPE_NETWORK_SNMP_OLD][0]= pParam->Parameter[TYPE_NETWORK_IPEYE_OLD][0] + pParam->Parameter[TYPE_NETWORK_IPEYE_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_SNMP_OLD][1]= sizeof(SnmpParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_SNMP_OLD][2]= NETWORK_SNMP;

	pParam->Parameter[TYPE_NETWORK_VVPUSH_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_SNMP_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_SNMP_OLD][1];
	pParam->Parameter[TYPE_NETWORK_VVPUSH_OLD][1]= sizeof(VVPushSubscripParamOld_t);
	pParam->Parameter[TYPE_NETWORK_VVPUSH_OLD][2]= NETWORK_VVPUSH;

	pParam->ParameterEx[TYPE_NETWORK_HTTPS_OLD][0]= pParam->Parameter[TYPE_NETWORK_VVPUSH_OLD][0] + pParam->Parameter[TYPE_NETWORK_VVPUSH_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_HTTPS_OLD][1]= sizeof(HttpsParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_HTTPS_OLD][2]= NETWORK_HTTPS;

	pParam->ParameterEx[TYPE_NETWORK_HTTPS_FILE_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_HTTPS_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_HTTPS_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_HTTPS_FILE_OLD][1]= sizeof(HttpsFileParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_HTTPS_FILE_OLD][2]= NETWORK_HTTPS_FILE;

	pParam->ParameterEx[TYPE_NETWORK_EMAIL_NEW_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_HTTPS_FILE_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_HTTPS_FILE_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_EMAIL_NEW_OLD][1]= sizeof(NewEmailParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_EMAIL_NEW_OLD][2]= NETWORK_EMAIL_NEW;

	pParam->ParameterEx[TYPE_NETWORK_FTP_NEW_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_EMAIL_NEW_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_EMAIL_NEW_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_FTP_NEW_OLD][1]= sizeof(NewFtpParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_FTP_NEW_OLD][2]= NETWORK_FTP_NEW;

	pParam->ParameterEx[TYPE_NETWORK_ONVIF_SET_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_FTP_NEW_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_FTP_NEW_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_ONVIF_SET_OLD][1]= sizeof(OnvifParamSetOld_t);
	pParam->ParameterEx[TYPE_NETWORK_ONVIF_SET_OLD][2]= NETWORK_ONVIF_SET;

	pParam->ParameterEx[TYPE_NETWORK_WIRELESS_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_ONVIF_SET_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_ONVIF_SET_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_WIRELESS_OLD][1]= sizeof(WirelessOld_t);
	pParam->ParameterEx[TYPE_NETWORK_WIRELESS_OLD][2]= NETWORK_WIRELESS;

	pParam->ParameterEx[TYPE_NETWORK_IPFILTER_NEW_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_WIRELESS_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_WIRELESS_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_IPFILTER_NEW_OLD][1]= sizeof(NewIPFilterParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_IPFILTER_NEW_OLD][2]= NETWORK_IPFILTER_NEW;

	pParam->ParameterEx[TYPE_NETWORK_MULTICAST_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_IPFILTER_NEW_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_IPFILTER_NEW_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_MULTICAST_OLD][1]= sizeof(MulticastParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_MULTICAST_OLD][2]= NETWORK_MULTICAST;

	pParam->ParameterEx[TYPE_NETWORK_WIFI_NEW_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_MULTICAST_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_MULTICAST_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_WIFI_NEW_OLD][1]= sizeof(NewWifiParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_WIFI_NEW_OLD][2]= NETWORK_WIFI_NEW;

	pParam->ParameterEx[TYPE_NETWORK_MOJING_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_WIFI_NEW_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_WIFI_NEW_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_MOJING_OLD][1]= sizeof(MojingParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_MOJING_OLD][2]= NETWORK_MOJING;

	pParam->ParameterEx[TYPE_NETWORK_MOFANG_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_MOJING_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_MOJING_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_MOFANG_OLD][1]= sizeof(MofangParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_MOFANG_OLD][2]= NETWORK_MOFANG;

	pParam->Parameter[TYPE_ALARM_IO_OLD][0]= pParam->ParameterEx[TYPE_NETWORK_MOFANG_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_MOFANG_OLD][1];
	pParam->Parameter[TYPE_ALARM_IO_OLD][1]= sizeof(IOParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_ALARM_IO_OLD][2]= ALARM_IOALARM;

#ifdef _SUPPORT_EVENTPUSH_
	pParam->ParameterEx[TYPE_ALARM_EVENT_OLD][0]= pParam->Parameter[TYPE_ALARM_IO_OLD][0] + pParam->Parameter[TYPE_ALARM_IO_OLD][1];
	pParam->ParameterEx[TYPE_ALARM_EVENT_OLD][1]= sizeof(EventMotionParamOld_t)*MAX_CHN_NUM;
	pParam->ParameterEx[TYPE_ALARM_EVENT_OLD][2]= ALARM_EVENTMOTION;

	pParam->Parameter[TYPE_ALARM_MOTION_OLD][0]= pParam->ParameterEx[TYPE_ALARM_EVENT_OLD][0] + pParam->ParameterEx[TYPE_ALARM_EVENT_OLD][1];
#else
	pParam->Parameter[TYPE_ALARM_MOTION_OLD][0]= pParam->Parameter[TYPE_ALARM_IO_OLD][0] + pParam->Parameter[TYPE_ALARM_IO_OLD][1];
#endif
	pParam->Parameter[TYPE_ALARM_MOTION_OLD][1]= sizeof(MotionParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_ALARM_MOTION_OLD][2]= ALARM_MOTIONALARM;

	pParam->Parameter[TYPE_ALARM_OD_OLD][0]= pParam->Parameter[TYPE_ALARM_MOTION_OLD][0] + pParam->Parameter[TYPE_ALARM_MOTION_OLD][1];
	pParam->Parameter[TYPE_ALARM_OD_OLD][1]= sizeof(ODParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_ALARM_OD_OLD][2]= ALARM_ODALARM;

	pParam->Parameter[TYPE_ALARM_NET_OLD][0]= pParam->Parameter[TYPE_ALARM_OD_OLD][0] + pParam->Parameter[TYPE_ALARM_OD_OLD][1];
	pParam->Parameter[TYPE_ALARM_NET_OLD][1]= sizeof(NetAbnormalParamOld_t);
	pParam->Parameter[TYPE_ALARM_NET_OLD][2]= ALARM_NETABNORMAL;

	// 2015.11.19
	pParam->Parameter[TYPE_ALARM_PEA_LINE_OLD][0]= pParam->Parameter[TYPE_ALARM_NET_OLD][0] + pParam->Parameter[TYPE_ALARM_NET_OLD][1];
	pParam->Parameter[TYPE_ALARM_PEA_LINE_OLD][1]= sizeof(PerimeterLineParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_ALARM_PEA_LINE_OLD][2]= ALARM_PERIMETERLINE;
	// 2015.11.19
	pParam->Parameter[TYPE_ALARM_PEA_PERIMETER_OLD][0]= pParam->Parameter[TYPE_ALARM_PEA_LINE_OLD][0] + pParam->Parameter[TYPE_ALARM_PEA_LINE_OLD][1];
	pParam->Parameter[TYPE_ALARM_PEA_PERIMETER_OLD][1]= sizeof(PerimeterParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_ALARM_PEA_PERIMETER_OLD][2]= ALARM_PERIMETER;
	// 2015.11.19
	pParam->Parameter[TYPE_ALARM_OSC_OLD][0]= pParam->Parameter[TYPE_ALARM_PEA_PERIMETER_OLD][0] + pParam->Parameter[TYPE_ALARM_PEA_PERIMETER_OLD][1];
	pParam->Parameter[TYPE_ALARM_OSC_OLD][1]= sizeof(OscParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_ALARM_OSC_OLD][2]= ALARM_OSCALARM;
	// 2016.03.09
	pParam->Parameter[TYPE_ALARM_PD_OLD][0]= pParam->Parameter[TYPE_ALARM_OSC_OLD][0] + pParam->Parameter[TYPE_ALARM_OSC_OLD][1];
	pParam->Parameter[TYPE_ALARM_PD_OLD][1]= sizeof(PDFDCCParamOld_t)*MAX_CHN_NUM;//MAX_CHN_NUM;
	pParam->Parameter[TYPE_ALARM_PD_OLD][2]= ALARM_INT_HD;
	// 2016.03.09
	pParam->Parameter[TYPE_ALARM_FD_OLD][0]= pParam->Parameter[TYPE_ALARM_PD_OLD][0] + pParam->Parameter[TYPE_ALARM_PD_OLD][1];
	pParam->Parameter[TYPE_ALARM_FD_OLD][1]= sizeof(PDFDCCParamOld_t)*MAX_CHN_NUM;//MAX_CHN_NUM;
	pParam->Parameter[TYPE_ALARM_FD_OLD][2]= ALARM_INT_FD;
	// 2016.03.09
	pParam->Parameter[TYPE_ALARM_CC_OLD][0]= pParam->Parameter[TYPE_ALARM_FD_OLD][0] + pParam->Parameter[TYPE_ALARM_FD_OLD][1];
	pParam->Parameter[TYPE_ALARM_CC_OLD][1]= sizeof(PDFDCCParamOld_t)*MAX_CHN_NUM;//MAX_CHN_NUM;
	pParam->Parameter[TYPE_ALARM_CC_OLD][2]= ALARM_INT_CC;

	pParam->Parameter[TYPE_ALARM_PIR_MOTION_OLD][0]= pParam->Parameter[TYPE_ALARM_CC_OLD][0] + pParam->Parameter[TYPE_ALARM_CC_OLD][1];
	pParam->Parameter[TYPE_ALARM_PIR_MOTION_OLD][1]= sizeof(MotionPirParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_ALARM_PIR_MOTION_OLD][2]= ALARM_PIR_MOTION;

	pParam->Parameter[TYPE_HGINT_PARAM_OLD][0]= pParam->Parameter[TYPE_ALARM_PIR_MOTION_OLD][0] + pParam->Parameter[TYPE_ALARM_PIR_MOTION_OLD][1];
	pParam->Parameter[TYPE_HGINT_PARAM_OLD][1]= sizeof(HGIntParamOld_t)*MAX_CHN_NUM;
	pParam->Parameter[TYPE_HGINT_PARAM_OLD][2]= HG_INT_PARAM;
	// 2018.03.23
	pParam->ParameterEx[TYPE_COUNT_CC_OLD][0]= pParam->Parameter[TYPE_HGINT_PARAM_OLD][0] + pParam->Parameter[TYPE_HGINT_PARAM_OLD][1];
	pParam->ParameterEx[TYPE_COUNT_CC_OLD][1]= sizeof(AlarmCC_Count_Old_t)*MAX_CHN_NUM;
	pParam->ParameterEx[TYPE_COUNT_CC_OLD][2]= ALARM_CC_COUNT;

	pParam->ParameterEx[TYPE_SOUND_DETECTION_OLD][0]= pParam->ParameterEx[TYPE_COUNT_CC_OLD][0] + pParam->ParameterEx[TYPE_COUNT_CC_OLD][1];
	pParam->ParameterEx[TYPE_SOUND_DETECTION_OLD][1]= sizeof(SoundDetectionParamOld_t)*MAX_CHN_NUM;
	pParam->ParameterEx[TYPE_SOUND_DETECTION_OLD][2]= SOUND_DETECTION;

	pParam->ParameterEx[TYPE_PIR_SCHEDULE_SET_OLD][0]= pParam->ParameterEx[TYPE_SOUND_DETECTION_OLD][0] + pParam->ParameterEx[TYPE_SOUND_DETECTION_OLD][1];
	pParam->ParameterEx[TYPE_PIR_SCHEDULE_SET_OLD][1]= sizeof(PirScheduleParamOld_t);
	pParam->ParameterEx[TYPE_PIR_SCHEDULE_SET_OLD][2]= PIR_SCHEDULE_SET;

	pParam->ParameterEx[TYPE_ALARM_HEATMAP_OLD][0]= pParam->ParameterEx[TYPE_PIR_SCHEDULE_SET_OLD][0] + pParam->ParameterEx[TYPE_PIR_SCHEDULE_SET_OLD][1];
	pParam->ParameterEx[TYPE_ALARM_HEATMAP_OLD][1]= sizeof(HeatMapParamOld_t)*MAX_CHN_NUM;
	pParam->ParameterEx[TYPE_ALARM_HEATMAP_OLD][2]= ALARM_INT_HEATMAP;
	 
	pParam->Parameter[TYPE_STORAGE_DEVICE_OLD][0]= pParam->ParameterEx[TYPE_ALARM_HEATMAP_OLD][0] + pParam->ParameterEx[TYPE_ALARM_HEATMAP_OLD][1];
	pParam->Parameter[TYPE_STORAGE_DEVICE_OLD][1]= sizeof(StorageDevParamOld_t);
	pParam->Parameter[TYPE_STORAGE_DEVICE_OLD][2]= STORAGE_DEVICE;

	 
	pParam->Parameter[TYPE_PTZ_SETING_OLD][0]= pParam->Parameter[TYPE_STORAGE_DEVICE_OLD][0] + pParam->Parameter[TYPE_STORAGE_DEVICE_OLD][1];
	pParam->Parameter[TYPE_PTZ_SETING_OLD][1]= sizeof(Ptz_Set_Old_t);
	pParam->Parameter[TYPE_PTZ_SETING_OLD][2]= PTZ_SETING;

	 
	pParam->ParameterEx[TYPE_PRESET_INFO_PARAM_OLD][0]= pParam->Parameter[TYPE_PTZ_SETING_OLD][0] + pParam->Parameter[TYPE_PTZ_SETING_OLD][1];
	pParam->ParameterEx[TYPE_PRESET_INFO_PARAM_OLD][1]= sizeof(PresetInfoParamOld_t);
	pParam->ParameterEx[TYPE_PRESET_INFO_PARAM_OLD][2]= PRESET_INFO_PARAM;

#if 0
	 
	pParam->Parameter[TYPE_DOME_PTZ_INFO][0]= pParam->Parameter[TYPE_PTZ_SETING][0] + pParam->Parameter[TYPE_PTZ_SETING][1];
	pParam->Parameter[TYPE_DOME_PTZ_INFO][1]= sizeof(DOME_PTZ_INFO_S);
	pParam->Parameter[TYPE_DOME_PTZ_INFO][2]= PTZ_DOME_INFO;
#endif
	pParam->Parameter[TYPE_FISHEYE_SET_OLD][0]= pParam->ParameterEx[TYPE_PRESET_INFO_PARAM_OLD][0] + pParam->ParameterEx[TYPE_PRESET_INFO_PARAM_OLD][1];
	pParam->Parameter[TYPE_FISHEYE_SET_OLD][1]= sizeof(FishEyeParamOld_t);
	pParam->Parameter[TYPE_FISHEYE_SET_OLD][2]= FISHEYE_SET;

	pParam->Parameter[TYPE_FLOODLIGHT_PARAM_OLD][0] = pParam->Parameter[TYPE_FISHEYE_SET_OLD][0] + pParam->Parameter[TYPE_FISHEYE_SET_OLD][1];
	pParam->Parameter[TYPE_FLOODLIGHT_PARAM_OLD][1] = sizeof(FloodLightParamOld_t);
	pParam->Parameter[TYPE_FLOODLIGHT_PARAM_OLD][2] = FLOODLIGHT_PARAM;

	pParam->ParameterEx[TYPE_NETWORK_CLOUD_NEW_OLD][0]= pParam->Parameter[TYPE_FLOODLIGHT_PARAM_OLD][0] + pParam->Parameter[TYPE_FLOODLIGHT_PARAM_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_CLOUD_NEW_OLD][1] = sizeof(NewCloudStorageOld_t);
	pParam->ParameterEx[TYPE_NETWORK_CLOUD_NEW_OLD][2] = NETWORK_CLOUD_NEW;

	pParam->ParameterEx[TYPE_NETWORK_URMETHTTP_OLD][0] = pParam->ParameterEx[TYPE_NETWORK_CLOUD_NEW_OLD][0] + pParam->ParameterEx[TYPE_NETWORK_CLOUD_NEW_OLD][1];
	pParam->ParameterEx[TYPE_NETWORK_URMETHTTP_OLD][1] = sizeof(UrmetHttpParamOld_t);
	pParam->ParameterEx[TYPE_NETWORK_URMETHTTP_OLD][2] = NETWORK_URMETHTTP;

	pParam->ParameterEx[TYPE_PTZ_SCHEDULE_SET_OLD][0] = pParam->ParameterEx[TYPE_NETWORK_URMETHTTP_OLD][0]+pParam->ParameterEx[TYPE_NETWORK_URMETHTTP_OLD][1];
	pParam->ParameterEx[TYPE_PTZ_SCHEDULE_SET_OLD][1] = sizeof(PtzScheduleSetOld_t);
	pParam->ParameterEx[TYPE_PTZ_SCHEDULE_SET_OLD][2] = PTZ_SCHEDULE_SET;

	pParam->ParameterEx[TYPE_NAS_DEVICE_OLD][0] = pParam->ParameterEx[TYPE_PTZ_SCHEDULE_SET_OLD][0]+pParam->ParameterEx[TYPE_PTZ_SCHEDULE_SET_OLD][1];
	pParam->ParameterEx[TYPE_NAS_DEVICE_OLD][1] = sizeof(NASDeviceInfoOld_t);
	pParam->ParameterEx[TYPE_NAS_DEVICE_OLD][2] = NAS_DEVICES;

	pParam->ParameterEx[TYPE_HK_PTZ_INFO_OLD][0] = pParam->ParameterEx[TYPE_NAS_DEVICE_OLD][0]+pParam->ParameterEx[TYPE_NAS_DEVICE_OLD][1];
	pParam->ParameterEx[TYPE_HK_PTZ_INFO_OLD][1] = sizeof(PTZ_INFO_OLD_S);
	pParam->ParameterEx[TYPE_HK_PTZ_INFO_OLD][2] = HK_PTZ_INFO;

	pParam->ParameterEx[TYPE_CUSTOM_RECORD_OLD][0]= pParam->ParameterEx[TYPE_HK_PTZ_INFO_OLD][0] + pParam->ParameterEx[TYPE_HK_PTZ_INFO_OLD][1];
	pParam->ParameterEx[TYPE_CUSTOM_RECORD_OLD][1]= sizeof(CustomRecordParmOld_t);
	pParam->ParameterEx[TYPE_CUSTOM_RECORD_OLD][2]= CUSTOM_RECORD;
}

RS_S32 rsParamManage::AdaptParam(const RS_U32 magic, const RS_U32 Size, RS_VOID* pParam)
{
	if(!pParam || !VALID_PIDE(magic))
	{
		return -1;
	}
	RS_U32 u32IndexEnd = (m_pstRsIpcParam->Size > (RS_U32)TYPE_MAX_OLD) ? (RS_U32)TYPE_MAX_OLD : m_pstRsIpcParam->Size;
	RS_U32 *pParamIndex = NULL;
	for(RS_U32 i = TYPE_KEY_OLD; i < u32IndexEnd; i++)
	{
		if(i <= TYPE_MULIT_ROW_OSD_OLD)
		{
			pParamIndex = m_pstRsIpcParam->Parameter[(ParamTypeOld_E)i];
		}
		else
		{
			pParamIndex = m_pstRsIpcParam->ParameterEx[(ParamTypeOld_E)i];
		}
		if(pParamIndex[2] == magic)
		{
			RS_U32 u32Size = MIN(Size, pParamIndex[1]);
			RS_S8* pStartParam = (RS_S8*)m_pstRsIpcParam + pParamIndex[0];
			RS_S8* pEndParam = (RS_S8*)m_pstRsIpcParam + sizeof(RsIpcParamOld_t);
			if(pStartParam + u32Size > pEndParam)
			{
				DEBUG("ptr out of range!!!!!!!!!!!!!");
				if(m_pstRsIpcParam->KeyParam.IpcParamSize > sizeof(RsIpcParamOld_t))
				{
					rs_memcpy_s(pParam, pParamIndex[1], pStartParam, pParamIndex[1]);
				}
				else
				{
					return -1;
				}
			}
			else
			{
				rs_memcpy_s(pParam, u32Size, pStartParam, u32Size);
			}
			return 0;
		}		
	}
	return -1;
}

 
bool rsParamManage::CompatibleOldVerStParam(ParamTypeOld_E type, SGVector<char> &stParam)
{
	RsIpcParamOld_t *pstParam = (RsIpcParamOld_t *)stParam.data();
	switch(type)
	{
		case TYPE_NETWORK_EMAIL_NEW_OLD:
		{
			rs_memset_s(&pstParam->NetParamSet.NewEmail, sizeof(pstParam->NetParamSet.NewEmail), 0, sizeof(pstParam->NetParamSet.NewEmail));
			pstParam->NetParamSet.NewEmail.Port = pstParam->NetParamSet.Email.Port;
			pstParam->NetParamSet.NewEmail.SSLSwitch = pstParam->NetParamSet.Email.SSLSwitch;
			pstParam->NetParamSet.NewEmail.EmailSwitch = pstParam->NetParamSet.Email.EmailSwitch;
			pstParam->NetParamSet.NewEmail.Intervaltime = pstParam->NetParamSet.Email.Intervaltime;
			pstParam->NetParamSet.NewEmail.EmailSwitchCheck = pstParam->NetParamSet.Email.EmailSwitchCheck;
			pstParam->NetParamSet.NewEmail.kgCheck = pstParam->NetParamSet.Email.kgCheck;

			rs_memcpy_s(pstParam->NetParamSet.NewEmail.SMTP, sizeof(pstParam->NetParamSet.NewEmail.SMTP), pstParam->NetParamSet.Email.SMTP, sizeof(pstParam->NetParamSet.Email.SMTP));
			rs_memcpy_s(pstParam->NetParamSet.NewEmail.From, sizeof(pstParam->NetParamSet.NewEmail.From), pstParam->NetParamSet.Email.From, sizeof(pstParam->NetParamSet.Email.From));
			rs_memcpy_s(pstParam->NetParamSet.NewEmail.Password, sizeof(pstParam->NetParamSet.NewEmail.Password), pstParam->NetParamSet.Email.Password, sizeof(pstParam->NetParamSet.Email.Password));
			for(RS_U8 ToIndex = 0; ToIndex < 3; ToIndex++)
			{
				rs_memcpy_s(pstParam->NetParamSet.NewEmail.To[ToIndex], sizeof(pstParam->NetParamSet.NewEmail.To[ToIndex]), pstParam->NetParamSet.Email.To[ToIndex], \
							sizeof(pstParam->NetParamSet.Email.To[ToIndex]));
			}
			rs_memcpy_s(pstParam->NetParamSet.NewEmail.usename, sizeof(pstParam->NetParamSet.NewEmail.usename), pstParam->NetParamSet.Email.usename, \
							sizeof(pstParam->NetParamSet.Email.usename));
		}
			break;
		case TYPE_NETWORK_FTP_NEW_OLD:
		{
			rs_memset_s(&pstParam->NetParamSet.NewFtp, sizeof(pstParam->NetParamSet.NewFtp), 0, sizeof(pstParam->NetParamSet.NewFtp));
			pstParam->NetParamSet.NewFtp.FtpPort = pstParam->NetParamSet.Ftp.FtpPort;
			pstParam->NetParamSet.NewFtp.FtpSwitch = pstParam->NetParamSet.Ftp.FtpSwitch;
			pstParam->NetParamSet.NewFtp.TimeInterval = pstParam->NetParamSet.Ftp.TimeInterval;
			pstParam->NetParamSet.NewFtp.ReqTypeMask = pstParam->NetParamSet.Ftp.ReqTypeMask;
			pstParam->NetParamSet.NewFtp.RecType = pstParam->NetParamSet.Ftp.RecType;
			pstParam->NetParamSet.NewFtp.VideoSwitch = pstParam->NetParamSet.Ftp.VideoSwitch;

			rs_memcpy_s(pstParam->NetParamSet.NewFtp.FtpServer, sizeof(pstParam->NetParamSet.NewFtp.FtpServer), pstParam->NetParamSet.Ftp.FtpIpAddr, \
							sizeof(pstParam->NetParamSet.Ftp.FtpIpAddr));
			rs_memcpy_s(pstParam->NetParamSet.NewFtp.FtpLoginName, sizeof(pstParam->NetParamSet.NewFtp.FtpLoginName), pstParam->NetParamSet.Ftp.FtpLoginName, \
						sizeof(pstParam->NetParamSet.Ftp.FtpLoginName));
			rs_memcpy_s(pstParam->NetParamSet.NewFtp.FtpLoginPwd, sizeof(pstParam->NetParamSet.NewFtp.FtpLoginPwd), pstParam->NetParamSet.Ftp.FtpLoginPwd, \
						sizeof(pstParam->NetParamSet.Ftp.FtpLoginPwd));
			rs_memcpy_s(pstParam->NetParamSet.NewFtp.FilePath, sizeof(pstParam->NetParamSet.NewFtp.FilePath), pstParam->NetParamSet.Ftp.FilePath, \
						sizeof(pstParam->NetParamSet.Ftp.FilePath));
		}
			break;
		case TYPE_NETWORK_WIFI_NEW_OLD:
		{
			rs_memset_s(&pstParam->NetParamSet.NewWifiParam, sizeof(pstParam->NetParamSet.NewWifiParam), 0, sizeof(pstParam->NetParamSet.NewWifiParam));
            pstParam->NetParamSet.NewWifiParam.wifiSwitch = pstParam->NetParamSet.Wifi.WifiSwitch;
            pstParam->NetParamSet.NewWifiParam.encryptType = pstParam->NetParamSet.Wifi.EncryptType;
            pstParam->NetParamSet.NewWifiParam.authMode = pstParam->NetParamSet.Wifi.AuthMode;

            rs_memcpy_s(pstParam->NetParamSet.NewWifiParam.ssid, sizeof(pstParam->NetParamSet.NewWifiParam.ssid), pstParam->NetParamSet.Wifi.SSIDEx, \
                        sizeof(pstParam->NetParamSet.Wifi.SSIDEx));
            rs_memcpy_s(pstParam->NetParamSet.NewWifiParam.pwd, sizeof(pstParam->NetParamSet.NewWifiParam.pwd), pstParam->NetParamSet.Wifi.Pwd, \
                        sizeof(pstParam->NetParamSet.Wifi.Pwd));
            rs_memcpy_s(pstParam->NetParamSet.NewWifiParam.ip, sizeof(pstParam->NetParamSet.NewWifiParam.ip), pstParam->NetParamSet.Wifi.Ip, \
                        sizeof(pstParam->NetParamSet.NewWifiParam.ip));
            rs_memcpy_s(pstParam->NetParamSet.NewWifiParam.netmask, sizeof(pstParam->NetParamSet.NewWifiParam.netmask), pstParam->NetParamSet.Wifi.Netmask, \
                        sizeof(pstParam->NetParamSet.NewWifiParam.netmask));
            rs_memcpy_s(pstParam->NetParamSet.NewWifiParam.gateway, sizeof(pstParam->NetParamSet.NewWifiParam.gateway), pstParam->NetParamSet.Wifi.Gateway, \
                        sizeof(pstParam->NetParamSet.NewWifiParam.gateway));
            rs_memcpy_s(pstParam->NetParamSet.NewWifiParam.dns, sizeof(pstParam->NetParamSet.NewWifiParam.dns), pstParam->NetParamSet.Wifi.Dns, \
                        sizeof(pstParam->NetParamSet.NewWifiParam.dns));
		}
			break;
		#ifndef _UI_5_0_
		case TYPE_NETWORK_IPFILTER_NEW_OLD:
		{	
			rs_memset_s(&pstParam->NetParamSet.NewIPFilter, sizeof(pstParam->NetParamSet.NewIPFilter), 0, sizeof(pstParam->NetParamSet.NewIPFilter));
            int k = 0;
            for(int j = 0; j < MAX_IPFILTER_NUM; ++j)
            {
                if(pstParam->NetParamSet.IPFilter.FilterIPAddress[j].IPFilterEnable)
                {
                    rs_memcpy_s(pstParam->NetParamSet.NewIPFilter.Blacklist[k].StartIPAddress, sizeof(pstParam->NetParamSet.NewIPFilter.Blacklist[k].StartIPAddress), \
                            pstParam->NetParamSet.IPFilter.FilterIPAddress[j].IPAddr, \
                            sizeof(pstParam->NetParamSet.IPFilter.FilterIPAddress[j].IPAddr));
                    rs_memcpy_s(pstParam->NetParamSet.NewIPFilter.Blacklist[k].EndIPAddress, sizeof(pstParam->NetParamSet.NewIPFilter.Blacklist[k].EndIPAddress), \
                            pstParam->NetParamSet.IPFilter.FilterIPAddress[j].IPAddr, \
                            sizeof(pstParam->NetParamSet.IPFilter.FilterIPAddress[j].IPAddr));
                    pstParam->NetParamSet.NewIPFilter.Blacklist[k++].IPType = Ipv4Address;
                }
            }

            pstParam->NetParamSet.NewIPFilter.BlacklistCount = k - 1;

            rs_memcpy_s(pstParam->NetParamSet.NewIPFilter.Whitelist, sizeof(pstParam->NetParamSet.NewIPFilter.Whitelist), pstParam->NetParamSet.NewIPFilter.Blacklist, \
                            sizeof(pstParam->NetParamSet.NewIPFilter.Blacklist));
            pstParam->NetParamSet.NewIPFilter.WhitelistCount = pstParam->NetParamSet.NewIPFilter.BlacklistCount;

            pstParam->NetParamSet.NewIPFilter.EnableIPFilter = 1;
			if(pstParam->NetParamSet.IPFilter.FilterSwitch == 1)
			{
                pstParam->NetParamSet.NewIPFilter.ChooseIPFilter = 0;
			    pstParam->NetParamSet.NewIPFilter.BlacklistCount = 0;
                rs_memset_s(pstParam->NetParamSet.NewIPFilter.Blacklist, sizeof(pstParam->NetParamSet.NewIPFilter.Blacklist), 0, sizeof(pstParam->NetParamSet.NewIPFilter.Blacklist));
			}
            else if(pstParam->NetParamSet.IPFilter.FilterSwitch == 2)
            {
                pstParam->NetParamSet.NewIPFilter.ChooseIPFilter = 1;
			    pstParam->NetParamSet.NewIPFilter.WhitelistCount = 0;
                rs_memset_s(pstParam->NetParamSet.NewIPFilter.Whitelist, sizeof(pstParam->NetParamSet.NewIPFilter.Whitelist), 0, sizeof(pstParam->NetParamSet.NewIPFilter.Whitelist));
			}
			else
			{
                pstParam->NetParamSet.NewIPFilter.EnableIPFilter = 0;
			}
		}
			break;
		#endif
		case TYPE_SMART_SCHEDULE_OLD:
		{
			/* do nothing */
		}
			break;
		default:
			return false;
	}
	return true;
}

RS_S32 rsParamManage::ParameterUpdate()
{
	bool bWriteFlag = false;
	RS_U32 *pParamIndex = NULL;
	SGVector<char> stParamUpdata(sizeof(RsIpcParamOld_t), 0);
	InitParamIndex((RsIpcParamOld_t *)stParamUpdata.data());
	RsIpcParamOld_t *pstParamUpdata = (RsIpcParamOld_t *)stParamUpdata.data();
	for(int i = TYPE_KEY_OLD; i < TYPE_MAX_OLD; i++)
	{
		RS_S32 s32RetValue = 0;
		if(i <= TYPE_MULIT_ROW_OSD_OLD)
		{	
			pParamIndex = pstParamUpdata->Parameter[(ParamTypeOld_E)i];
		}
		else
		{	
			pParamIndex = pstParamUpdata->ParameterEx[(ParamTypeOld_E)i];
		}
		s32RetValue = AdaptParam(pParamIndex[2], pParamIndex[1], (RS_S8*)pstParamUpdata + pParamIndex[0]);
		if(-1 == s32RetValue && pParamIndex[2] != 0)
		{
			if(true != CompatibleOldVerStParam((ParamTypeOld_E)i, stParamUpdata))
			{
				DefaultStParameter((ParamTypeOld_E)i, pstParamUpdata);
				DEBUG("can't find index %#x", pParamIndex[2]);
				
				if(i == (RS_S32)TYPE_KEY_OLD)
				{
					DEBUG("key param was damaged, will read from p2p block!");
					ReadOnlyparam_t stReadOnlyParam;
					if(RS_FALSE == IpcParameter::Instance()->readonly_param()->ReadBackupParam(&stReadOnlyParam))
					{
						DEBUG("read keyParam from backup block failed!");
						return -1;
					}
					KeyParamOld_t *pKeyParam = &pstParamUpdata->KeyParam;
					rs_memcpy_s(pKeyParam->MacAddr, sizeof(pKeyParam->MacAddr), stReadOnlyParam.MacAddr, 6);
					rs_memcpy_s(pKeyParam->DeviceType, sizeof(pKeyParam->DeviceType), stReadOnlyParam.DeviceType, sizeof(pKeyParam->DeviceType));
					rs_memcpy_s(pKeyParam->DeviceName, sizeof(pKeyParam->DeviceName), stReadOnlyParam.DeviceName, sizeof(pKeyParam->DeviceName));
					rs_memcpy_s(pKeyParam->MainBoard, sizeof(pKeyParam->MainBoard), stReadOnlyParam.MainBoardType, sizeof(pKeyParam->MainBoard));
					rs_memcpy_s(pKeyParam->KeyUsedMagic, sizeof(pKeyParam->KeyUsedMagic), stReadOnlyParam.KeyUsedMagic, sizeof(pKeyParam->KeyUsedMagic));
				}
			}
		}
	}

	pstParamUpdata->Size = TYPE_MAX_OLD;
	RS_U64 u64Offset = sizeof(RS_U32) + sizeof(RS_U32) + sizeof(RS_U32)*(MAX_PARAMETER_NUM+MAX_PARAMETER_NUM_EX)*3+ sizeof(KeyParamOld_t);
	pstParamUpdata->keyParamCrc = GenerateCrc(0, (const RS_S8 *)pstParamUpdata + u64Offset, sizeof(RsIpcParamOld_t) - u64Offset);
	pstParamUpdata->KeyParam.IpcParamSize = sizeof(RsIpcParamOld_t);
	if(memcmp(m_pstRsIpcParam, pstParamUpdata, sizeof(RsIpcParamOld_t)) != 0 || \
		m_pstRsIpcParam->KeyParam.IpcParamSize != sizeof(RsIpcParamOld_t) || \
		m_pstRsIpcParam->KeyParam.IpcParamComprSize == 0 || \
		m_pstRsIpcParam->KeyParam.IpcParamComprSize > NORMAL_PARAM_SIZE)
	{
		bWriteFlag = true;
	}

	rs_memcpy_s(m_pstRsIpcParam, sizeof(RsIpcParamOld_t), pstParamUpdata, sizeof(RsIpcParamOld_t));
	IpcParameter::Instance()->VerifyAllParam(pstParamUpdata);
	rs_memcpy_s(m_pstRsIpcParam, sizeof(RsIpcParamOld_t), pstParamUpdata, sizeof(RsIpcParamOld_t));
	IpcParameter::Instance()->CompatibleJsParam((void *)m_pstRsIpcParam);
	#if 0
	if(bWriteFlag)//guweiqi
	{	
		pthread_rwlock_wrlock(&m_paraLock);
		rs_memcpy_s(m_pstRsIpcParam, sizeof(RsIpcParamOld_t), stParamUpdata.data(), sizeof(RsIpcParamOld_t));
		pthread_rwlock_unlock(&m_paraLock);
		MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
		WRITE_TO_FLASH(rsParamManage::Instance(),FLASH_PARAM_ALL, m_pstRsIpcParam, sizeof(RsIpcParamOld_t), MainThread::Instance()->blocked_restart_callback);
		while(MainThread::Instance()->m_bBlockedRestart)	usleep(100);
	}
	#endif
	return 0;
}

bool rsParamManage::SyncWriteParam(bool main_block, const RS_VOID *buf, size_t size)
{
	std::lock_guard<std::mutex> lock(rsParamManage::Instance()->m_paraFlashLock);
	RsIpcDeviceParamOld_t stIpcDeviceParam;
	rs_memset_s(&stIpcDeviceParam, sizeof(RsIpcDeviceParamOld_t), 0, sizeof(RsIpcDeviceParamOld_t));

	SGVector<char> write_param(NORMAL_PARAM_SIZE, 0x0);

	//rs_memcpy_s(stIpcDeviceParam.u8AsyncFlag, sizeof(stIpcDeviceParam.u8AsyncFlag), ASYNCSTROAGEFLAGE, sizeof(ASYNCSTROAGEFLAGE));
	rs_memcpy_s(&stIpcDeviceParam.KeyParam, sizeof(KeyParamOld_t), &rsParamManage::Instance()->m_pstRsIpcParam->KeyParam, sizeof(KeyParamOld_t));

	stIpcDeviceParam.KeyParam.IpcParamSize = 0; 				 
	stIpcDeviceParam.KeyParam.IpcParamComprSize = 0;			 
	rs_memcpy_s(write_param.data() + sizeof(RsIpcDeviceParamOld_t), size, buf, size);
	rs_memcpy_s(write_param.data(), write_param.size(), &stIpcDeviceParam, sizeof(RsIpcDeviceParamOld_t));

	DEBUG("param size:%#x, total size:%#x.", size, size + sizeof(RsIpcDeviceParamOld_t));

	if(!FlashManage::Instance()->WriteFlash((main_block ? FlashManage::MainNormalParam_E : FlashManage::Old_BackupNormalParam_E), write_param.data(), size + sizeof(RsIpcDeviceParamOld_t)))
	{
		DEBUG("write flash failed!");
		return false;
	}
	//sync();

	if((stIpcDeviceParam.KeyParam.UpgradeAddr != 0xffffffff && stIpcDeviceParam.KeyParam.UpgradeAddr != 0x00000000) && !main_block)
	{
		if(!FlashManage::Instance()->WriteFlash(FlashManage::MainNormalParam_E, write_param.data(), size + sizeof(RsIpcDeviceParamOld_t)))
		{
			DEBUG("write flash failed!");
			return false;
		}
		//sync();
	}
	return true;
}

bool rsParamManage::SyncReadParam(bool main_block, RS_VOID *buf, size_t size)
{
	std::lock_guard<std::mutex> lock(rsParamManage::Instance()->m_paraFlashLock);
    SGVector<char> read_param(NORMAL_PARAM_SIZE, 0x0);

	if(!FlashManage::Instance()->ReadFlash((main_block ? FlashManage::MainNormalParam_E : FlashManage::Old_BackupNormalParam_E), read_param.data(), NORMAL_PARAM_SIZE))
	{
		DEBUG("read failed!");
		return false;
	}

	rsParamManage::Instance()->m_vcSyncDecryptKeyInfo.resize(sizeof(RsIpcDeviceParamOld_t));
	rs_memcpy_s(rsParamManage::Instance()->m_vcSyncDecryptKeyInfo.data(), sizeof(RsIpcDeviceParamOld_t), read_param.data(), sizeof(RsIpcDeviceParamOld_t));
	rs_memcpy_s(buf, size, read_param.data() + sizeof(RsIpcDeviceParamOld_t), size);
	return true;
}

bool rsParamManage::SyncDecryptParam(void *buf, size_t size)
{
#if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_UPGRADE_ENCRYPTION_)
	RsIpcDeviceParamOld_t *pstRsParam = (RsIpcDeviceParamOld_t *)rsParamManage::Instance()->m_vcSyncDecryptKeyInfo.data();
	if(pstRsParam->KeyParam.ParamType == ParamType_EncryptCompress)
	{
		RsCipherParamOld_t stCipherParam = {0};
		rs_memcpy_s(stCipherParam.GcmSalt, sizeof(stCipherParam.GcmSalt), pstRsParam->KeyParam.GcmSalt, sizeof(stCipherParam.GcmSalt));
		rs_memcpy_s(stCipherParam.GcmTag, sizeof(stCipherParam.GcmTag), pstRsParam->KeyParam.GcmTag, sizeof(stCipherParam.GcmTag));
		if(1 != CCipherManange::Instance()->RsCipherDecrypt(RsAES_GCM_CT, (RS_U8 *)buf, (RS_U8 *)buf, size, stCipherParam.GcmTag, \
				NULL, NULL, stCipherParam.GcmSalt, NULL, 0))
		{
			DEBUG("param RsCipherDecrypt error ...");
			return false;
		}
	}
#endif

	return true;
}

bool rsParamManage::SyncEncryptParam(void *buf, size_t size)
{
#if defined(_SUPPORT_PARAM_ENCRYPTION_)
	RsCipherParamOld_t stCipherParam = {0};
	if (1 != CCipherManange::Instance()->RsCipherEncrypt(RsAES_GCM_CT, (RS_U8 *)buf, (RS_U8 *)buf, size, stCipherParam.GcmTag, NULL, NULL, stCipherParam.GcmSalt, NULL, 0))
	{
		DEBUG("param RsCipherEncrypt error ...");
		return false;
	}

	pthread_rwlock_wrlock(&rsParamManage::Instance()->m_paraLock);
	rs_memcpy_s(rsParamManage::Instance()->m_pstRsIpcParam->KeyParam.GcmSalt, sizeof(stCipherParam.GcmSalt), stCipherParam.GcmSalt, sizeof(stCipherParam.GcmSalt));
	rs_memcpy_s(rsParamManage::Instance()->m_pstRsIpcParam->KeyParam.GcmTag, sizeof(stCipherParam.GcmTag), stCipherParam.GcmTag, sizeof(stCipherParam.GcmTag));
	pthread_rwlock_unlock(&rsParamManage::Instance()->m_paraLock);
	mSleep(500);
#endif
	return true;
}

size_t rsParamManage::SyncGetStorageBlockSize()
{
    return IpcParameter::Instance()->GetParamBlockSize(FLASH_PARAM_ALL) - sizeof(RsIpcDeviceParamOld_t);
}

int rsParamManage::StorageImportParam(char* pImportParam, bool cipFlag)
{
	SGVector<char> struct_param{};
	SGVector<char> json_param{};
	IpcSysJsonPara::KeyParam_t stKeyParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);
	IpcSysJsonPara::NetGeneralParam_t stNetgenParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetgenParam);
	if(cipFlag)
	{
		ImpExpParaHead_t stParaHead;
		rs_memset_s(&stParaHead, sizeof(ImpExpParaHead_t), 0, sizeof(ImpExpParaHead_t));
		rs_memcpy_s(&stParaHead, sizeof(ImpExpParaHead_t), pImportParam, sizeof(ImpExpParaHead_t));
	#if defined(_SUPPORT_PARAM_ENCRYPTION_)
		if((stParaHead.cipherFlag != 0x11aa && stParaHead.cipherFlag != 0xaa11) || \
			memcmp(stParaHead.ExportParaMagic, EXPARA_INDEX_MAGIC, sizeof(EXPARA_INDEX_MAGIC)) != 0 || \
			memcmp(stParaHead.BoardType, pIpcJParmManage().getFuncSwitch()->UpgradePrefix, sizeof(pIpcJParmManage().getFuncSwitch()->UpgradePrefix)) != 0)
		{
			return -2;
		}
	#endif
		if((stParaHead.ParaSize == 0) || (stParaHead.JsonParaSize == 0))
		{
			return -2;
		}
		RS_ULONG uLStructSize = ALIGN_UP(stParaHead.ParaSize, 64);
		struct_param.resize(uLStructSize);
		
		RS_ULONG uLJsonComprSize = ALIGN_UP(stParaHead.JsonParaSize, 64);
		json_param.resize(uLJsonComprSize);
		
		RS_ULONG uLImportSize = uLStructSize + uLJsonComprSize;
		SGVector<char> import_param(uLImportSize, 0x0);
		RS_ULONG uLImportStoreSize = stParaHead.ParaStoreSize + stParaHead.JsonParaStoreSize;
		rs_memcpy_s(import_param.data(), import_param.size(), pImportParam + sizeof(ImpExpParaHead_t), (stParaHead.ParaStoreSize + stParaHead.JsonParaStoreSize));
#if defined(_SUPPORT_PARAM_ENCRYPTION_)
		RS_CIPHER_TYPE_E enEncType = RsAES_GCM_CT;
		if (1 != CCipherManange::Instance()->RsCipherDecrypt(enEncType, (unsigned char *)import_param.data(), (unsigned char *)import_param.data(), \
				uLImportStoreSize, stParaHead.ParaGcmTag, NULL, NULL,stParaHead.ParaGcmSalt, NULL, 0))
		{
			DEBUG("Decrypt error ...");
			return -1;
		}
#endif	
		if(uncompress((unsigned char *)struct_param.data(), &uLStructSize, (unsigned char *)import_param.data(), stParaHead.ParaStoreSize))
		{
			DEBUG("Uncompress error ...");
			return -1;
		}
		if(uncompress((unsigned char *)json_param.data(), &uLJsonComprSize, (unsigned char *)import_param.data() + stParaHead.ParaStoreSize, stParaHead.JsonParaStoreSize))
		{
			DEBUG("Uncompress error ...");
			return -1;
		}
	}
	else
	{
		struct_param.resize(sizeof(RsIpcParamOld_t));
		rs_memcpy_s(struct_param.data(), sizeof(RsIpcParamOld_t), pImportParam, sizeof(RsIpcParamOld_t));
	}
	RsIpcParamOld_t *pstParam = (RsIpcParamOld_t *)struct_param.data();
	if(stKeyParam.SensorType != pstParam->KeyParam.SensorType || stKeyParam.IECustom != pstParam->KeyParam.IECustom)
	{
		DEBUG("stKeyParam.sensor[%d]IE[%d] import.sensor[%d] IE[%d] ", 
			stKeyParam.SensorType, pstParam->KeyParam.SensorType, stKeyParam.IECustom, pstParam->KeyParam.IECustom);
		
		DEBUG("Sensor or Customer different ...");
		return -2;	
	}
	if(!json_param.empty())
	{
		pthread_rwlock_wrlock(&m_paraJsonLock);
		m_vcjRsIpcParam.resize(json_param.size());
		m_vcjRsIpcParam = json_param.data();
		pthread_rwlock_unlock(&m_paraJsonLock);
	}

	rs_memcpy_s(&pstParam->KeyParam, sizeof(KeyParamOld_t), &stKeyParam, sizeof(KeyParamOld_t));
	rs_memcpy_s(&pstParam->NetParamSet.General, sizeof(NetGeneralParamOld_t), &stNetgenParam, sizeof(IpcSysJsonPara::NetGeneralParam_t));

	pthread_rwlock_wrlock(&m_paraLock);
	rs_memcpy_s(m_pstRsIpcParam, sizeof(RsIpcParamOld_t), pstParam, sizeof(RsIpcParamOld_t));
	pthread_rwlock_unlock(&m_paraLock);

	return 1;
}

void rsParamManage::GetstParamter(const ParamTypeOld_E type, void* param)
{
	if(!param || type >= TYPE_MAX_OLD){
		return;
	}

	pthread_rwlock_rdlock(&m_paraLock);
	if(type <= TYPE_MULIT_ROW_OSD_OLD)
	{	
		rs_memcpy_s(param, m_pstRsIpcParam->Parameter[type][1], (RS_S8*)m_pstRsIpcParam + m_pstRsIpcParam->Parameter[type][0], m_pstRsIpcParam->Parameter[type][1]);
	}
	else
	{
		rs_memcpy_s(param, m_pstRsIpcParam->ParameterEx[type][1], (RS_S8*)m_pstRsIpcParam + m_pstRsIpcParam->ParameterEx[type][0], m_pstRsIpcParam->ParameterEx[type][1]);
	}
	pthread_rwlock_unlock(&m_paraLock);
}

void rsParamManage::SetstParameter(const char* CallerName,int line,const ParamTypeOld_E type, void* param, bool bSaveToFlash, void (*cb)(bool))
{
	if(!param || type >= TYPE_MAX_OLD){
		return;
	}
	
	pthread_rwlock_wrlock(&m_paraLock);
	CheckStParam(type, param, RS_TRUE); 
	if(type <= TYPE_MULIT_ROW_OSD_OLD)
	{
		rs_memcpy_s((RS_S8*)m_pstRsIpcParam + m_pstRsIpcParam->Parameter[type][0], m_pstRsIpcParam->Parameter[type][1], param, m_pstRsIpcParam->Parameter[type][1]);
	}
	else
	{
		rs_memcpy_s((RS_S8*)m_pstRsIpcParam + m_pstRsIpcParam->ParameterEx[type][0], m_pstRsIpcParam->ParameterEx[type][1], param, m_pstRsIpcParam->ParameterEx[type][1]);
	}
	pthread_rwlock_unlock(&m_paraLock);
	if(bSaveToFlash == true)
	{
		rsParamManage::Instance()->writeToFlash(CallerName, line, FLASH_PARAM_ALL, m_pstRsIpcParam, sizeof(RsIpcParamOld_t), cb);
	}
}

RS_S8 rsParamManage::CheckStParam(const ParamTypeOld_E type, RS_VOID* pParam, RS_BOOL bModify)
{
	return CheckStParameter(type, pParam, bModify,m_pstRsIpcParam);
}

void rsParamManage::DefaultstParam(const ParamTypeOld_E type, RsIpcParamOld_t* pParam, RS_BOOL bDefaultKeyParam)
{
	RsIpcParamOld_t* pstParam = pParam;
	if(pstParam == NULL)
	{
		pstParam = m_pstRsIpcParam;
	}
	pthread_rwlock_wrlock(&m_paraLock);
	DefaultStParameter(type, pstParam, bDefaultKeyParam);
	#if 0//def _SUPPORT_CUSTOM_CONFIG_
	CustomConfig::Instance()->modifyDefaultParam((const RS_U32)type,(void *)pstParam);
	#endif
	pthread_rwlock_unlock(&m_paraLock);
}


