#ifndef _RS_PARAM_MANAGE_H_
#define _RS_PARAM_MANAGE_H_
#include "commonfunc.h"
#include <vector>
#include "sgvector.h"
#include "producttype.h"
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvifIpcLib.h"
#endif
#include <mutex>
#include "rsstparameter.h"

 
//typedef FuncsFromProductType_t FuncSwitch_t;

class rsParamManage{
private:
	void SyncOldVerParam();
	void SyncKeyParam(RsIpcParamOld_t* pParam);
	bool CompressParam(HandleFlashType_E type, const void *pstParam, int stSize, std::string jsParam, SGVector<char> &allParam); 
	void InitParamIndex(void* pvParam);
	int AdaptParam(const RS_U32 magic, const RS_U32 Size, RS_VOID* pParam);
	bool CompatibleOldVerStParam(ParamTypeOld_E type, SGVector<char> &stParam);
	void ConfigSupportScheduleType();
private:
	RsIpcParamOld_t* m_pstRsIpcParam;	 
	std::string m_vcjRsIpcParam{};
	SGVector<char> m_vcSyncDecryptKeyInfo{};
	RsCipherParamOld_t m_stCipherParam;
	std::mutex m_paraFlashLock;
	std::vector<unsigned int> m_vScheduleType; 
	pthread_rwlock_t m_paraLock;
	pthread_rwlock_t m_paraJsonLock;
public:
	rsParamManage();
	~rsParamManage();
	static rsParamManage *Instance(){ static rsParamManage obj; return &obj; };
	void InitManageSys();
	int ParameterUpdate();
	bool writeToFlash(const char *CallerName ,int line,HandleFlashType_E type, const void *pvBuff, int size, void (*cb)(bool) = NULL);
	bool readFromFlash(HandleFlashType_E readType, void *pvBuff, int size);
	int StorageImportParam(char* pImportParam, bool cipFlag);
#if 0
	void GetScheduleParams(const JsonScheduleType type, RS_U8 param[8][48]){
		boost::shared_ptr<IpcSysJsonPara::SchedTypeData> schedData = boost::make_shared<IpcSysJsonPara::SchedTypeData>(type);
		IpcSysJsonPara::IpcJsonParamData::Instanc()->GetSchedParam(type, schedData);
		for(int i = 0; i < schedData->_weeks.size(); i++)
		{
			for(int j = 0; j < 48; j++)
				param[i][j] = schedData->_weeks[i]._time[j];
		}
	}
#endif

	void GetstParamter(const ParamTypeOld_E type, void* param);
	void SetstParameter(const char *name,int line,const ParamTypeOld_E type, void* param, bool bSaveToFlash, void (*cb)(bool));
	RS_S8 CheckStParam(const ParamTypeOld_E type, RS_VOID* pParam, RS_BOOL bModify);
	void DefaultstParam(const ParamTypeOld_E type, RsIpcParamOld_t* pParam, RS_BOOL bDefaultKeyParam = RS_FALSE);
	
	 
	template <typename T>
	T* GetStructPtr(const ParamTypeOld_E type)
	{
		RS_S8* structPtr = NULL;
		if(type <= TYPE_MULIT_ROW_OSD_OLD)
		{
			structPtr = (RS_S8*)m_pstRsIpcParam + m_pstRsIpcParam->Parameter[type][0];
		}
		else
		{
			structPtr = (RS_S8*)m_pstRsIpcParam + m_pstRsIpcParam->ParameterEx[type][0];
		}
		//DEBUG("ParamTypeOld_E type = %d\n", type);
		T* ptr = reinterpret_cast<T*>(structPtr);
		return ptr;
	}

	void GetJsParamter(std::string &srjRsIpcParam){
		srjRsIpcParam = m_vcjRsIpcParam;
	}
	void SetJsParamter(std::string srjRsIpcParam){
		if(srjRsIpcParam.size() > 0){
			m_vcjRsIpcParam = srjRsIpcParam;
		}
	}
	
#if 0
	template<class T>
	void GetJsParamter(const JsonParamTypeOld_E type, boost::shared_ptr<T>& param){	
		if(!param || type >= JPT_MAX){
			return;
		}
		IpcSysJsonPara::IpcJsonParamData::Instanc()->GetParamter(type, param);
	}
	
	template<class T>
	void SetJsParameter(const JsonParamTypeOld_E type, boost::shared_ptr<T>& param, bool bSaveToFlash = false, void (*cb)(bool) = NULL)
	{
		if(!param || type >= JPT_MAX)
		{
			return;
		}
		if(IpcSysJsonPara::IpcJsonParamData::Instanc()->SetParamer(type, param) && bSaveToFlash == true)
		{
			writeToFlash(FLASH_PARAM_ALL, m_pstRsIpcParam, sizeof(RsIpcParam_t), cb);
		}
		return;
	}
#endif
	static bool SyncWriteParam(bool main_block, const void *buf, size_t size);
	static bool SyncReadParam(bool main_block, void *buf, size_t size);
	static bool SyncDecryptParam(void *buf, size_t size);
	static bool SyncEncryptParam(void *buf, size_t size);
	static size_t SyncGetStorageBlockSize();
};

#endif
