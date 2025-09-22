#include "cauditlog.h"
//#include <boost/bind.hpp>
#include <ctype.h>
#include <dirent.h>
#include <fstream>
#include <stdio.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/statfs.h>
#include <errno.h>
#include "log_def.h"
#include "mainthread.h"
#include "cmder.h"
//#include "rsparammanage.h"

#include "sgstringlist.h"
#include "aitools.h"
#include "rs_securec.h"
#include "sgvector.h"
#include "rs_securec.h"
#include "systimemanage.h"
using namespace std;

#define CLOG_PATH "/log"


#define MAX_WRITE_DBGLOG_NUM 50
#define MIN_WRITE_DBGLOG_NUM 10

C_AuditLog::C_AuditLog() : TaskQueue(500)
{
	rs_memset_s(m_memoryLogPath, sizeof(m_memoryLogPath), 0, sizeof(m_memoryLogPath));
	rs_memcpy_s(m_memoryLogPath[0], sizeof(m_memoryLogPath[0]), "/tmp/log/system/", sizeof("/log/tmp/system/"));
	rs_memcpy_s(m_memoryLogPath[1], sizeof(m_memoryLogPath[1]), "/tmp/log/debug/", sizeof("/log/tmp/debug/"));
	rs_memcpy_s(m_memoryLogPath[2], sizeof(m_memoryLogPath[2]), "/tmp/log/opt/", sizeof("/log/tmp/opt/"));
	rs_memcpy_s(m_memoryLogPath[3], sizeof(m_memoryLogPath[3]), "/tmp/log/p2p/", sizeof("/log/tmp/p2p/"));

	m_flashLogPath = "/tmp/audit/";
	m_collLogPath = "/tmp/upload/";

	m_tarMaxSize = 9 * 1024 * 1024;
	m_maxLogSize = 256 * 1024;
	m_tarINTsec = 60 * 60;
	m_delLogSize = 256 * 1024;

	m_lastTarTime[0] = time(NULL);
	m_lastTarTime[1] = time(NULL);
	m_lastTarTime[2] = time(NULL);
	m_lastTarTime[3] = time(NULL);

	rs_memset_s(m_CurLogName, sizeof(m_CurLogName), 0, sizeof(m_CurLogName));

	m_LogReq[0] = 0;
	m_LogReq[1] = 0;
	m_LogReq[2] = 0;
	m_LogReq[3] = 0;

	m_p2pLogFile = NULL;
	m_dbgLogFile = NULL;
	m_optLogFile = NULL;

	m_WriteDBGLogList.clear();
	m_WriteP2PLogList.clear();

	rs_memset_s(m_tgzname, sizeof(m_tgzname), 0, sizeof(m_tgzname));

	m_quickTar[0] = 0;
	m_quickTar[1] = 0;
	m_quickTar[2] = 0;
	m_quickTar[3] = 0;
	
	SET_BIT(&syslLogtype, 0);
}

C_AuditLog::~C_AuditLog()
{
	stopLogTimer();
}

void C_AuditLog::addPath()
{
    if(access(m_flashLogPath.c_str(), 0) != 0 && !MakeDirectory(m_flashLogPath.c_str()))
    {
    	CDEBUG(DBG_COLOR_RED, "m_flashLogPath error!");
        return;
    }
    else
    {
		std::string stcmd = "mount -t tmpfs -o size=2048k tmpfs ";
		stcmd += m_flashLogPath;
		Cmder::system(stcmd.c_str());
    }

	for(int i=0; i<4; i++)
	{
	    if(access(m_memoryLogPath[i], 0) != 0 && !MakeDirectory(m_memoryLogPath[i]))
	    {
	    	CDEBUG(DBG_COLOR_RED, "m_memoryLogPath error!");
	        continue ;
	    }
	    else
	    {
			std::string stcmd = "mount -t tmpfs -o size=2048k tmpfs ";
			stcmd += m_memoryLogPath[i];
			Cmder::system(stcmd.c_str());
	    }
	    Createlogfile(i);
	}
	
    Cmder::system("chown -R sshd:65534 " CLOG_PATH);       //"chown -R sshd:65534 /log/0/"
    return ;
}

void C_AuditLog::startLogTimer(int timerID)
{
	switch (timerID) 
    {
	    case 1:
	    {
	        if(m_SysLogTimerId>0)	killTimer(m_SysLogTimerId);
	        m_SysLogTimerId = startTimer(10*1000, boost::bind(&C_AuditLog::add_SYS_WriteTask, this), -1);
	        break;
		}
	    case 2:
	    {
	        if(m_DelLogTimerId>0)	killTimer(m_DelLogTimerId);
	        m_DelLogTimerId = startTimer(30*1000, boost::bind(&C_AuditLog::add_DEL_LogTask, this), -1);
	        break;
		}
	    case 3:
	    {
	        if(m_MakTarTimerId>0)	killTimer(m_MakTarTimerId);
	        m_MakTarTimerId = startTimer(10*1000, boost::bind(&C_AuditLog::add_MAKE_TarTask, this), -1);
	        break;
		}
   		case 0:
	    default:
	    	{
				if(m_SysLogTimerId>0)	killTimer(m_SysLogTimerId);
				if(m_DelLogTimerId>0)	killTimer(m_DelLogTimerId);
				if(m_MakTarTimerId>0)	killTimer(m_MakTarTimerId);
				m_SysLogTimerId = startTimer(10*1000, boost::bind(&C_AuditLog::add_SYS_WriteTask, this), -1);	
				m_DelLogTimerId = startTimer(60*1000, boost::bind(&C_AuditLog::add_DEL_LogTask, this), -1);		
				m_MakTarTimerId = startTimer(60*1000, boost::bind(&C_AuditLog::add_MAKE_TarTask, this), -1);	
			}
	        break;
    }
}

void C_AuditLog::stopLogTimer(int timerID)
{	
	switch (timerID) 
    {
	    case 1:
	        if(m_SysLogTimerId>0)	
	        {
		        killTimer(m_SysLogTimerId);
		        m_SysLogTimerId = 0;
			}
	        break;
		
	    case 2:
	    {
	        if(m_DelLogTimerId>0)	
	        {
		        killTimer(m_DelLogTimerId);
		        m_DelLogTimerId = 0;
			}
	        break;
		}
	    case 3:
	    {
	        if(m_MakTarTimerId>0)	
	        {
		        killTimer(m_MakTarTimerId);
		        m_MakTarTimerId = 0;
			}
	        break;
		}
   		case 0:
	    default:
	    	{
				if(m_SysLogTimerId>0)
				{
					killTimer(m_SysLogTimerId);
					m_SysLogTimerId = 0;
				}
				if(m_DelLogTimerId>0)
				{
					killTimer(m_DelLogTimerId);
					m_DelLogTimerId = 0;
				}
				if(m_MakTarTimerId>0)
				{
					killTimer(m_MakTarTimerId);
					m_MakTarTimerId = 0;
				}
			}
	        break;
    }
}

int C_AuditLog::InitAuditLog()
{
	addPath();
	startLogTimer();
	return 1;
}

void C_AuditLog::addstrdate(std::string &filename)
{
    DateTime_t stDateTime = SysTimeManage::GetSysTime();
    char date_time[32];
    rs_sprintf_s(date_time, sizeof(date_time), "_%d-%d-%d_%d:%d:%d",
                 stDateTime.year, stDateTime.month, stDateTime.day,
                 stDateTime.hour, stDateTime.minute, stDateTime.second);
    filename.append(date_time);
}


void C_AuditLog::write_SYSLog()
{
	if(m_SysName.size() == 0)
	{
		m_SysName = ("system");
		addstrdate(m_SysName);
		m_SysName.append(".log");
	}
	
    string memLogPath = m_memoryLogPath[0];
    string zipMemLogPath = m_flashLogPath;
    string fullfilename = memLogPath + m_SysName;
    DateTime_t stDateTime = SysTimeManage::GetSysTime();

    char datestrcmd[128] = {0};
    rs_sprintf_s(datestrcmd, sizeof(datestrcmd), "echo TIME[%04d_%02d_%02d %02d_%02d_%02d] >> %s",
            stDateTime.year, stDateTime.month, stDateTime.day,
            stDateTime.hour, stDateTime.minute, stDateTime.second, fullfilename.c_str());

    Cmder::system(datestrcmd);

 	if(CHK_BIT(&syslLogtype, 0))
 	{
    	rs_memset_s(datestrcmd, sizeof(datestrcmd), 0, sizeof(datestrcmd));
    	rs_sprintf_s(datestrcmd, sizeof(datestrcmd), "top -n1 >> %s", fullfilename.c_str());
    	Cmder::system(datestrcmd);
	}

	if(CHK_BIT(&syslLogtype, 1))
	{
    	rs_memset_s(datestrcmd, sizeof(datestrcmd), 0, sizeof(datestrcmd));
    	rs_sprintf_s(datestrcmd, sizeof(datestrcmd), "free  >> %s", fullfilename.c_str());
    	Cmder::system(datestrcmd);
	}

	if(CHK_BIT(&syslLogtype, 2))
	{
	    rs_memset_s(datestrcmd, sizeof(datestrcmd), 0, sizeof(datestrcmd));
	    rs_sprintf_s(datestrcmd, sizeof(datestrcmd), "netstat -apn >> %s", fullfilename.c_str());
	    Cmder::system(datestrcmd);
	}
	
    rs_sprintf_s(m_CurLogName[0], sizeof(m_CurLogName[0]), "%s", fullfilename.c_str());
	return ;

}


void C_AuditLog::write_DBGLog(std::string dbgstr, bool quickwrite)
{
	Createlogfile(1);

	if (!dbgstr.empty())
	{
		if(m_WriteDBGLogList.size() < MAX_WRITE_DBGLOG_NUM)
		{
			m_WriteDBGLogList.push_back(dbgstr);
		}
	}
	
	if (m_WriteDBGLogList.size() == 0)
		return;
	
	if (!quickwrite && m_WriteDBGLogList.size() < MIN_WRITE_DBGLOG_NUM)
	{
		return;
	}

    for(int i = 0; i<(int)m_WriteDBGLogList.size(); i++)
    {
        string st = m_WriteDBGLogList[i];
        fwrite(st.c_str(), sizeof(RS_S8), st.size(), m_dbgLogFile);
        mSleep(50);
    }
    m_WriteDBGLogList.clear();
    fflush(m_dbgLogFile);

    return ;
}


void C_AuditLog::write_P2PLog(std::string dbgstr, bool quickwrite)
{
	Createlogfile(3);

	if (!dbgstr.empty())
	{
		if(m_WriteP2PLogList.size() < MAX_WRITE_DBGLOG_NUM)
		{
			m_WriteP2PLogList.push_back(dbgstr);
		}
	}

	if (m_WriteP2PLogList.size() == 0)
		return;
	
	if (!quickwrite && m_WriteP2PLogList.size() < MIN_WRITE_DBGLOG_NUM)
	{
		return;
	}

    for(int i = 0; i<(int)m_WriteP2PLogList.size(); i++)
    {
        string st = m_WriteP2PLogList[i];
        fwrite(st.c_str(), sizeof(RS_S8), st.size(), m_p2pLogFile);
        mSleep(50);
    }
    m_WriteP2PLogList.clear();
    fflush(m_p2pLogFile);

    return ;

}



void C_AuditLog::write_OPTLog(std::string dbgstr, bool quickwrite)
{
	Createlogfile(2);

	if (!dbgstr.empty())
	{
        string st = dbgstr;
        fwrite(st.c_str(), sizeof(RS_S8), st.size(), m_optLogFile);
        mSleep(50);
    	fflush(m_optLogFile);
	}
	return ;
}



void C_AuditLog::makeTarFile(int logtype)
{
    char tgzcmd[512] = {0};
    char tgzname[128] = {0};

	if(access(m_flashLogPath.c_str(), 0) != 0)
    {
        if(!MakeDirectory(m_flashLogPath.c_str()))
        {
            return;
        }
    }

    string headname;
    switch (logtype) 
    {
	    case SYS_LOG_ENUM:
	        headname = "system";
	        break;
	    case DBG_LOG_ENUM:
	        headname = "debug";
	        break;
	    case OPT_LOG_ENUM:
	        headname = "opt";
	        break;
	    case P2P_LOG_ENUM:
	        headname = "p2p";
	        break;        
	    default:
	        return;
	        break;
    }

    DateTime_t stDateTime = SysTimeManage::GetSysTime();
    
    rs_sprintf_s(tgzname, sizeof(tgzname), "%s_%08x_%04d_%02d_%02d_%02d_%02d_%02d.tar.gz",
            headname.c_str(), m_LogReq[logtype]+1,
            stDateTime.year, stDateTime.month, stDateTime.day,
            stDateTime.hour, stDateTime.minute, stDateTime.second);

	char chmodcmd[64] = {0};
	bool resultTar = false;
	switch (logtype) 
	{
		case SYS_LOG_ENUM:
	        rs_sprintf_s(tgzcmd, sizeof(tgzcmd), "cd %s;tar -czf %s/%s %s;cd /", m_memoryLogPath[logtype], m_flashLogPath.c_str(), tgzname, m_SysName.c_str());
			if(0 == Cmder::system(tgzcmd))
			{
	            m_SysName.clear();
	            resultTar = true;
			}
			
	        break;
		case DBG_LOG_ENUM:
	        rs_sprintf_s(tgzcmd, sizeof(tgzcmd), "cd %s;tar -czf %s/%s %s;cd /", m_memoryLogPath[logtype], m_flashLogPath.c_str(), tgzname, m_DbgName.c_str());
			if(0 == Cmder::system(tgzcmd))
			{
				m_DbgName.clear();
				resultTar = true;
			}

			if(m_dbgLogFile != NULL)
		    {
		        fclose(m_dbgLogFile);
		        m_dbgLogFile = NULL;
		    }
	        break;
		case OPT_LOG_ENUM:
	        rs_sprintf_s(tgzcmd, sizeof(tgzcmd), "cd %s;tar -czf %s/%s %s;cd /", m_memoryLogPath[logtype], m_flashLogPath.c_str(), tgzname, m_OptName.c_str());
			if(0 == Cmder::system(tgzcmd))
			{
				m_OptName.clear();
				resultTar = true;
			}

			if(m_optLogFile != NULL)
		    {
		        fclose(m_optLogFile);
		        m_optLogFile = NULL;
		    }
			break;
		case P2P_LOG_ENUM:
	        rs_sprintf_s(tgzcmd, sizeof(tgzcmd), "cd %s;tar -czf %s/%s %s;cd /", m_memoryLogPath[logtype], m_flashLogPath.c_str(), tgzname, m_P2pName.c_str());
	        if(0 == Cmder::system(tgzcmd))
			{
				m_P2pName.clear();
				resultTar = true;
			}
			
			if(m_p2pLogFile != NULL)
		    {
		        fclose(m_p2pLogFile);
		        m_p2pLogFile = NULL;
		    }
			break;		  
		default:
			break;
	}

    if(resultTar)
    {
		remove(m_CurLogName[logtype]);
		rs_sprintf_s(chmodcmd, sizeof(chmodcmd), "chmod 0440 %s/*", m_flashLogPath.c_str());
		Cmder::system(chmodcmd);
		m_lastTarTime[logtype] = time(NULL);

		if(m_LogReq[logtype] == 0xffffffff)
		{
            m_LogReq[logtype] = 0;
		}
        else
        {
            m_LogReq[logtype] += 1;
    	}
    }
}



int C_AuditLog::makeTarFile_Sync(std::string dstStr, std::multimap<long int, struct tardata> &file_data, std::string srcStr, std::string tarName)
{
	
	if(file_data.empty())
	{
		CDEBUG(DBG_COLOR_RED, "map is empty");
		return -1;
	}

	
    if((access(srcStr.c_str(), 0) != 0) && (!MakeDirectory(srcStr.c_str())))
    {
    	CDEBUG(DBG_COLOR_RED, "srcStr error!");
        return -1;
    }
    
	char cdcmd[128] = {0};

	std::string tarcmd = "cd ";
	tarcmd.append(dstStr);
	tarcmd.append("; tar -czf ");
	tarcmd.append(srcStr);				//tips: /log/ 
	tarcmd.append(tarName);				//tips: audit.tar.gz

	auto iter = file_data.begin();
	while(iter != file_data.end())
	{
		tarcmd.append(" ");
		tarcmd.append(iter->second.name);
		iter++;		
	}
	
	CDEBUG(DBG_COLOR_RED, "tarlogCMD:[%s]", tarcmd.c_str());

	if(Cmder::system(tarcmd.c_str()) != 0)
	{
		return -1;
	}

	rs_sprintf_s(cdcmd, sizeof(cdcmd), "chmod 0440 %s", srcStr.c_str());
	Cmder::system(cdcmd);

	return 1;
}


//C_AuditLog::TarDataCb _cb
void C_AuditLog::cb(int logtype, std::string path, std::string tarname)
{
	CDEBUG(DBG_COLOR_RED, "cb:[%d][%s]_[%s]__!", logtype, path.c_str(), tarname.c_str());

	if(logtype < ALL_LOG_ENUM)
	{
		if(m_LogReq[logtype] == 0xffffffff)
		{
	        m_LogReq[logtype] = 0;
		}
	    else
	    {
	        m_LogReq[logtype] += 1;
		}

		switch (logtype) 
		{
			case SYS_LOG_ENUM:
				m_SysName.clear();
				break;
			case DBG_LOG_ENUM:
				m_DbgName.clear();
				break;
			case OPT_LOG_ENUM:
				m_OptName.clear();
				break;
			case P2P_LOG_ENUM:
				m_P2pName.clear();
				break;		  
		}
		remove(m_CurLogName[logtype]);
		m_lastTarTime[logtype] = time(NULL);

        Createlogfile(logtype);
	}
}

void *C_AuditLog::asyncTardata(void *_tarDara)
{
	asyncData *getTarData = new asyncData;
	getTarData = (asyncData *)_tarDara;

	if(C_AuditLog::Instance()->makeTarFile_Sync(getTarData->dstStr, getTarData->file_data, getTarData->srcStr, getTarData->tarName))
	{
		getTarData->cb(getTarData->logtype, getTarData->srcStr, getTarData->tarName);
	}
	else
	{
		CDEBUG(DBG_COLOR_RED, "cb:error__!\n");
	}
	
	delete getTarData;
	getTarData = NULL;
	return NULL;
}


int C_AuditLog::makeTarFile_Async(asyncData *_tarDara)
{
	if(CreateDetachedThread(asyncTardata, _tarDara) < 0)
	{
	   DEBUG("asyncTardata create thread failed!\n");
	   return -1;
	}	
	return 1;
}


void C_AuditLog::check_Log(int logtype, bool isSave)
{
	//if(logtype == ALL_LOG_ENUM)
	{

		for(int i=0; i<ALL_LOG_ENUM; i++)
		{
			struct stat s;
			tarData.clear();
			if (stat(m_CurLogName[i], &s) != 0)
			{
			    continue ;
			}

			if((m_maxLogSize < s.st_size) || (time(NULL) - m_lastTarTime[i] > m_tarINTsec) || m_quickTar[i])
			{			
				m_quickTar[i] = 0;
				rs_memset_s(m_tgzname, sizeof(m_tgzname), 0, sizeof(m_tgzname));

				string headname;
				struct tardata tardatabuf;
				switch (i) 
				{
					case SYS_LOG_ENUM:
						headname = "system";
						tardatabuf.name = m_SysName;
						break;
					case DBG_LOG_ENUM:
						headname = "debug";
						tardatabuf.name = m_DbgName;
						if(m_dbgLogFile != NULL)
					    {
					        fclose(m_dbgLogFile);
					        m_dbgLogFile = NULL;
					    }
						break;
					case OPT_LOG_ENUM:
						headname = "opt";
						tardatabuf.name = m_OptName;
						if(m_optLogFile != NULL)
					    {
					        fclose(m_optLogFile);
					        m_optLogFile = NULL;
					    }
						break;
					case P2P_LOG_ENUM:
						headname = "p2p";
						tardatabuf.name = m_P2pName;
						if(m_p2pLogFile != NULL)
					    {
					        fclose(m_p2pLogFile);
					        m_p2pLogFile = NULL;
					    }
						break;		  
					default:
						break;
				}

                DateTime_t stDateTime = SysTimeManage::GetSysTime();
				
				rs_sprintf_s(m_tgzname, sizeof(m_tgzname), "%s_%08x_%04d_%02d_%02d_%02d_%02d_%02d.tar.gz",
						headname.c_str(), m_LogReq[i] + 1,
                        stDateTime.year, stDateTime.month, stDateTime.day,
						stDateTime.hour, stDateTime.minute, stDateTime.second);
				
				tardatabuf.size = s.st_size;

				if(isSave)
				{
					
					tarData.insert(pair<long int, struct tardata>(s.st_mtime, tardatabuf));
					if(makeTarFile_Sync(m_memoryLogPath[i], tarData, m_flashLogPath.c_str(), m_tgzname))
					{
						if(m_LogReq[i] == 0xffffffff)
						{
							m_LogReq[i] = 0;
						}
						else
						{
							m_LogReq[i] += 1;
						}
					
						switch (i) 
						{
							case SYS_LOG_ENUM:
								m_SysName.clear();
								break;
							case DBG_LOG_ENUM:
								m_DbgName.clear();
								break;
							case OPT_LOG_ENUM:
								m_OptName.clear();
								break;
							case P2P_LOG_ENUM:
								m_P2pName.clear();
								break;		  
						}
						remove(m_CurLogName[i]);
						m_lastTarTime[i] = time(NULL);
                        Createlogfile(i);
					}
					else
					{
						CDEBUG(DBG_COLOR_RED, "makeTarFile failed!");
					}
				}
				else
				{
					
					asyncData *setTarData = new asyncData;
					setTarData->file_data.insert(pair<long int, struct tardata>(s.st_mtime, tardatabuf));
					setTarData->logtype = i;
					setTarData->cb = std::bind(&C_AuditLog::cb, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
					setTarData->dstStr = m_memoryLogPath[i];
					setTarData->srcStr = m_flashLogPath.c_str();
					setTarData->tarName = m_tgzname;

				    makeTarFile_Async(setTarData);
			    }
			}
		}
	}
	return ;
}


int C_AuditLog::GetFormatFileSize(const char* dirpath, long long int* totalSize, int* totalFilenum, int variateNum, const char* format, ...)
{
	DIR *dp = NULL;
    struct dirent *entry = NULL;
    struct stat statbuf;
	*totalSize = 0;
	*totalFilenum = 0;
	
    if ((dp = opendir(dirpath)) == NULL)
    {
        fprintf(stderr, "Cannot open dir: %s\n", dirpath);
        return -1;
    }
	va_list vArgList;
	va_start(vArgList, format);
	
    while ((entry = readdir(dp)) != NULL)
    {
        char file_path_name[256];
        rs_sprintf_s(file_path_name, sizeof(file_path_name), "%s/%s", dirpath, entry->d_name);
        stat(file_path_name, &statbuf);
        if ((variateNum != 0 && (vsscanf_s(entry->d_name, format, vArgList) == variateNum)) || \
			variateNum == 0)
        {
            (*totalSize) += statbuf.st_blksize*statbuf.st_blocks;
            
			(*totalFilenum)++;
        }
    }

	va_end(vArgList);
    closedir(dp);    
    return 0;
}

int C_AuditLog::removeOldTars(const char* dirpath)
{
	DIR *dp = NULL;
    struct dirent *entry = NULL;
    struct stat statbuf;
	long long int totalsize = 0;
	std::multimap<long int, struct tardata> file_time_data;
	struct tardata tardatabuf;

    if ((dp = opendir(dirpath)) == NULL)
    {
        fprintf(stderr, "Cannot open dir: %s\n", dirpath);
        return -1;
    }

    while ((entry = readdir(dp)) != NULL)
    {
        char file_path_name[256];
        rs_sprintf_s(file_path_name, sizeof(file_path_name), "%s/%s", dirpath, entry->d_name);
        stat(file_path_name, &statbuf);

        if (S_ISREG(statbuf.st_mode) && (strstr(entry->d_name, ".tar.gz") != NULL))
        {
        	tardatabuf.name = entry->d_name;
			tardatabuf.size = statbuf.st_size;
        	file_time_data.insert(pair<long int, struct tardata>(statbuf.st_mtime, tardatabuf));
        }
    }

	auto iter = file_time_data.begin();

	while (totalsize < m_delLogSize)
    {
        char file_path_name[256];
        rs_sprintf_s(file_path_name, sizeof(file_path_name), "%s/%s", dirpath, iter->second.name.c_str());
        CDEBUG(DBG_COLOR_RED, "delect log:[%s]", file_path_name);
		remove(file_path_name);
		totalsize += iter->second.size;
		++iter;
    }

    closedir(dp);
    return 0;
}


void C_AuditLog::delete_Tar()
{
	long long int totalsize = 0;
	int filenum = 0;
	GetFormatFileSize(m_flashLogPath.c_str(), &totalsize, &filenum);

	while(totalsize > m_tarMaxSize)
	{
		removeOldTars(m_flashLogPath.c_str());
		GetFormatFileSize(m_flashLogPath.c_str(), &totalsize, &filenum);
	}
	
	return ;
}

bool C_AuditLog::strTime2time_t(std::string dateTime,time_t *time)
{
	std::size_t pos;
	std::string strdate,strtime;
	int year,month,day,hour,minute,second;
	struct tm tm_time;

	pos = dateTime.find(" ");
	if(pos == std::string::npos)
	{
		return false;
	}
	strdate = dateTime.substr(0,strlen("YYYY-MM-DD"));
	strtime = dateTime.substr(pos + 1,strlen("hh:mm:ss"));
	sscanf_s(strdate.c_str(), "%04d-%02d-%02d", &year, &month, &day);
	sscanf_s(strtime.c_str(), "%02d:%02d:%02d", &hour, &minute, &second);

	tm_time.tm_year = year - 1900 ;
	tm_time.tm_mon = month - 1;
	tm_time.tm_mday = day;
	tm_time.tm_hour = hour;
	tm_time.tm_min = minute;
	tm_time.tm_sec = second;
	tm_time.tm_isdst = 0;

	*time = mktime(&tm_time);
	return true;
}
 #if 1
void C_AuditLog::collect_Log2()
{
	C_AuditLog::Instance()->collect_Log2Tar_Sync(C_AuditLog::ALL_LOG_ENUM, "2022-03-08 13:30:30", "2022-03-08 16:58:30", std::bind(&C_AuditLog::cb, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
}
#endif

std::string C_AuditLog::collect_Log2Tar_Sync(int logtype, std::string start_time, std::string end_time, TarDataCb cb)
{
	struct dirent *entry = NULL;
	struct stat statbuf;
	time_t st_tm,end_tm;
	std::string fileName;
	const RS_S8 *LogNameStr[] = {"system", "debug", "opt", "p2p", ""};
	RS_U32 lastTar[4] = {0};

	
	//std::multimap<long int, std::string> pathmap;
	std::multimap<long int, struct tardata> collData;

    if(access(m_collLogPath.c_str(), 0) != 0 && !MakeDirectory(m_collLogPath.c_str()))
    {
    	CDEBUG(DBG_COLOR_RED, "m_collLogPath error!");
        return "path error";
    }	
	
	
	if(strTime2time_t(end_time,&end_tm))
	{
		if(ALL_LOG_ENUM == logtype)
		{
			for(int i=0; i<ALL_LOG_ENUM; i++)
			{
				if(C_AuditLog::Instance()->m_lastTarTime[i] < (unsigned long long)end_tm) 
				{
					m_quickTar[i] = 1;
				}
			}
		}
		else
		{
			if(C_AuditLog::Instance()->m_lastTarTime[logtype] < (unsigned long long)end_tm) 
			{
				m_quickTar[logtype] = 1;
			}
		}

		for(int i=0; i<ALL_LOG_ENUM; i++)
		{
			if(m_quickTar[i] == 1)
			{
				check_Log(logtype, true);
				break;
			}
		}
	}
	
	
	if(!strTime2time_t(start_time,&st_tm) || !strTime2time_t(end_time,&end_tm))
	{
		CDEBUG(DBG_COLOR_RED, "stringTotime_t failed");
		return "time error";
	}
	end_tm += 60;

	
	DIR *dp = opendir(m_flashLogPath.c_str());
	if(dp == NULL)
    {
		CDEBUG(DBG_COLOR_RED, "open m_flashLogPath failed");
        return "file error";
    }

	
    while ((entry = readdir(dp)) != NULL)
    {
        if(strncmp(entry->d_name, ".", strlen(".")) == 0 || strncmp(entry->d_name, "..", strlen("..")) == 0 || \
        (strstr(entry->d_name, LogNameStr[logtype]) == NULL && strlen(LogNameStr[logtype]) != 0))
       	{
			continue;
		}

        char file_path_name[256];
        struct tardata colldatabuf;
        rs_sprintf_s(file_path_name, sizeof(file_path_name), "%s%s", m_flashLogPath.c_str(), entry->d_name);
        stat(file_path_name, &statbuf);
		
        if (S_ISREG(statbuf.st_mode) && (strstr(entry->d_name, ".tar.gz") != NULL))
        {  	
			if(st_tm <= statbuf.st_mtime && end_tm > statbuf.st_mtime)
			{
				//pathmap.insert(std::pair<long int, std::string>(statbuf.st_mtime, entry->d_name));
				colldatabuf.name = entry->d_name;
				colldatabuf.size = statbuf.st_size;
				collData.insert(pair<long int, struct tardata>(statbuf.st_mtime, colldatabuf));
			}
			else if(end_tm <= statbuf.st_mtime && ((statbuf.st_mtime - end_tm) < 2*60*60))
			{
				
				for(int i=0; i<ALL_LOG_ENUM; i++)
				{
					if((lastTar[i] == 0) && (strstr(entry->d_name, LogNameStr[i]) != NULL))
					{
						//pathmap.insert(std::pair<long int, std::string>(statbuf.st_mtime, entry->d_name));
						colldatabuf.name = entry->d_name;
						colldatabuf.size = statbuf.st_size;
						collData.insert(pair<long int, struct tardata>(statbuf.st_mtime, colldatabuf));
						lastTar[i] = 1;	
						break;
					}
				}
			}
		}
    }	
    closedir(dp);

	if(fileName.empty())
	{
		std::size_t pos;
		std::string strDate;
		std::string strTime;
		fileName.append("IPC_LOG_");
		
		pos = start_time.find(" ");
		if(pos != std::string::npos)
		{
			strDate = start_time.substr(0,strlen("YYYY-MM-DD"));
			strTime = start_time.substr(pos + 1,strlen("hh:mm:ss"));
			fileName.append(strDate);
			fileName.append("_");
			fileName.append(strTime);
		}

		strDate.clear();
		strTime.clear();
		fileName.append("_to_");

		pos = end_time.find(" ");
		if(pos != std::string::npos)
		{
			strDate = end_time.substr(0,strlen("YYYY-MM-DD"));
			strTime = end_time.substr(pos + 1,strlen("hh:mm:ss"));
			fileName.append(strDate);
			fileName.append("_");
			fileName.append(strTime);
		}
		fileName.append(".tar.gz");
	}	
	
	std::string path;

	if(!collData.empty())
	{
		if(makeTarFile_Sync(m_flashLogPath, collData, m_collLogPath, fileName))
		{
			if(NULL != cb)
			{
				cb(logtype, m_collLogPath, fileName);
			}
			path.append(m_collLogPath);
			path.append(fileName);
		}
		else
		{
			CDEBUG(DBG_COLOR_RED, "makeTarFile_Sync is failed!");
		}
	}
	else
	{
		CDEBUG(DBG_COLOR_RED, "m_collLogPath is empty!");
	}

	return path;
}



void C_AuditLog::Createlogfile(int logtype)
{
	string logname;
	logname.clear();
	char cdcmd[128] = {0};
	if(logtype == 1)
	{	
		if(access(m_CurLogName[1], 0) == 0)
		{
			if(m_dbgLogFile != NULL || m_DbgName.size() != 0)
			{
				return;
			}
		}
		
		logname = ("debug");
		addstrdate(logname);
		logname.append(".log");
		
		string LogPath = m_memoryLogPath[1];
		LogPath.append(logname.c_str());
		
		m_dbgLogFile = fopen(LogPath.c_str(), "a+");
		m_DbgName = logname;

		rs_sprintf_s(m_CurLogName[1], sizeof(m_CurLogName[1]), "%s", LogPath.c_str());
		rs_sprintf_s(cdcmd, sizeof(cdcmd), "chmod 0750 %s*", m_memoryLogPath[1]);
		Cmder::system(cdcmd);
	}
	else if(logtype == 2)
	{
		if(access(m_CurLogName[2], 0) == 0)
		{
			if(m_optLogFile != NULL || m_OptName.size() != 0)
			{
				return;
			}
		}
		
		logname = ("opt");
		addstrdate(logname);
		logname.append(".log");
		
		string LogPath = m_memoryLogPath[2];
		LogPath.append(logname.c_str());
		
		m_optLogFile = fopen(LogPath.c_str(), "a+");
		m_OptName = logname;

		rs_sprintf_s(m_CurLogName[2], sizeof(m_CurLogName[2]), "%s", LogPath.c_str());	

		rs_memset_s(cdcmd, sizeof(cdcmd), 0, sizeof(cdcmd));
		rs_sprintf_s(cdcmd, sizeof(cdcmd), "chmod 0750 %s*", m_memoryLogPath[2]);
		Cmder::system(cdcmd);
	}
	else if(logtype == 3)
	{
		if(access(m_CurLogName[3], 0) == 0)
		{
			if(m_p2pLogFile != NULL || m_P2pName.size() != 0)
			{
				return;
			}
		}
		
		logname = ("p2p");
		addstrdate(logname);
		logname.append(".log");
		
		string LogPath = m_memoryLogPath[3];
		LogPath.append(logname.c_str());
		
		m_p2pLogFile = fopen(LogPath.c_str(), "a+");
		m_P2pName = logname;

		rs_sprintf_s(m_CurLogName[3], sizeof(m_CurLogName[3]), "%s", LogPath.c_str());

		rs_memset_s(cdcmd, sizeof(cdcmd), 0, sizeof(cdcmd));
		rs_sprintf_s(cdcmd, sizeof(cdcmd), "chmod 0750 %s*", m_memoryLogPath[3]);
		Cmder::system(cdcmd);
	}	
}

void C_AuditLog::add_SYS_WriteTask()
{
    AuditLogTask *pTask = new AuditLogTask;
    pTask->taskType = WRITE_TASK;
    pTask->logtype = SYS_LOG_ENUM;

    addTask(pTask);	
    return ;
}

void C_AuditLog::add_DEL_LogTask()
{
    AuditLogTask *pTask = new AuditLogTask;
    pTask->taskType = CHK_TASK;
    pTask->logtype = ALL_LOG_ENUM;

    addTask(pTask);	
    return ;
}

void C_AuditLog::add_MAKE_TarTask()
{
    AuditLogTask *pTask = new AuditLogTask;
    pTask->taskType = TAR_TASK;
    pTask->logtype = ALL_LOG_ENUM;
	pTask->isSave = true;
    addTask(pTask);	
    return ;
}

void C_AuditLog::add_DBG_P2P_OPT_WriteTask(int logtype, std::string dbgstr, bool quickwrite)
{
    AuditLogTask *pTask = new AuditLogTask;
    pTask->taskType = WRITE_TASK;
    pTask->logtype = logtype;
	pTask->Msg = dbgstr;
	pTask->quickwrite = quickwrite;
    addTask(pTask);	
    return ;
}

int C_AuditLog::processTask(TaskQueue::Task *t)
{
    AuditLogTask *pTask = static_cast<AuditLogTask *>(t);

	if(pTask->taskType == WRITE_TASK)
	{
		switch (pTask->logtype) 
		{
			case SYS_LOG_ENUM:
				write_SYSLog();
				break;
			case DBG_LOG_ENUM:
				write_DBGLog(pTask->Msg, pTask->quickwrite);
				break;
			case OPT_LOG_ENUM:
				write_OPTLog(pTask->Msg, pTask->quickwrite);
				break;
			case P2P_LOG_ENUM:
				write_P2PLog(pTask->Msg, pTask->quickwrite);
				break;			
			default:
				break;
		}

	}
	else if(pTask->taskType == TAR_TASK)
	{
		check_Log(pTask->logtype, pTask->isSave);
	}
	else if(pTask->taskType == CHK_TASK)
	{
		delete_Tar();
	}
    return 1;
}
 