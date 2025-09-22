#ifndef __CAUDITLOG_H__
#define __CAUDITLOG_H__

//#include <boost/shared_ptr.hpp>
#include <hl/json.h>
#include <string>
#include <list>
#include <sgvector.h>
#include "taskqueue.h"
#include "sgstring.h"
#include "commonthread.h"
#include <time.h>
#include <sys/stat.h>
#include <rs_securec.h>
#include <map>
class C_AuditLog : TaskQueue
{
public:

	typedef std::function<void(int logtype, std::string path, std::string tarName)> TarDataCb;

    enum{
        WRITE_TASK,		
        TAR_TASK,		
        CHK_TASK,		
    };

    enum{
        SYS_LOG_ENUM,	
        DBG_LOG_ENUM,	
        OPT_LOG_ENUM,	
        P2P_LOG_ENUM,	
        ALL_LOG_ENUM,
    }LOG_TYPE;
	
    struct tardata
	{
		std::string name;			
		long long int size;			
	};	

    struct asyncData			
	{
		int logtype;
		std::string dstStr;
		TarDataCb cb;
		std::multimap<long int, struct tardata> file_data;
		std::string srcStr;
		std::string tarName;
	};

	std::multimap<long int, struct tardata> tarData;

    static C_AuditLog* Instance() { static C_AuditLog s_obj; return &s_obj; }

    C_AuditLog();
    ~C_AuditLog();

	
	int InitAuditLog();

	
	long long GetTarMaxSize(){return m_tarMaxSize;}
	long long GetMaxLogSize(){return m_maxLogSize;}
	long long GetTarIntTime(){return m_tarINTsec;}
	long long GetDelLogSize(){return m_delLogSize;}
	bool SetLogSize(long long tarMaxSize, long long maxLogSize, long long tarINTsec, long long delLogSize)
	{
		m_tarMaxSize = tarMaxSize;
		m_maxLogSize = maxLogSize;
		m_tarINTsec = tarINTsec;
		m_delLogSize = delLogSize;
		return true;
	}

	
	std::string GetlogFLASHPath(){return m_flashLogPath;}
	std::string SetlogFLASHPath(std::string logpath)
	{
		m_flashLogPath = logpath;
		addPath();
		return m_flashLogPath;
	}

	
	std::string GetlogMEMPath(int logtype){return m_memoryLogPath[logtype];}
	std::string SetlogMEMPath(int logtype, std::string logpath)
	{
		rs_memcpy_s(m_memoryLogPath[logtype], sizeof(m_memoryLogPath[logtype]), logpath.c_str(), sizeof(logpath.c_str()));
		addPath();
		return m_memoryLogPath[logtype];
	}

	
	int getSysLogtype(){return syslLogtype;}
	int setSysLogtype(int sysLevel) 	
	{
		syslLogtype = sysLevel; 
		return syslLogtype;
	}

	
	void add_DEL_LogTask();
	void add_MAKE_TarTask();
	void add_SYS_WriteTask();

	
	void add_DBG_P2P_OPT_WriteTask(int logtype, std::string dbgstr, bool quickwrite);

	
	void collect_Log2();

	bool strTime2time_t(std::string dateTime,time_t *time);
	std::string collect_Log2Tar_Sync(int logtype, std::string start_time, std::string end_time, TarDataCb cb = NULL);

	
	int getQuickTartype(int logtype)
	{
		if(logtype < 4)
		{
			return m_quickTar[logtype];
		}
		else
		{
			return 0;
		}
	}
	int setQuickTartype(int logtype)
	{
		m_quickTar[logtype] = logtype; 
		return m_quickTar[logtype];
	}

	
private:
    struct AuditLogTask : public Task 
    {
        int taskType;				
		int logtype;				
		int quickwrite;				
		int isSave; 				

        std::string Msg;			
        std::string path;			
        
        
    };

	
	long long m_tarMaxSize;

	
	long long m_maxLogSize;
	unsigned long long m_tarINTsec;

	
	long long m_delLogSize;

	
	void startLogTimer(int timerID = 0);
	void stopLogTimer(int timerID = 0);

	
	void addPath();

    void printTask();
    const char *threadName() const { return "c_auditlog"; }
    int processTask(Task *t);

	
	void Createlogfile(int logtype);
	
	void addstrdate(std::string& filename);
	
	int GetFormatFileSize(const char* dirpath, long long int* totalSize, int* totalFilenum, int variateNum = 0, const char* format = "", ...);

	
	void write_SYSLog();
	void write_DBGLog(std::string dbgstr, bool quickwrite);
	void write_P2PLog(std::string dbgstr, bool quickwrite);
	void write_OPTLog(std::string dbgstr, bool quickwrite);

	
	int makeTarFile_Sync(std::string dstStr, std::multimap<long int, struct tardata> &file_data, std::string srcStr = "/log/", std::string tarName = "auditlog");

	
	int makeTarFile_Async(asyncData *_tarDara);
	static void *asyncTardata(void *_tarDara);
	
	void makeTarFile(int logtype);
	void makeTar_Log();

	
	void cb(int logtype, std::string path, std::string tarname);
	void check_Log(int logtype, bool isSave);
	void manual_Tar(std::string srcStr, std::string tarcmd);


	
	int removeOldTars(const char* dirpath);
	void delete_Tar();

	std::string m_SysName;				
    std::string m_DbgName;
	std::string m_OptName;
	std::string m_P2pName;
	
	RS_U64 	m_lastTarTime[4];			
	RS_S8	m_memoryLogPath[4][64];		
	std::string m_flashLogPath;			
	std::string m_collLogPath;			
	
	RS_S8	m_CurLogName[4][256];		
	RS_U32	m_LogReq[4];				
	RS_S8 	m_tgzname[128];				

	unsigned char	m_quickTar[4];				

	RS_U32 m_SysLogTimerId;				
	RS_U32 m_DelLogTimerId;				
	RS_U32 m_MakTarTimerId;				

	FILE* m_dbgLogFile;
	FILE* m_optLogFile;
	FILE* m_p2pLogFile;

	RS_S32 syslLogtype;					

	std::vector<std::string> m_WriteDBGLogList; 
	std::vector<std::string> m_WriteP2PLogList; 

};
#endif

