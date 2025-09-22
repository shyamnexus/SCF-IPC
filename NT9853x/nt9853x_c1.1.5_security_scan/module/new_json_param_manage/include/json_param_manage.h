#ifndef __JSON_PARAM_MANAGE_H__
#define __JSON_PARAM_MANAGE_H__

#include "json_param.h"
#include "rs_securec.h"
#include <mutex>
#include "commonthread.h"
#include "json_param_class.h"
#include "productonly_struct.h"

#define GetStructPtrM(PointName, StructType, StructIdx) \
            std::shared_ptr<StructType> spt_##PointName = IpcSysJsonPara::IpcJParmManage::Instance().GetStructPtr_01<StructType>(StructIdx); \
            PointName = spt_##PointName.get()

#define GetStructPtrArrayM(PointName, StructType, StructIdx, PreNums) \
            std::shared_ptr<StructType> spt_##PointName = IpcSysJsonPara::IpcJParmManage::Instance().GetStructPtr_01<StructType>(StructIdx); \
            PointName = (StructType (*)[PreNums])spt_##PointName.get()

#define SAVE_JSON_PARAME(obj, type, cb) obj.SaveParameter(__func__, __LINE__, type, cb)
#define WRITE_JSON_TO_FLASH(obj, type, cb) obj.writeToFlash(__func__, __LINE__, type, cb)

#define pIpcJParmManage() IpcSysJsonPara::IpcJParmManage::Instance()



#define GetStrParam(obj, type, param) obj.GetParameter(type, param); 

#define GetStructParam(obj, type, param) \
            if(obj.getParamstructSize(type) && sizeof(param) != obj.getParamstructSize(type)) \
            { \
                CDEBUG(DBG_COLOR_RED, "Param size should be [%d], but now is [%d]", obj.getParamstructSize(type), sizeof(param)); \
                assert(0); \
            } \
            else \
            { \
                obj.GetParameter(type, &param); \
            }


#define GetStructDefParam(obj, type, param) \
            if(obj.getParamstructSize(type) && sizeof(param) != obj.getParamstructSize(type)) \
            { \
                CDEBUG(DBG_COLOR_RED, "Param size should be [%d], but now is [%d]", obj.getParamstructSize(type), sizeof(param)); \
                assert(0); \
            } \
            else \
            { \
                obj.GetParameter(type, &param, 0); \
            }
			
#define SET_STR_PARAME(obj, type, param, bsave) obj.SetParameter(__func__, __LINE__, type, param, bsave);

#define SET_JSON_PARAME(obj, type, param, bsave) \
            if(obj.getParamstructSize(type) && sizeof(param) != obj.getParamstructSize(type)) \
            { \
                CDEBUG(DBG_COLOR_RED, "Param size should be [%d], but now is [%d]", obj.getParamstructSize(type), sizeof(param)); \
                assert(0); \
            } \
            else \
            { \
                obj.SetParameter(__func__, __LINE__, type, &param, bsave); \
            }

#define SET_JSON_PARAME_CB(obj, type, param, bsave, cb) \
            if(obj.getParamstructSize(type) && sizeof(param) != obj.getParamstructSize(type)) \
            { \
                CDEBUG(DBG_COLOR_RED, "Param size should be [%d], but now is [%d]", obj.getParamstructSize(type), sizeof(param)); \
                assert(0); \
            } \
            else \
            { \
                obj.SetParameter(__func__, __LINE__, type, &param, bsave, cb); \
            }

#define SET_JSON_CHNPARAME(obj, type, param, chnbit, bsave) \
            if(obj.getParamstructSize(type) && sizeof(param) != obj.getParamstructSize(type)) \
            { \
                CDEBUG(DBG_COLOR_RED, "Param size should be [%d], but now is [%d]", obj.getParamstructSize(type), sizeof(param)); \
                assert(0); \
            } \
            else \
            { \
                obj.SetChnParameter(__func__, __LINE__, type, &param, chnbit, bsave); \
            }

namespace IpcSysJsonPara
{
	typedef struct _rscipher_param_
	{
	    RS_U8 GcmTag[16];
	    RS_U8 GcmSalt[16];
	}RsCipherParam_t;

	typedef struct _rscompressinfo_param_
	{
		unsigned long comprSize;
		unsigned long uncomprSize;
	}Compress_info_t;

	typedef struct _json_block_head_
	{
		unsigned int jsonMagic; 		
		unsigned int jsonBlocks;			
		unsigned int preBlkDescSize;		
		unsigned char reserve[500]; 	
	}JsonBlockHead_t;
	COMPILEVERIFY(sizeof(JsonBlockHead_t));
	
	typedef struct _json_block_desc_info_
	{
		unsigned int jBlkMagic; 	
		unsigned int jParmAreaID;	
		unsigned int comprSize; 	
		unsigned int uncomprSize;	
		unsigned char reserve[48];	
	}JsonBlockDescInfo_t;
	COMPILEVERIFY(sizeof(JsonBlockDescInfo_t));
	
	class IpcJParmManage
	{
		typedef std::map<unsigned int, JsonParamArea *> IpcJParmAreaMap;
		typedef std::map<unsigned int, JsonScheduleParamArea *> IpcJScheduleParmAreaMap;
		typedef std::map<std::string, int> TypeDataStrMap;
		typedef std::map<int, std::string> TypeDataIntMap;
		
	private:
		struct readonly_param_handle
	    {
	        readonly_param_handle() : m_isValid(false)
	        {
	            rs_memset_s(&m_stParam, sizeof(ReadOnlyparam_t), 0, sizeof(ReadOnlyparam_t));
	        }

	        RS_BOOL ReadBackupParam(ReadOnlyparam_t *pstParam);
	        RS_BOOL WriteBackupParam(ReadOnlyparam_t *pstParam);
	        RS_BOOL CheckReadOnlyPara(ReadOnlyparam_t *pstParam);

	    private:
	        bool m_isValid;
			modCommon::Mutex m_mxLock;
	        ReadOnlyparam_t m_stParam;
	    };
	
		public:
			static IpcJParmManage& Instance();
			IpcJParmManage();
			~IpcJParmManage();

			bool LoadJsonAreaParm(int jsonParmAreaId, const std::string& jsonParm);
			bool GenerateJsonAreaParm(int jsonParmAreaId, std::string& jsonParm);
			bool ChkAreaPNameExsit(const std::string& areaName);
			bool GetParmStructName(unsigned int tyIdx, std::string& structName);
			std::string GetParmStructName(unsigned int tyIdx);
			bool GetParmStructIndex(const std::string& structName, unsigned int& tyIdx);
			void AddNeedDefaultParamType(int type);
			
			/* schedule */
			bool GetSchParmStructName(unsigned int tyIdx, std::string& structName);
			std::string GetSchParmStructName(unsigned int tyIdx);
			bool GetSchParmStructIndex(const std::string& structName, unsigned int& tyIdx);
			bool ChkSupportSchType(unsigned int jsAreaParamType, unsigned int schedType);
			bool _getJSchAreaParmSet(int areaId, IpcJsonParamSet& paramSet);

			bool writeToFlash(const char *CallerName, int line, HandleFlashType_E type, void (*cb)(bool) = NULL);
			bool readFromFlash(HandleFlashType_E readType, const RsIpcDeviceParam_t *pstIpcParam);
			bool GenerateHeadandComprAreaParams(SGVector<char> &allParam, Compress_info_t* info = NULL);

			static bool New_SyncWriteParam(bool main_block, const void *buf, size_t size, RS_VOID *pgcm, bool cp_key = true);
			static bool New_SyncReadParam(bool main_block, void *buf, size_t size, RS_VOID *pgcm = NULL, bool cp_key = true);
			static bool New_SyncDecryptParam(void *buf, size_t size);
			static bool New_SyncEncryptParam(void *buf, size_t size);
			void New_SyncOldVerParam();
			int SyncHandleParam(int param_type);
			static size_t New_SyncGetStorageBlockSize();
			RS_ULONG GetParamBlockSize(HandleFlashType_E dataType = FLASH_PARAM_ALL);
			void SyncKeyParam(RsIpcDeviceParam_t* pParam);
			
			void GetParameterWithoutLock(unsigned int jtype, void *param, int opertype = 1);
			void SetParameterWithoutLock(unsigned int jtype, void *param, unsigned char indexbit = 0);

			void _getParameterfromBakeup(unsigned int jtype, void *param, int opertype);
			void _setParametertoBakeup(unsigned int jtype, void *param, unsigned char indexbit = 0);
			void GetParameterfromBakeup(unsigned int jtype, void *param, int opertype = 1);
			void SetParametertoBakeup(unsigned int jtype, void *param);
			void DefaultParameteratBakeup(unsigned int jtype);
			bool GenerateHeadandComprAreaParamsbyBackup(SGVector<char> &allParam, Compress_info_t* info = NULL);
			bool writeBackeparamToFlash(HandleFlashType_E writeType, void (*cb)(bool));
		 
		public:
			void InitSysParam();
			const FuncSwitch_t* getFuncSwitch() { return m_pstFuncSwitch; }
			struct readonly_param_handle* readonly_param() { return m_pstReadOnlyParamConfig; }
			RS_BOOL LoadConfigFile();

			bool chkParamTypeIsSupport(unsigned int jType);
			void GetParameter(unsigned int jtype, void *param, int opertype = 1);
			void SetParameter(const char* CallerName, int line, unsigned int jtype, void *param, bool bSaveToFlash = false , void (*cb)(bool) = NULL);
			void SetChnParameter(const char* CallerName, int line, unsigned int jtype, void *param, unsigned char indexbit, bool bSaveToFlash = false, void (*cb)(bool) = NULL);
			void SaveParameter(const char *CallerName, int line, const SaveParamType_E saveParamType = SAVE_PARAM_ALL, void (*cb)(bool) = NULL);
			void DefaultParameter(unsigned int jtype);
			void DefaultParameter(unsigned int jtype, unsigned char chn);
			void DefaultAllParam(bool ignoreVoiceAlarm = false);
			void ValidateAllParam();
			void LoadAllDefaultParam(bool ignoreVoiceAlarm = false);
			unsigned int getParamstructSize(unsigned int jtype);

			bool GetScheduleParameter(unsigned int jschtype, std::vector<schedule_group_data>& param, unsigned char chn, int opertype = 1);
			bool SetScheduleParameter(unsigned int jschtype, std::vector<schedule_group_data>& param, unsigned char chn , bool bSaveToFlash = false);
			bool GetScheduleParameter(unsigned int grpid, unsigned int jschtype, std::vector<schedule_group_data>& param, unsigned char chn);
			bool SetScheduleParameter(unsigned int grpid, unsigned int jschtype, std::vector<schedule_group_data>& param, unsigned char chn , bool bSaveToFlash = false);
			bool GetScheduleParameter(unsigned int jschtype, RS_U8 param[8][48], unsigned char chn);
			bool SetScheduleParameter(unsigned int jschtype, RS_U8 param[8][48], unsigned char chn, bool bSaveToFlash = false);
			bool checkDbSchtype(unsigned int jschtype);
			bool chkSchTypeIsSupport(unsigned int schDataType);
			bool GetScheduleParameter(unsigned int grpid, unsigned int jschtype, RS_U8 param[8][48], unsigned char chn);
			bool SetScheduleParameter(unsigned int grpid, unsigned int jschtype, RS_U8 param[8][48], unsigned char chn, bool bSaveToFlash = false);
			void GetScheduleType(unsigned int &jschtype);
			
			void GetDefaultScheduleVec(DefaultScheduleType type, std::vector<unsigned int> &DefaultScheduleVec);
			bool DefaultScheduleParameter(std::vector<unsigned int> DefaultScheduleVec, unsigned char chn);
			bool CheckScheduleParameter(unsigned int jschtype, unsigned int weekIndex, unsigned int halfHourIndex, unsigned char chn);
			bool CheckScheduleParameter(unsigned int grpid, unsigned int jschtype, unsigned int weekIndex, unsigned int halfHourIndex, unsigned char chn);
			unsigned int GetTimeScheduleVaule(unsigned int enScheduleType, unsigned char chn);
			unsigned int GetTimeScheduleVaule(qint64 grpid, unsigned int enScheduleType, unsigned char chn);
			unsigned int ModifySqlSchedule(qint64 grpid, bool add_grp, bool rm_grp, unsigned char chn);

			void New_InitManageSys();
			void jsonDefaultVoiceAlarm();
			 
			bool DecompressParamadLoad(const SGVector<char> &JsParam); 			
			RS_S32 ExportParameter(RS_S8* pExportParam, bool cipflag, char* pwd = NULL, RS_S32 pwdlen = 0);	
			RS_S32 ImportParameter(RS_S8* pImportParam, bool cipflag, char* key = NULL, RS_S32 keylen = 0);		
			RS_VOID McuExportParamData(const char* data);					

			void Setvalue2Writeagain(bool val) { m_bWriteagain = val;};
			bool Getvalue4Writeagain(void){return m_bWriteagain;};

			template <typename T>
			std::shared_ptr<T> GetStructPtr_01(unsigned int jtype)
			{
				std::shared_ptr<T> tval;
				const T* temp = NULL;

				pthread_rwlock_rdlock(&m_paraLock);
				do
				{
					if(jtype == TYPE_KEY)
					{
						void* structPtr = (void *)&IpcJParmManage::Instance().m_pIpcDeviceParam->KeyParam;
						temp = reinterpret_cast<T*>(structPtr);
						
						std::shared_ptr<T> sp = std::make_shared<T>();
						rs_memcpy_s(sp.get(), sizeof(T), temp, sizeof(T));
						tval = sp;					
						break;
					}

					unsigned int areaId;
					bool getAreaEnum = IpcJParmManage::_getJAreaParamEnum(jtype, areaId);
					if(!getAreaEnum)
					{
						break;
					}

					JsonParamArea *pjsonArea = NULL;
					auto it_area = IpcJParmManage::_parmAreaMap.find(areaId);
					if(it_area!=IpcJParmManage::_parmAreaMap.end())
					{
						void *pt = NULL;
						bool tIsArray = false;
						pjsonArea = it_area->second;
						if(NULL == pjsonArea)
						{
							break;
						}

						pt = pjsonArea->GetBaseParamStructPtr_01(jtype, tIsArray);
						if(tIsArray)
						{
							std::shared_ptr<T> sp((T*)pt, [](T* p){delete []p;});
							tval = sp;
						}
						else
						{
							T* ptr = reinterpret_cast<T*>(pt);
							
							std::shared_ptr<T> sp = std::make_shared<T>();
							rs_memcpy_s(sp.get(), sizeof(T), pt, sizeof(T));
							tval = sp;
						}
					}					
				}while(0);
				pthread_rwlock_unlock(&m_paraLock);
				
				return tval;
			}
			
			template <typename T>
			const T* GetStructPtr(unsigned int jtype)
			{
				const T* temp = NULL;
				if(jtype == TYPE_KEY)
				{
					void* structPtr = (void *)&IpcJParmManage::Instance().m_pIpcDeviceParam->KeyParam;
					temp = reinterpret_cast<T*>(structPtr);
					return temp;
				}
			
				unsigned int areaId;
				bool getAreaEnum = IpcJParmManage::_getJAreaParamEnum(jtype, areaId);
				if(!getAreaEnum)
				{
					return NULL;
				}
				
				JsonParamArea *pjsonArea = NULL;
				auto it_area = IpcJParmManage::_parmAreaMap.find(areaId);
				if(it_area!=IpcJParmManage::_parmAreaMap.end())
				{
					pjsonArea = it_area->second;
					if(pjsonArea != NULL)
					{
						temp = pjsonArea->GetBaseParamStructPtr<const T>(jtype);
					}
				}
				return temp;
			}
			
		private:
			bool _configSupportParamType();
			bool _initParmAreaKeyData(void);
			bool _initJAreaDataMapSet(void);
			bool _initParmStructKeyData(void);

			bool _getParmAreaKeyName(int areaId, std::string& keyName);
			bool _getJAreaParmSet(int areaId, IpcJsonParamSet& paramSet);		
			bool _getJAreaParamEnum(unsigned int paramType , unsigned int & areaId);
			bool _addJsonArea2Map(int areaId, JsonParamArea *pParmArea);

			void coverNetworkGeneral();
			void coverP2Pinfo();
			void coverNasInfo();
			void coverConsumerInfo();
			void coverSirenInfo();
			bool _addJsonArea2backImportmap(int areaId);
			bool _addSchJsonArea2backImportMap(int areaId);
			void _storeParamsInBackup();
			
			/* schedule */
			bool _configSupportScheduleType();
			bool _initDbSchSet();
			bool _initJSchAreaDataMapSet(void);
			bool _initSchParmStructKeyData();
			bool _getJSchAreaParamEnum(unsigned int paramType , unsigned int & areaId);
			bool _addSchJsonArea2Map(int areaId, JsonScheduleParamArea *pSchParmArea);
			unsigned int _processScheduleCheck(unsigned int type, unsigned char chn = 0);
			unsigned int _processSqlScheduleCheck(unsigned int grpid, unsigned int type, unsigned char chn = 0);
			/* schedule */
			
			IpcJParmAreaMap _parmAreaMap;
			TypeDataStrMap _parmAreaKeyMap;
			JAreaDataMapSet _jAreaMapSet;
			TypeDataStrMap _parmStrucKeyStrMap;
			TypeDataIntMap _parmStrucKeyIntMap;
			IpcJsonParamSet _jParamIpcSupportSet;
			IpcJsonParamSet _needDefaultParamSet;

			/* schedule */
			IpcJScheduleParmAreaMap _scheduleParmAreaMap;
			JAreaDataMapSet _jSchAreaMapSet;
			TypeDataStrMap _schParmStrucKeyStrMap;
			TypeDataIntMap _schParmStrucKeyIntMap;
			IpcJsonParamSet _jSchIpcSupportSet;
			IpcJsonParamSet _dbSchSet;
			/* schedule */

			/*param_import*/
			IpcJParmAreaMap _import_pmAreaMap;
			IpcJScheduleParmAreaMap _import_schedPmareaMap;
			
			bool _fg_init_areaKey;
			bool _fg_init_areaMapSet;
			bool _fg_init_structKey;
			/* schedule */
			bool _fg_init_schAreaMapSet;
			bool _fg_init_schStructKey;
			/* schedule */

			/*param import/export*/
			bool _fg_is_param_occupancy;	 
			pthread_rwlock_t m_backuparaLock;

			std::mutex m_paraFlashLock;
			pthread_rwlock_t m_paraLock;
			RsIpcDeviceParam_t*  m_pIpcDeviceParam;

			FuncSwitch_t* m_pstFuncSwitch;        
			struct readonly_param_handle*   m_pstReadOnlyParamConfig;
			SGVector<char> m_vcMcuparam;
			bool m_bMcuPmState;
			RS_ULONG m_uLMcudataSize;
			bool m_bWriteagain;	 
	};	
}

#endif
