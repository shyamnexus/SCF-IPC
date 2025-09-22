#ifndef _JSON_PARAM_CLASS_H_
#define _JSON_PARAM_CLASS_H_

#include "json_param.h"
#include <boost/function.hpp>
#include <hl/json.h>
#include "aitools.h"

namespace IpcSysJsonPara
{
	typedef std::map<int, int> SchedTypeMap;
	typedef std::map<std::string, int> SchTypeDataMap;
	typedef std::map<int, std::string> JParamTypeDataMap;
	typedef std::set<int> IpcJsonParamSet;
	typedef std::map<int, IpcJsonParamSet> JAreaDataMapSet;

	typedef boost::function<bool(SchedTypeMap&)> SetSuppertSchedTypeFun;
	typedef boost::function<bool(unsigned int)> ChkSupportSchTypeFun;


	class JsonparamBase
	{
	public:
	unsigned int _jsparamType;

	JsonparamBase(unsigned int type):_jsparamType(type) {}
	virtual ~JsonparamBase() {}

	virtual bool Parsedata2struct(hl::json::document& jsonDoc) {return true;}				 
	virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal) = 0;	 
	virtual bool SetChannelDefaultParam(void* param, RS_U8 i) {return true;}
	virtual bool SetDefaultParam(unsigned char chn) {return true;}		 
	virtual bool SetDefaultParam() {return true;}		 
	virtual bool ValidateParam() {return true;} 		 
	virtual void GetParamStructData(void *param) {return;} 
	virtual void SetParamStructData(void *param, unsigned char indexbit = 0) {return;} 
	virtual void *GetParamStructPtr() {return NULL;} 
	virtual unsigned int GetStructSize() { return 0; } 
#ifdef _SUPPORT_CUSTOM_CONFIG_
	virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff) {return true;}		 
	virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam) {return true;}			 
#endif
	virtual bool GetParamDataIsArray()	{return false;}  
	virtual void *NewParamStructPtr()	{return NULL;}	 
	virtual void GetParamStructDefaultData(void *param) {return;} 

	template <typename T_INT>
	static bool Getdata4json_int(const std::string& fName, hl::json::Value& jVal, T_INT& setdata)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsInt())
		{
			setdata = valIt->value.GetInt();
			return true;
		}

		DEBUG("Get field[%s] error!!!", fName.c_str());
		return false;
	}

	template <typename T_UINT>
	static bool Getdata4json_uint(const std::string& fName, hl::json::Value& jVal, T_UINT& setdata)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsUint())
		{
			setdata = valIt->value.GetUint();
			return true;
		}

		DEBUG("Get field[%s] error!!!", fName.c_str());
		return false;
	}

	template <typename T_INT>
	static bool Getdata4json_bool(const std::string& fName, hl::json::Value& jVal, T_INT& setdata)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsBool())
		{
			setdata = valIt->value.GetBool();
			return true;
		}

		DEBUG("Get field[%s] error!!!", fName.c_str());
		return false;
	}

	static bool Getdata4json_string(const std::string& fName,  hl::json::Value& jVal, 
		std::string& setdata);
	static bool AddFieldInt2Json(const std::string& fName, hl::json::document& jsonDoc,hl::json::Value& jsonVal, const int & dataVal);
	static bool AddFieldString2Json(const std::string& fName, hl::json::document& jsonDoc,
		hl::json::Value& jsonVal, const std::string& dataVal);
	static bool AddFieldString2Json(const std::string& fName, hl::json::document& jsonDoc, 
		const std::string& dataVal);
	static bool AddFieldULLong2Json(const std::string& fName, hl::json::document& jsonDoc,
			hl::json::Value& jsonVal, const unsigned long long & dataVal);

	static bool GetvalueData4json_TimeSet(const std::string& fName, hl::json::document& jsonDoc, 
		hl::json::Value& jVal, TimeSet_t *stTm);

	static bool Add2TimesetMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, TimeSet_t *stTm);

	static bool AddvalueData2json_DateTime(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
		DateTime_t* setdata);

	static bool GetvalueData4json_DateTime(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
		DateTime_t* setdata);

	static bool Getdata4json_roiPm(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				RoiParam_t *pRoipm, int num);
	static bool Add2roiPmMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				RoiParam_t *pRoipm, int num);
	static bool Getdata4json_Rect(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				Rect_t *pRect);
	static bool Add2rectMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				Rect_t *pRect);
	static bool Getdata4json_ptzLinkageInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					PtzLinkage_t *pLinkage);
	static bool Add2PTZLinkageMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					PtzLinkage_t *pLinkage);
	static bool Getdata4json_line(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				Line_t *pLien, int num);
	static bool Add2arrLinemember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				Line_t *pLien, int num);
	static bool Getdata4json_pointarr(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				_point_t_ *ppoint, int num);
	static bool Add2pointarrMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				_point_t_ *ppoint, int num);

	static bool GetvalueData4json_Rect(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
		Rect_t* setdata);
	static bool AddvalueData2json_Rect(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			Rect_t* setdata);

	static bool Getdata4json_double(const std::string& fName,  hl::json::Value& jVal, 
		RS_DOUBLE& setdata);
	static bool AddDouble2Json(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			RS_DOUBLE& dataVal);

	 
	template <typename T>
	static bool Getdata4json_arr(const std::string& fName, hl::json::document& jsonDoc, 
						hl::json::Value& jVal, T *ptr, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			for(RS_U32 i = 0; i < arrMember.Size(); i++)
			{
				if(valIt->value[i].IsInt())
				{
					ptr[i] = (T)arrMember[i].GetInt();
				}
				else if(valIt->value[i].IsDouble())
				{
					ptr[i] = (T)arrMember[i].GetDouble();
				}
			}
		}
		else{
			return false;
		}
		return true;
	}

	 
	template <typename T>
	static bool Getdata4json_arr2(const std::string& fName, hl::json::document& jsonDoc, 
								hl::json::Value& jVal, T (*ptr)[10], int rows, int cols)
	{
		auto valIt = jVal.FindMember(fName);
		if (valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			for (RS_U32 i = 0; i < arrMember.Size(); i++)
			{
				if (arrMember[i].IsArray())
				{
					for (RS_U32 j = 0; j < arrMember[i].Size(); j++)
					{
						if (arrMember[i][j].IsInt())
						{
							ptr[i][j] = static_cast<T>(arrMember[i][j].GetInt());
						}
						else if (arrMember[i][j].IsDouble())
						{
							ptr[i][j] = static_cast<T>(arrMember[i][j].GetDouble());
						}
					}
				}
			}
		}
		else
		{
			return false;
		}
		return true;
	}

	template <typename T>
	static bool AddArrMember(const std::string& fName, hl::json::document& jsonDoc, 
			hl::json::Value& jVal, T *ptr, int num)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value arrData(hl::json::kArrayType);
		for(int i = 0; i < num; ++i)
		{
			arrData.PushBack(ptr[i], jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, arrData, jsonDoc.GetAllocator());	
		return true;
	}
	
	template <typename T>
	static bool AddArr2Member(const std::string& fName, hl::json::document& jsonDoc, 
							hl::json::Value& jVal, T (*ptr)[10], int rows, int cols)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value arrData(hl::json::kArrayType);

		for (RS_U32 i = 0; i < rows; ++i)
		{
			hl::json::Value rowArr(hl::json::kArrayType);
			for (RS_U32 j = 0; j < cols; ++j)
			{
				rowArr.PushBack(ptr[i][j], jsonDoc.GetAllocator());
			}
			arrData.PushBack(rowArr, jsonDoc.GetAllocator());
		}

		jVal.AddMember(tNameVal, arrData, jsonDoc.GetAllocator());
		return true;
	}

	template <typename T>
	static bool Getdata4json_charstring(const std::string& fName,  hl::json::Value& jVal, 
		T* setdata, unsigned int len)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsString())
		{
			std::string tmpstr = valIt->value.GetString();
			if(len >strlen(tmpstr.c_str()))
				rs_memcpy_s(setdata, len, (T *)tmpstr.c_str(), strlen(tmpstr.c_str()));
			return true;
		}

		DEBUG("Get field[%s] error!!!", fName.c_str());
		return false;
	}

	template <typename T>
	static bool Add2stringMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			T* setdata)
	{
		if(!setdata)
		{
			printf("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		hl::json::Value tNameVal(rapidjson::GenericStringRef<char>(fName.c_str()), jsonDoc.GetAllocator());
		hl::json::Value tKeyVal(rapidjson::GenericStringRef<char>(setdata), jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, tKeyVal, jsonDoc.GetAllocator());	
		return true;
	}

	template <typename T>
	static bool Getdata4json_arrstring(const std::string& fName, hl::json::document& jsonDoc, 
							hl::json::Value& jVal, T *ptr, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{
				std::string tmpstr = arrMember[i].GetString();
				int tmpsize = tmpstr.length();
				if(tmpsize > sizeof(ptr[i]))
				{
					tmpsize = sizeof(ptr[i]) - 1;
				}
				
				rs_memcpy_s(&ptr[i], sizeof(ptr[i]),  tmpstr.c_str(), tmpsize);
				((char*)&ptr[i])[tmpsize] = '\0';
			}
		}
		return true;
	}

	template <typename T>
	static bool Add2arrStringMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			T* setdata, int num)
	{
		if(!setdata)
		{
			printf("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tarrVal(hl::json::kArrayType);
		for(int i=0; i<num; i++)
		{
			hl::json::Value Vsetdata(setdata[i], jsonDoc.GetAllocator());
			tarrVal.PushBack(Vsetdata, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());	
		return true;
	}

	template <typename T>
	static bool Add2twoDimensionalArrMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			T* setdata, int first_num, int second_num)
	{
		if(!setdata)
		{
			printf("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tarrVal(hl::json::kArrayType);
		for(int i = 0; i < first_num; i++)
		{
			hl::json::Value arrData(hl::json::kArrayType);
			for(int j = 0; j < second_num; j++)
			{
				arrData.PushBack(setdata[i][j], jsonDoc.GetAllocator());
			}
			
			tarrVal.PushBack(arrData, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());	
		return true;
	}

	template <typename T>
	static bool Getdata4json_twoDimensionalArr(const std::string& fName, hl::json::document& jsonDoc, 
							hl::json::Value& jVal, T *ptr, int first_num, int second_num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > first_num ? first_num : arrMember.Size(); 
			for(int i = 0; i < tmp_len; i++)
			{
				const hl::json::Value &secArrMember = arrMember[i];
				if(secArrMember.IsArray())
				{
					int tmp_sec_len = secArrMember.Size() > second_num ? second_num : secArrMember.Size(); 
					for(int j = 0; j < tmp_sec_len; j++)
					{
						if(secArrMember[j].IsInt())
						{
							ptr[i][j] = secArrMember[j].GetInt();
						}
						else if(secArrMember[j].IsDouble())
						{
							ptr[i][j] = secArrMember[j].GetDouble();
						}
					}
				}
			}
		}
		return true;
	}

	template <typename T>
	static bool dataTransfer_base64(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, 
				T *in, int inlen)
	{
		if(!in)
		{
			printf("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		char out[(inlen/3+3)*4];
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		base64_bits_to_64((unsigned char*)out, (unsigned char *)in, inlen);
		hl::json::Value tKeyVal(out, jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, tKeyVal, jsonDoc.GetAllocator());	
		return true;
	}

	template <typename T>
	static bool dataTransfer_debase64(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, 
				T *out)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			std::string tmp_str = valIt->value[fName].GetString();
			base64_64_to_bits((char *)tmp_str.c_str(), (char*)out);
		}
	 
		return true;
	}

	template <typename T>
	static bool dataTransfer_base64Encode(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, 
				T *ptr, int num)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		std::string ipInfo = AiTools::base64Encode(ptr, num).data();
		jVal.AddMember(tNameVal, ipInfo, jsonDoc.GetAllocator());  
		return true;
	}

	template <typename T>
	static bool dataTransfer_base64Decode(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, 
				T *out, int size)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsString())
		{
			SharedCArray buf;
			std::string str = valIt->value.GetString();
			AiTools::base64Decode(buf, str.c_str(), str.size());
			rs_memcpy_s(out, size, buf.data(), buf.size());
		}
		return true;
	}		
	};

	class SaveJParmStrBuf
	{
		public:
			SaveJParmStrBuf(const std::string jsonParm);
			SaveJParmStrBuf(const unsigned  char* c_jsonParm, unsigned int len);
			~SaveJParmStrBuf();
			unsigned int GetOrgLen() {return _org_len;}
			unsigned int GetCompLen() {return _comp_len;}
			unsigned char *GetBufPtr() {return _buf;}
			
		private:
			bool _compress(const std::string jsonParm);
			bool _compress(const unsigned char* c_jsonParm, unsigned int len);

			unsigned int _crc;
			unsigned char *_buf;
			unsigned long _org_len;
			unsigned long _comp_len;
	};

	class JsonParamArea
	{
		typedef std::map<unsigned int, JsonparamBase *> IpcJsonParmMap;
		public:
			unsigned int GetCurrentAreaId() { return _arType;}
			bool SetStringJsonParam(const std::string& strJsonPam);
			bool SetStringJsonParam(const unsigned      char* c_JsonPam, unsigned int len);
			SaveJParmStrBuf * GetSaveJParmStrBuf() { return _ptrJsonParm;}
			bool LoadJsonParm2Struct(const std::string& jsonParm); 
			bool LoadJsonParm2Struct(const  char* c_jsonParm);
			bool StrucData2StrJson(std::string areaName, std::string& strJson); 

			void GetbaseParamstring(unsigned int pmType, std::string& str);
			void GetBaseParamStructData(unsigned int pmType , void *param, int opertype = 1); 
			void SetBaseParamStructData(unsigned int pmType , void *param, unsigned char indexbit);
			void SetbaseParamstring(unsigned int pmType, std::string& str);
			unsigned int GetBaseParamStructSize(unsigned int pmType);
			
			void DefaultBaseParamStructData(unsigned int pmType);
			void DefaultBaseParamStructData(unsigned int pmType, unsigned char chn);
			void ValidateAreaParam();

			void* GetBaseParamStructPtr_01(unsigned int pmType, bool& isArray)
			{
				void* structPtr = NULL;
				
				IpcJsonParmMap::iterator it_param;
				it_param = _paramMap.find(pmType);
				if(it_param!= _paramMap.end())
				{
					isArray = it_param->second->GetParamDataIsArray();
					if(isArray)
					{
						structPtr = it_param->second->NewParamStructPtr();
					}
					else
					{
						structPtr = it_param->second->GetParamStructPtr();
					}
				}
				
				return structPtr;
			}
			
			template <typename T>
			T* GetBaseParamStructPtr(unsigned int pmType)
			{
				void* structPtr = NULL;
				IpcJsonParmMap::iterator it_param;
				it_param = _paramMap.find(pmType);
				if(it_param!= _paramMap.end())
				{
					structPtr = it_param->second->GetParamStructPtr();
				}
				T* ptr = reinterpret_cast<T*>(structPtr);
				return ptr;
			}

			JsonParamArea(JParamAreaType_E arType, const std::string& artypeName,
							const IpcJsonParamSet& paramSet);
			~JsonParamArea();
		private:

			bool _loadDefault2Struct();
			JsonparamBase* _newParams2Type(unsigned int pmType);
			bool _addJsonstruct2Map(unsigned int paramType, JsonparamBase *pjsonbase);
			bool _buildAllParams4Jdoc(hl::json::document& mainDoc);
			
			JParamAreaType_E _arType; 
			std::string _parmAreaName;
			std::string _jsonAreaKeyName;
			
			IpcJsonParmMap _paramMap; 
			IpcJsonParamSet _paramSet; 
			SaveJParmStrBuf *_ptrJsonParm;
	};

	struct JsondataString: public JsonparamBase
	{
		JsondataString(RS_U8 u8type):JsonparamBase(u8type) {}
		virtual ~JsondataString() {}

		virtual const std::string& GetJsonString() = 0;
		virtual void SetJsonString(const std::string& strVal) = 0;
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
	};

	/*********************	Schedule start *************/
	struct schedule_group_data
	{
		schedule_group_data(int enable,int weekday,int start_time, int end_time):
			_enable(enable),_weekday(weekday),_start_time(start_time),_end_time(end_time){}
		schedule_group_data():
            _enable(0),_weekday(0),_start_time(0),_end_time(0){}
		int _enable; 
		int _start_time; 
		int _end_time; 
		int _weekday;  
		bool operator==(const schedule_group_data& other) const
		{
			return ((_enable == other._enable) && (_start_time == other._start_time) && (_end_time == other._end_time) && (_weekday == other._weekday));
		}
	};

	typedef struct _schedule_template_ {
		char Name[SCHEDULE_TEMPLATE_COUNT][36];
		schedule_group_data Template[SCHEDULE_TEMPLATE_COUNT][8];
	} ScheduleTemplate_t;
	typedef struct
	{
	    unsigned char enable;                        
	    unsigned char weekday;                       
	    unsigned char reserved[6];
	    DateTime_t time_begin;                       
	    DateTime_t time_end;                         
	}SchTimeInfo_t;
	typedef struct
	{
		int startTime;
		int endTime;
	}SchTimePoint_t;

	class FuncSchedule
	{
	    typedef struct 
	    {
	        unsigned short tm_sec_start;
	        unsigned short tm_sec_end;
	    }TimeInfo;

	    typedef struct 
	    {
	        unsigned char flag;              
	        unsigned short tm_sec;           
	        std::vector<TimeInfo> vec_tm;
	    }TimeInterval;

	public:
	    void updata_funcschedule(std::vector<SchTimeInfo_t> &schetimeinfo);
	    bool get_funcschedule_value();
	    void default_funcschedule();
	    FuncSchedule() 
	    {
	        for(unsigned int x =0; x < 7; ++x)
	        {
	            m_index[x] = 1;
	        }
	        pthread_mutex_init(&m_funcschmutex, NULL);
	    }
	    ~FuncSchedule() {pthread_mutex_destroy(&m_funcschmutex);}
	    void print_funcschedule();
	private:
	    void handle_data(SchTimeInfo_t &schetimeinfo, unsigned int day);

	    unsigned char m_weekofhours[7][24] {};      
	    TimeInterval m_TimeInterval[7][16] {};      
	    unsigned int m_index[7];   
	    pthread_mutex_t m_funcschmutex;
	};

	class FuncScheduleManage
	{
	public:
	    FuncScheduleManage() {}
	    ~FuncScheduleManage() {}
	    void UpdataFuncSchedule(unsigned int etype, std::vector<SchTimeInfo_t> &schetimeinfo);   
	    bool GetFuncScheduleValue(unsigned int etype);
	    void DefaultFuncSchedule(unsigned int etype);
	    void PrintFuncSchedule(unsigned int etype);

		void GrpUpdataFuncSchedule(unsigned int etype, unsigned int grpid, std::vector<SchTimeInfo_t> &schetimeinfo);    
		bool GrpGetFuncScheduleValue(unsigned int etype, unsigned int grpid);           
		void GrpDefaultFuncSchedule(unsigned int etype, unsigned int grpid);        
		void GrpPrintFuncSchedule(unsigned int etype, unsigned int grpid);
	private:
	    std::map<unsigned int, FuncSchedule> m_funcscheduleManage;
	    std::map<unsigned int, std::map<unsigned int, FuncSchedule>> m_grpfuncscheduleManage;
	};


	class Schedule
	{
	public:
	    static class Schedule *Instance() { static class Schedule obj; return &obj;}
	    void UpdataSchedule(unsigned int chn, unsigned int etype, std::vector<schedule_group_data> &schetime);      
	    bool GetScheduleValue(unsigned int chn, unsigned int etype);                                              
	    void DefaultSchedule(unsigned int chn, unsigned int etype);                                               
	    void PrintSchedule(unsigned int chn, unsigned int etype);

		void GrpUpdataSchedule(unsigned int chn, unsigned int etype, unsigned int grpid, std::vector<schedule_group_data> &schetime);    
		bool GrpGetScheduleValue(unsigned int chn, unsigned int etype, unsigned int grpid);                                           
		void GrpDefaultSchedule(unsigned int chn, unsigned int etype, unsigned int grpid);                                            
		void GrpPrintSchedule(unsigned int chn, unsigned int etype, unsigned int grpid);
	private:
	    Schedule() {}
	    ~Schedule() {}
		void pushTimePointForWeekday(int wd, SchTimePoint_t tp);
		void statisticsTimePointToSchMap(std::vector<schedule_group_data> &vecSche);  
		void arrangeTimePeriodOfWeekday();  
		void roundingTimeHour();  
		void sortTimePeriods(std::vector<SchTimePoint_t> &vecTp);
		void mergeTimePeriods(std::vector<SchTimePoint_t> &vecTp);
		void printSchMap();
		std::map<unsigned int, std::vector<SchTimePoint_t>> m_CalcSchedule;
	    std::map<unsigned int, FuncScheduleManage> m_funcschedule;
	};

	struct SchedWeek
	{
		typedef std::vector<schedule_group_data> SchGroupData;
		SchGroupData _data;
		typedef std::map<unsigned int, SchGroupData > SchWeekDataMap;
		RS_U8 _index;
		SchWeekDataMap _data_map;

		SchedWeek(){}
		
		typedef std::map<unsigned int, std::bitset<SCHEDULE_BITS_MAX> > SchWeekTimeMap;
		RS_U8 _tday;	/* value in "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" */	 
		std::bitset<SCHEDULE_BITS_MAX> _time; /* size of array is 48 */
		SchWeekTimeMap _time_map;

		SchedWeek(RS_U8 day);
		SchedWeek(RS_U8 day, RS_BOOL setflag);
		SchedWeek(unsigned int grpid, RS_U8 day, RS_BOOL setflag);
		SchedWeek(RS_U8 day, RS_U8 begin, RS_U8 end, RS_BOOL setflag);
		SchedWeek(const std::string& sday);
		SchedWeek(const std::string& sday, const std::string& times);
		SchedWeek(const std::string& sday, const unsigned long long & times);

		bool SetData(std::vector<schedule_group_data> &data);
		bool SetData(unsigned int grid,std::vector<schedule_group_data> &data);
		bool GetData(std::vector<schedule_group_data> &data);
		bool GetData(unsigned int grpid,std::vector<schedule_group_data> &data);

		bool TestBit(unsigned int bitIdx) const;
		bool SetBit(unsigned int bitIdx);
		bool ResetBit(unsigned int bitIdx);		
		
		bool TestBit(unsigned int grpid, unsigned int bitIdx) const;
		bool SetBit(unsigned int grpid, unsigned int bitIdx);
		bool ResetBit(unsigned int grpid, unsigned int bitIdx);		
		
		void FullAllZero();
		void FullAllTure();
		
		void FullAllZero(unsigned int grpid);
		void FullAllTure(unsigned int grpid);
		
		bool BitsToString(std::string& bitstr);
		bool BitsToULLong(unsigned long long & bitULLong);
		bool DayToWeekString(std::string& weekstr);
		bool WeekToDayIndex(const std::string& weekstr);
		
		bool AddGrpSchWeek2Map(unsigned int grpId, const unsigned long long & times);
		bool AddGrpSchWeek2Map(unsigned int grpId, std::vector<schedule_group_data> &data);
	};

	struct SchedTypeData
	{
		typedef std::vector<SchedWeek> SchedWeekVec;
		unsigned int _schedluType;		/* value in "Rec_Normal", "Rec_Motion", "Rec_SoundDetection", ... */
		SchedWeek _week;
		
		SchedWeekVec _weeks;

		SchedTypeData(unsigned int schedType);

		bool SetWeeksData(SchedWeek& weeksdata);
		bool ToJsonObject(hl::json::document& jdoc, hl::json::Value& jval);
	};

	struct Schedule_Data:public JsonparamBase
	{
		typedef std::map<RS_U16, boost::shared_ptr<SchedTypeData> > ScheduleMap;
		ScheduleMap _schedmap[MAX_CHN_NUM];	
		std::string _fieldname;
		unsigned int _areatype;

		typedef enum _json_schedule_class_e_{
			Def_Sch,
			DB_Sch,
			FLT_Sch,
			EFT_Sch,
			SRN_Sch,
			CAP_Sch,
			AIFUN_Sch,
			IRCUT_Sch,
			SupplementLT_Sch, 
			MAX_Sch
		}jsonScheduleClass;
			
		Schedule_Data(JParamAreaType_E areaType);
		~Schedule_Data() {
			for(int chn=0; chn < MAX_CHN_NUM; chn++)
			{
				_schedmap[chn].clear();
			}
		}

		bool ParseDefaultdata2struct();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);		
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		//bool GetSchedData(RS_U16 schedType, boost::shared_ptr<SchedTypeData>& spSched);
		boost::shared_ptr<SchedTypeData> GetSchedData(unsigned int schedType, unsigned char chn = 0);
		//boost::shared_ptr<SchedTypeData> operator[] (unsigned int schedType);

		RS_S8 _schTypeJudge(RS_U32 jschtype);
		bool _HandleschDefdata(RS_S8 Etype, SchedWeek& Week);
	private:
		bool HandleDefault2struct(unsigned int jsAreaParamType, SchedTypeMap hadprocmap[MAX_CHN_NUM]);
		bool AddScheduleData2Map(RS_U16 schedType, boost::shared_ptr<SchedTypeData>& sSchedData, unsigned char chn = 0);
	};

	class JsonScheduleParamArea
	{
		public:
			JsonScheduleParamArea(JParamAreaType_E arType, const std::string& artypeName,
							const IpcJsonParamSet& paramSet);
			~JsonScheduleParamArea();
			unsigned int GetCurrentAreaId() { return _arType;}
			bool SetStringJsonParam(const std::string& strJsonPam);
			bool SetStringJsonParam(const unsigned char* strJsonPam, unsigned int len);
			SaveJParmStrBuf * GetSaveJParmStrBuf() { return _ptrJsonParm;}
			bool LoadJsonParm2Struct(const std::string& jsonParm); 
			bool LoadJsonParm2Struct(const   char* c_jsonParm);
			bool StrucData2StrJson(std::string areaName, std::string& strJson); 

			bool GetBaseScheduleParameter(unsigned int jschtype, std::vector<schedule_group_data> &param, unsigned char chn = 0, int opertype = 1); 
			bool SetBaseScheduleParameter(unsigned int jschtype, std::vector<schedule_group_data> &param, unsigned char chn = 0);
			bool GetBaseScheduleParameterGrp(unsigned int grpid, unsigned int jschtype, std::vector<schedule_group_data> &param, unsigned char chn = 0);
			bool SetBaseScheduleParameterGrp(unsigned int grpid, unsigned int jschtype, std::vector<schedule_group_data> &param, unsigned char chn = 0);
			bool GroupListToSchBit(RS_U8 param[8][48], std::vector<schedule_group_data>& SchList);
			bool SchBitToGroupList(RS_U8 param[8][48], std::vector<schedule_group_data>& SchList);
			
			bool GetBaseScheduleParameter(unsigned int jschtype, RS_U8 param[8][48], unsigned char chn = 0);
			bool SetBaseScheduleParameter(unsigned int jschtype, RS_U8 param[8][48], unsigned char chn = 0);
			bool GetBaseScheduleParameterGrp(unsigned int grpid, unsigned int jschtype, RS_U8 param[8][48], unsigned char chn = 0);
			bool SetBaseScheduleParameterGrp(unsigned int grpid, unsigned int jschtype, RS_U8 param[8][48], unsigned char chn = 0);
			bool CheckBaseScheduleParameterGrp(unsigned int grpid, unsigned int jschtype, unsigned int weekIndex, unsigned int halfHourIndex, unsigned char chn = 0);
			bool DefaultBaseScheduleParameter(std::vector<unsigned int> DefaultScheduleVec, unsigned char chn = 0);
			bool DefaultBaseScheduleParameter(unsigned int jschtype, unsigned char chn);
			bool CheckBaseScheduleParameter(unsigned int jschtype, unsigned int weekIndex, unsigned int halfHourIndex, unsigned char chn = 0);
		private:

			bool _loadDefault2Struct();
			bool _buildAllParams4Jdoc(hl::json::document& mainDoc);
			
			JParamAreaType_E _arType; 
			std::string _parmAreaName;
			std::string _jsonAreaKeyName;
			
			IpcJsonParamSet _schParamSet; 
			SaveJParmStrBuf *_ptrJsonParm;
			Schedule_Data *_pSched;
	};
	/*********************	Schedule end *************/
}
#endif

