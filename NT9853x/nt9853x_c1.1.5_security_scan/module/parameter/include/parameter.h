/********************************************************
  File name: parameter.h
  Author:wz gx
  Date: 2014/11/28
  Description:      
********************************************************/
#ifndef __PARAMETER_H__
#define __PARAMETER_H__
#include <hl/json.h>
#include "producttype.h"
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvifIpcLib.h"
#endif
#include "sgmap.h"
#include "sgvector.h"
//#include "rs_securec.h"
#include "rsstparameter.h"
#include "rsdefaultparams.h"
#include "rsparammanage.h"
#include "json_param_manage.h"

#define SET_PARAME(obj, type, param, bsave) obj->SetParameter(__func__, __LINE__, type, param, bsave)
#define SET_PARAME_CB(obj, type, param, bsave, cb) obj->SetParameter(__func__, __LINE__, type, param, bsave, cb)
#define SAVE_PARAME(obj, type, param, cb) obj->SaveParameter(__func__, __LINE__, type, param, cb)
#define WRITE_TO_FLASH(obj, type, param, size, cb) obj->writeToFlash(__func__, __LINE__, type, param, size, cb)

#define PARAM_JSON_MAGIC    "Parajson"

 
typedef FuncsFromProductType_t FuncSwitch_t;

class IpcParameter
{
private:
    struct readonly_param_handle
    {
        readonly_param_handle() : m_isValid(false)
        {
            rs_memset_s(&m_stParam, sizeof(ReadOnlyparam_t), 0, sizeof(ReadOnlyparam_t));
        }

        RS_BOOL ReadBackupParam(ReadOnlyparam_t *pstParam);

    private:
        bool m_isValid;
		modCommon::Mutex m_mxLock;
        ReadOnlyparam_t m_stParam;
    };

public:
	static IpcParameter* Instance() { static IpcParameter s_obj; return &s_obj; }
	RS_S32 CompatibleJsParam(void *pParam);

    /* public functions */
	RS_BOOL InitSysParam(bool isNeedReadFromFlash);

	const FuncSwitch_t* getFuncSwitch() { return m_pstFuncSwitch; }
	struct readonly_param_handle* readonly_param() { return m_pstReadOnlyParamConfig; }

	RS_VOID InitJsonParamrToStructParam(JsonParamTypeOld_E eType);

	RS_VOID GetParameter(const ParamTypeOld_E type, RS_VOID* param);
    RS_VOID GetParameter(const JsonParamTypeOld_E type, hl::json::document &param_without_key);
    RS_VOID GetParameter(const JsonParamTypeOld_E type, boost::shared_ptr<hl::json::document> &param_with_key);
    RS_VOID GetParameter(boost::shared_ptr<hl::json::document> &all_param);
    RS_VOID GetJsonParamrToStructParam(const JsonParamTypeOld_E type, RS_VOID* StructParam);
	 
    template <typename T>
	const T* GetJsonParamrToStructParam(const JsonParamTypeOld_E type)
	{
		T* stParamPtr = NULL;
		
		switch(type)
		{
		#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_AX620__)
			case JPT_CROWDAREA_OLD:
				stParamPtr = (T*)m_pstCDParam;
				break;
			case JPT_CROWDQUE_OLD:
				stParamPtr = (T*)m_pstQDParam;
				break;
			case JPT_LPD_OLD:
				stParamPtr = (T*)m_pstLPDParam;
				break;
		#endif
		#ifdef _SUPPORT_AUDIODETECTION_
			case JPT_RSD_OLD:
				stParamPtr = (T*)m_pstRSDParam;
				break;
		#endif
			case JPT_USERLOGININFO_OLD:
				stParamPtr = (T*)m_pstUserInfo;
				break;
		#if defined(_SUPPORT_INT_V3_)
			case JPT_AIFUNC_SCHEDULE_OLD:
				stParamPtr = (T*)m_pstAIFuncSchedParam;
				break;
		#endif
			case JPT_PUSHMSGPARAM_OLD:
				stParamPtr = (T*)m_pstPushMsgParam;
				break;
			case JPT_PTZ_OLD:
				stParamPtr = (T*)m_pstDomeParam;
				break;
            case JPT_EXTENDEDPARAM_OLD:
				stParamPtr = (T*)m_pstExtendedParam;
				break;
			case JPT_DETERRENCEPARAM_OLD:
				stParamPtr = (T*)m_pstDeterrenceParam;
				break;
		#ifdef _SUPPORT_NETWORK_IEEE8021X_
			case JPT_IEEE8021X_OLD:
				stParamPtr = (T*)m_pstNEWIEEE8021XParam;
				break;
		#endif
			default:
				break;
		}
		
		const T* ptr = reinterpret_cast<const T*>(stParamPtr);
		return ptr;
	}

	 
	template <typename T>
	const T* GetStructPtr(const ParamTypeOld_E type)
	{
		return rsParamManage::Instance()->GetStructPtr<const T>(type);
	}

	 
	RS_VOID SetParameter(const char* CallerName,int line,const ParamTypeOld_E type, RS_VOID* param, RS_BOOL bSaveToFlash = RS_FALSE, void (*cb)(bool) = NULL);
	RS_VOID SetParameter(const char *CallerName,int line,const JsonParamTypeOld_E type, hl::json::document &param_without_key, RS_BOOL bSaveToFlash = RS_FALSE, void (*cb)(bool) = NULL);
	RS_VOID SetParameter(const char *CallerName,int line,const JsonParamTypeOld_E type, boost::shared_ptr<hl::json::document> param_with_key, RS_BOOL bSaveToFlash = RS_FALSE, void (*cb)(bool) = NULL);
	RS_VOID SetParameter(const char *CallerName,int line,boost::shared_ptr<hl::json::document> all_param, RS_BOOL bSaveToFlash = RS_FALSE, void (*cb)(bool) = NULL);

	RS_BOOL ExchangeIRCutSchedule(TimeSet_t &StartTime, TimeSet_t &EndTime);
    RS_VOID GetScheduleParameter(const JsonScheduleTypeOld type, RS_U8 param[8][48]);
    RS_VOID GetScheduleParameter(const JsonScheduleTypeOld type, SGMap<std::string, SGVector<unsigned int> > &param);
    RS_VOID GetScheduleParameter(const JsonScheduleTypeOld type, hl::json::document &param);

	RS_VOID SetMapSchedule(const JsonScheduleTypeOld type, RS_U8 param[8][48]);
	RS_VOID SetMapSchedule(const JsonScheduleTypeOld type, SGMap<std::string, SGVector<unsigned int>> param);
    RS_VOID SetScheduleParameter(const JsonScheduleTypeOld type, RS_U8 param[8][48], RS_BOOL bSaveToFlash = RS_FALSE, void (*cb)(bool) = NULL);
    RS_VOID SetScheduleParameter(const JsonScheduleTypeOld type, SGMap<std::string, SGVector<unsigned int> > param, RS_BOOL bSaveToFlash = RS_FALSE, void (*cb)(bool) = NULL);
    RS_VOID SetScheduleParameter(const JsonScheduleTypeOld type, hl::json::document &param, RS_BOOL bSaveToFlash = RS_FALSE, void (*cb)(bool) = NULL);
	
	 
	RS_BOOL DealWithJsonScheduleParam(boost::shared_ptr<hl::json::document> &jsParam);

	 
	RS_VOID DefaultParameter(const ParamTypeOld_E type, RsIpcParamOld_t* pParam = NULL);
	RS_VOID DefaultParameter(const JsonParamTypeOld_E type, boost::shared_ptr<SGVector<int>> DefaultScheduleList = NULL, RS_BOOL bSyncMapSchedule = RS_TRUE);

	 
	RS_BOOL SaveParameter(const char *CallerName,int line,const SaveParamType_E saveParamType = SAVE_PARAM_ALL, RsIpcParamOld_t* pParam = NULL, void (*cb)(bool) = NULL);

    RS_VOID convertToJson(hl::json::document &js, std::string &ss);
    std::string convertToString(hl::json::Value &js);
    RS_ULONG GetParamBlockSize(HandleFlashType_E dataType = FLASH_PARAM_ALL);

    std::string GetJsonParamTypeValue(const JsonParamTypeOld_E type);
    RS_U32 GetTimeScheduleVaule(JsonScheduleTypeOld enScheduleType);
    SGVector<unsigned int> GetSupportScheduleType();
	SGVector<unsigned int> GetSupportJsonParamType();

	 
	RS_S32 VerifyAllParam(RsIpcParamOld_t* pParam);
	RS_U32 chkSupportsch(unsigned int type);	
private:
	 
	RS_VOID InitParamIndex(RsIpcParamOld_t* pParam);
	 
	RS_S8 CheckParameter(const ParamTypeOld_E type, RS_VOID* pParam, RS_BOOL bModify);
	RS_S8 CheckParameter(const JsonParamTypeOld_E type, hl::json::Value &param, RS_BOOL bModify);

	 
	RS_S32 ParameterUpdate();
	 
	RS_S32 AdaptParam(const RS_U32 magic, const RS_U32 NewSize, RS_VOID* pParam);

	RS_VOID ConfigSupportJsonParamType();
	RS_VOID ConfigSupportScheduleType();
    RS_VOID SyncMapScheduleForDefault();
    RS_VOID SyncMapScheduleForCheck(RS_S32 enType = JST_MAX_OLD);
    RS_U32 processScheduleCheck(unsigned int type);
    RS_VOID UpdateSchedule(const JsonScheduleTypeOld type, hl::json::document &docScheduleValue);

    IpcParameter();
    ~IpcParameter();

private:
    struct readonly_param_handle*   m_pstReadOnlyParamConfig;
	FuncSwitch_t*                   m_pstFuncSwitch;        
	RsIpcDeviceParamOld_t*             m_pstSyncDecryptKeyInfo;
	RsIpcParamOld_t*                   m_pstRsIpcParam;     
    SGVector<char>                  m_vcjRsIpcParam;     
	SGVector<unsigned int> m_vJsonParamType;	
    hl::json::document m_docCurScheduleValue;		
	
    SGMap<unsigned int, SGMap<unsigned int, SGVector<unsigned int>>> m_mapCheckSchedule;	
	SGMap<unsigned int, std::string> m_mapDefaultSchedule;	
	SGVector<unsigned int> m_vScheduleType;	

#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC379G__)
	CDQDParamOld_t *m_pstCDParam;	
	CDQDParamOld_t *m_pstQDParam;	
	LPDParamOld_t *m_pstLPDParam;	
#endif

#ifdef _SUPPORT_AUDIODETECTION_
	RSDParamOld_t *m_pstRSDParam;
#endif

	UserInfoOld_t *m_pstUserInfo;
#if defined(_SUPPORT_INT_V3_)
	AIFuncSchedParamOld_t *m_pstAIFuncSchedParam;
#endif
	PushMsgParamOld_t 		*m_pstPushMsgParam;
	DomeParamOld_t			*m_pstDomeParam;
    ExtendedParamOld_t 	*m_pstExtendedParam;
	DeterrenceParamOld_t 	*m_pstDeterrenceParam;
	NEW_IEEE8021XParamOld_t *m_pstNEWIEEE8021XParam;
	
    RS_S32                    m_flashFd;
	pthread_mutex_t           m_paraFlashLock;
	pthread_rwlock_t          m_paraLock;
	pthread_rwlock_t          m_paraJsonLock;
	pthread_rwlock_t          m_curScheduleLock;
	RS_BOOL					  m_bDefaultKeyParam;
};
#endif

