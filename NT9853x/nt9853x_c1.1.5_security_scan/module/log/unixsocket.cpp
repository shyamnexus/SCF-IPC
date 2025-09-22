#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include "commonenum.h"
#include "hddmanage.h"
#include "upgrade.h"
#include "httpapi_session.h"
#include "httpapi_common.h"
#include "commonthread.h"
#include "rs_securec.h"
#include "unixsocket.h"
#include "httpapi_intf.h"
#include "usermanage.h"
#include "cmder.h"
#include "httpapi_session.h"
#include "json_param_manage.h"
#include "NewEventAlarm.h"
#include "systimemanage.h"

static int g_try = 0;

#define ReadBuffer_size 4*1024

static char readbuf[ReadBuffer_size] = {0};  
static int readbuf_size = ReadBuffer_size; 	
static char *End = readbuf;		

time_t t_old=0, t_now=0;
static int Alive_flag = 0;
static int g_First_online = 1;
 int UnixSocket_SER::readFromCli()
{
	int ret = -1;
	int ret_read = 0; 
	int clifd = -1;
	IpcSysJsonPara::LogCollectParam_t logcollectparam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam);

	if(NULL == m_param)
	{
		CDEBUG(DBG_COLOR_RED, "m_param is null!");
		return -2;
	}

	if(0 > cliSockpara.CliSockfd)
	{
	    CDEBUG(DBG_COLOR_RED, "cliSockpara error:%d!", errno);
		stopSer();
		logcollectparam.logcollectenable = 0;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam, true);
        return ret;
	}

	if(NULL == readbuf || readbuf_size < 0)
	{
		CDEBUG(DBG_COLOR_RED, "*---[read_buf error]---*");
		return ret;
	}

    int maxFD = m_param->SerSockFD;
    socklen_t socklen;
	socklen = sizeof(m_param->clt_addr);

	FD_ZERO(&fds);
	FD_SET(m_param->SerSockFD,&fds);
	tv.tv_sec = 1;
	tv.tv_usec = 10 * 1000;

	if(cliSockpara.CliSockfd > 0)
	{
		FD_SET(cliSockpara.CliSockfd,&fds);
		maxFD = m_param->SerSockFD > cliSockpara.CliSockfd ? m_param->SerSockFD:cliSockpara.CliSockfd;
	}

	ret = select(maxFD + 1, &fds, NULL, NULL, &tv);
	if(ret < 0)
	{
		if(errno == EINTR || errno == EAGAIN)
		{
			return -1;
		}
	}
	
	if(FD_ISSET(m_param->SerSockFD, &fds)) 
	{
		clifd = accept4(m_param->SerSockFD, (struct sockaddr *)&m_param->clt_addr, &socklen, SOCK_NONBLOCK);
		cliSockpara.CliSockfd = clifd;
		CDEBUG(DBG_COLOR_RED, "accept4 success\n");
	}
	else if(FD_ISSET(cliSockpara.CliSockfd, &fds)) 
	{
		pthread_mutex_lock(&mut);
		if(cliSockpara.CliSockfd > 0 && ((End - readbuf) >= 0) && ((End - readbuf) < readbuf_size))
		{
			size_t remain = readbuf_size - (End - readbuf);
   	 		if (remain > 0)
				ret_read = read(cliSockpara.CliSockfd, End, remain);
		}
		pthread_mutex_unlock(&mut);
		if(ret_read)
		{
			End = readbuf + ret_read;
		}
		else
		{
			logcollectparam.logcollectenable = 0;
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam, true);
			close(cliSockpara.CliSockfd);
			stopSer();
			CDEBUG(DBG_COLOR_RED, "*---[CliSockfd close]---*");
			return ret_read;
		}
	}
	
    return ret_read;
}


int UnixSocket_SER::writeToCli(std::string str)
{
	int ret = 0;
	char send_buf[4096] = {0};
	int clifd = -1;

	if(0 > cliSockpara.CliSockfd)
	{
	    CDEBUG(DBG_COLOR_RED, "cliSockpara error:%d!", errno);
        return -1;
	}
	/*******/
	int maxFD = m_param->SerSockFD;
    socklen_t socklen;
	socklen = sizeof(m_param->clt_addr);

	FD_ZERO(&fds);
	FD_SET(m_param->SerSockFD,&fds);
	tv.tv_sec = 1;
	tv.tv_usec = 10 * 1000;

	if(cliSockpara.CliSockfd > 0)
	{
		FD_SET(cliSockpara.CliSockfd,&fds);
		maxFD = m_param->SerSockFD > cliSockpara.CliSockfd ? m_param->SerSockFD:cliSockpara.CliSockfd;
	}

	ret = select(maxFD + 1, &fds, NULL, NULL, &tv);
	if(ret < 0)
	{
		if(errno == EINTR || errno == EAGAIN)
		{
			return -1;
		}
	}
	
	if(FD_ISSET(m_param->SerSockFD, &fds)) 
	{
		clifd = accept4(m_param->SerSockFD, (struct sockaddr *)&m_param->clt_addr, &socklen, SOCK_NONBLOCK);
		cliSockpara.CliSockfd = clifd;
		CDEBUG(DBG_COLOR_RED, "accept4 success\n");
	}
	/*******/
    rs_memset_s(send_buf, sizeof(send_buf), 0, sizeof(send_buf));
    rs_sprintf_s(send_buf, sizeof(send_buf), "%s\r\n", str.c_str());
    CDEBUG(DBG_COLOR_RED, "writeToCli :[%s]",send_buf);
	pthread_mutex_lock(&mut);
    ret = write(cliSockpara.CliSockfd, send_buf, strlen(send_buf));
	pthread_mutex_unlock(&mut);
    return ret;
}


int UnixSocket_SER::startSer()
{
	m_Listening = SOCK_FALSE;
	flag = 0;
	keeplive_flag = 0;
	pthread_mutex_init(&mut, NULL);
	m_param = (struct unix_sPara *)malloc(sizeof(*m_param));
	if (m_param == NULL)
		return -1;
	rs_memset_s(m_param, sizeof(*m_param), 0, sizeof(*m_param));

    if (strlen(UNIX_DOMAIN) >= sizeof(m_param->clt_addr.sun_path)) 
    {
        free(m_param);
        return -1;
    }

    m_param->SerSockFD = socket(PF_UNIX, SOCK_STREAM, 0);
    if (m_param->SerSockFD < 0) 
    {
        CDEBUG(DBG_COLOR_RED, "create socket error:%d!", errno);
        return -1;
    }
    
    m_param->srv_addr.sun_family = AF_UNIX;  
 
	rs_strcpy_s(m_param->srv_addr.sun_path,sizeof(m_param->srv_addr.sun_path), UNIX_DOMAIN);
	unlink(UNIX_DOMAIN);

    if (bind(m_param->SerSockFD, (struct sockaddr *)&m_param->srv_addr, sizeof(m_param->srv_addr)) < 0) 
    {
        CDEBUG(DBG_COLOR_RED, "bind socket error:%d!", errno);
        close(m_param->SerSockFD);
        unlink(UNIX_DOMAIN);
        return -1;
    }
    
    if (listen(m_param->SerSockFD, BACKLOG) < 0) 
    {
        CDEBUG(DBG_COLOR_RED, "listen socket error:%d!", errno);
        shutdown(m_param->SerSockFD, SHUT_RDWR); 
        close(m_param->SerSockFD);
        unlink(UNIX_DOMAIN);
        return -1;
    }	
	m_Listening = SOCK_TRUE;
	
	CDEBUG(DBG_COLOR_RED, "start logcollect debug_tools ");
	Cmder::system("/mnt/debug_tools &");
	sleep(1);
	
	const hl::json::Value *v = &hl::json::null_value();
	Add_sockTask(*v, NULL,SOCKET_TASK);
	
	return 1;
}

int UnixSocket_SER::stopSer()
{
	pthread_mutex_destroy(&mut);
	if(NULL == m_param)
		return -1;
	pthread_mutex_destroy(&mut);
	unlink(UNIX_DOMAIN);
	if (m_param->SerSockFD >= 0)
		close(m_param->SerSockFD);
	free(m_param);	
	m_param = NULL;
	m_Listening = SOCK_FALSE;
	Alive_flag = 0;
	return 0;
}

bool Alive_time(time_t &t_now,time_t &t_old)
{
	if(0 == t_old)	t_old = time(NULL);
	t_now = time(NULL);
	if(t_now-t_old<0)	t_old = t_now;
	if((t_now-t_old >= 10)) 
	{
		t_old = t_now;
		return true;
	}
	else
	{
		return false;
	}
}

int read_frame(std::string &readframe, int *data_flag)
{
	if(!strlen(readbuf))
    {	
    	CDEBUG(DBG_COLOR_RED, "buffer no data!");
        return -1; 
    }
	char frame_end[] = "\r\n";
	char *pos = NULL;
	char fullframe[ReadBuffer_size] = {0}; 
 	int ret = 0; 

	pos = strstr(readbuf, frame_end);
	if((pos == NULL) && (End == readbuf + readbuf_size))
	{
		CDEBUG(DBG_COLOR_RED, "data over buffer,give up prase!");
		CDEBUG(DBG_COLOR_RED, "data is :%s", readbuf);
		*data_flag = 1;
		memset(readbuf, 0, readbuf_size);
		End = readbuf;
		return -1;
	}
	else if(pos == NULL)
	{
		CDEBUG(DBG_COLOR_RED, "No \r\n,save data!!!\n");
		*data_flag = 1;
		return -1;
	}
	
	pos = pos + 2;
	ret = pos - readbuf; 
	for(int a = 0; a < ret; ++a) 
	{
		fullframe[a] = readbuf[a];
	}
	readframe.append(fullframe);
	CDEBUG(DBG_COLOR_RED, "one frame data :[%s]",readframe.c_str());

	if((ret == readbuf_size) || (End == pos))
	{
		
		memset(readbuf, 0, readbuf_size);
		End = readbuf;
		*data_flag = 1;
		return ret;
	}

	*data_flag = 0;
	memmove_s(readbuf, sizeof(readbuf), pos, End-pos);
	End = readbuf + (End - pos);

	return ret;
}


void printJsonA(const hl::json::Value&in)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    in.Accept(writer);
	std::cout << "\e[1;31m <printJson> " << buffer.GetString() << "\e[0m" << std::endl;
}

int UnixSocket_SER::keeplive(std::string readframe_live)
{
	IpcSysJsonPara::LogCollectParam_t logcollectparam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam);
	 
	int tmp_alivetime = Alive_time(t_now,t_old);
	if((Alive_flag != 6) && (strcmp(readframe_live.c_str(),"\r\n") == 0)) 
	{
		CDEBUG(DBG_COLOR_RED, "Keep alive flag received!");
		Alive_flag = 0;
		return 1;
	}
	else if(tmp_alivetime && (Alive_flag != 6) && (strcmp(readframe_live.c_str(),"\r\n") != 0)) 
	{
		Alive_flag++;
		CDEBUG(DBG_COLOR_RED, "NO Keep alive flag received [%d]",Alive_flag);
	}	
	else if (Alive_flag == 6) 
	{
		logcollectparam.logcollectenable = 0;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam, true);
		close(cliSockpara.CliSockfd); 
		stopSer();
		Alive_flag = 0; 
		CDEBUG(DBG_COLOR_RED, "Finally,NO Keep alive flag received!"); 
	}

	return 0;
}

void UnixSocket_SER::processMsg_OverTime(const hl::json::Value& v, const web::reply_handle_type& handle, UnixSocket_SER::CMD_TYPE pgType)
{
	AutoReply rep(v,handle);
	return rep.SetRespond(0, "Client No Data return!", "operation_failed");
}

void UnixSocket_SER::action_LoguploadConfig(const hl::json::Value& v, const web::reply_handle_type& handle,UnixSocket_SER::CMD_TYPE pgType, const std::string& user_name, const std::string& remoteip, const std::string& sid)
{
	HTTP_API_CALL_DBG
	CDEBUG(DBG_COLOR_RED, "action_LoguploadConfig OK!!\n");
	string Transfer;
	int nValue = 0;
	if(pgType == GET_HTTPAPI_LOG)
	{
		AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);
		ApiNode<bool> ndSshEnable("ssh_switch");	
		ApiNode<bool> ndloguploadEnable("log_collect_enable");
		ApiRangeNode<string> ndUsername("username",0,63);
		ApiRangeNode<string> ndPassword("password",0,63);
		ApiNode<bool> ndPasswordEmpty("password_empty");
		ApiRangeNode<string> ndServeraddress("server_address",0,127);
		ApiObjectNode ndencPwd("base_enc_password");
		ApiRangeNode<string> ndcipher("cipher", 0, 1024);
		ApiRangeNode<int> ndseq("seq", 0, 1000000);
		ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
		ApiObjectNode ndremoteserver("remote_server");
		ApiFixedNode<string, 1> ndDownloadType("download_type", list_of("IPC_Local"), false, 0);
		ApiObjectNode ndChannelItem("CH1");
		ApiObjectNode ndchannelinfo("channel_info");
		ApiNode<bool> ndlogexport("support_ipc_log_export");
		//ApiNode<bool> ndlogdelete("support_ipc_log_delete");
		ApiNode<bool> ndlogpack("support_ipc_log_pack");
		ApiNode<bool> ndP2pStatusSwitch("device_status_report_switch");
		SGVector<string> vIRCutName;
		vIRCutName.clear();
		vIRCutName.push_back("NVR");
		vIRCutName.push_back("SD_Card");
		#if	!defined(_SDK_SC335X_16M_) && !defined(_SDK_SC335X_128M_)
		vIRCutName.push_back("FTP");
		#endif

		ApiFixedNode<string,3> ndlogmode("log_collect_mode");
		
		ndlogmode.AddValue(vIRCutName[0],0);
		ndlogmode.AddValue(vIRCutName[1],1);
		#if	!defined(_SDK_SC335X_16M_) && !defined(_SDK_SC335X_128M_)
		ndlogmode.AddValue(vIRCutName[2],2);	
		#endif
		
		IpcSysJsonPara::LogCollectParam_t logcollectparam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam);

		hl::json::Value objChannelInfo(hl::json::kObjectType);	
		hl::json::Value objChannel(hl::json::kObjectType);
		
		rep.AddMember(ndlogexport, 1);
		rep.AddMember(ndlogpack, 1);
		rep.AddMember(ndSshEnable, MainThread::Instance()->GetSshState());

		IpcSysJsonPara::P2P_ServerParam_t stP2pParam;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2PSERVER, stP2pParam);
		rep.AddMember(ndP2pStatusSwitch, stP2pParam.device_status_switch);
		
		rep.AddMember(ndloguploadEnable, logcollectparam.logcollectenable,&objChannel);
		rep.AddMember(ndlogmode,logcollectparam.logcollectmode,&objChannel);
		
		hl::json::Value remoteserverObj(hl::json::kObjectType);
		Transfer = logcollectparam.username;
		rep.AddMember(ndUsername, Transfer, &remoteserverObj);
		Transfer = "";
		rep.AddMember(ndPassword, Transfer, &remoteserverObj);
		bool f_pwdempty = (strlen(logcollectparam.password) > 0) ? false : true;
		rep.AddMember(ndPasswordEmpty, f_pwdempty, &remoteserverObj);
		Transfer = logcollectparam.server_address;
		rep.AddMember(ndServeraddress, Transfer, &remoteserverObj);
		rep.AddMember(ndremoteserver, remoteserverObj,&objChannel);
					
		rep.AddMember(ndChannelItem, objChannel, &objChannelInfo);		
		rep.AddMember(ndchannelinfo, objChannelInfo);
				
	}
	else if(pgType == SET_HTTPAPI_LOG)
	{
		printJsonA(v);
		IpcSysJsonPara::LogCollectParam_t logcollectparam;
		IpcSysJsonPara::LogCollectParam_t logcollectparamBP;

		IpcSysJsonPara::P2P_ServerParam_t stP2pParam,stP2pParamBP;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2PSERVER, stP2pParam);
		rs_memcpy_s(&stP2pParamBP, sizeof(IpcSysJsonPara::P2P_ServerParam_t), &stP2pParam, sizeof(IpcSysJsonPara::P2P_ServerParam_t));
		
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam);
		rs_memcpy_s(&logcollectparamBP, sizeof(IpcSysJsonPara::LogCollectParam_t), &logcollectparam, sizeof(IpcSysJsonPara::LogCollectParam_t));
		if(v.HasMember("data") && v["data"].IsObject())
		{	
			const hl::json::Value &Vchannel_info = v["data"];
			
			if(Vchannel_info.HasMember("device_status_report_switch") && (Vchannel_info["device_status_report_switch"].IsFalse() || Vchannel_info["device_status_report_switch"].IsTrue()))
			{
				nValue = Vchannel_info["device_status_report_switch"].GetBool();
				if(nValue)
				{
					stP2pParam.device_status_switch = 1;
				}
				else
				{
					stP2pParam.device_status_switch = 0;
				}
			}

			if(Vchannel_info.HasMember("ssh_switch") && (Vchannel_info["ssh_switch"].IsFalse() || Vchannel_info["ssh_switch"].IsTrue()))
			{
				nValue = Vchannel_info["ssh_switch"].GetBool();
				
				OperateSsh(nValue);
				MainThread::Instance()->SetSshState(nValue);
			}

			if(Vchannel_info.HasMember("channel_info") && Vchannel_info["channel_info"].IsObject())
			{
				const hl::json::Value &Vch1 = Vchannel_info["channel_info"];
				if(Vch1.HasMember("CH1") && Vch1["CH1"].IsObject())
				{
					const hl::json::Value &tmp_v = Vch1["CH1"];
					if(tmp_v.HasMember("log_collect_enable") && (tmp_v["log_collect_enable"].IsFalse() || tmp_v["log_collect_enable"].IsTrue()))
					{
						nValue = tmp_v["log_collect_enable"].GetBool();
						if(nValue)
						{
							logcollectparam.logcollectenable = 1;
						}
						else
						{
							logcollectparam.logcollectenable = 0;
						}
					}
					
					if(tmp_v.HasMember("log_collect_mode") && tmp_v["log_collect_mode"].IsString())
					{
						Transfer = tmp_v["log_collect_mode"].GetString();
						if(Transfer == "SD_Card")
						{
							bool isAnyHddStatusOK = false;
							RS_U32 u32HddStatus[MAX_REC_HDD_NUM] = {0};
							CHddManage::Instance()->GetHddState((HDD_STATE_E *)u32HddStatus);
							if(u32HddStatus[0] == HDDS_OK || u32HddStatus[0] == HDDS_FULL)
							{
								isAnyHddStatusOK = true;
							}

							logcollectparam.logcollectmode = 1;
							if(!CHddManage::Instance()->CheckSdCard() || !isAnyHddStatusOK)
							{
								AutoReply rep(v,handle);
								return rep.SetRespond(0, "NO Hdd", "no_hdd");
							}
						}
						else if(Transfer == "FTP")
						{
							logcollectparam.logcollectmode = 2;
						}
						else if(Transfer == "NVR")
						{
							logcollectparam.logcollectmode = 0;
						}
					}
					
					if(tmp_v.HasMember("remote_server") && tmp_v["remote_server"].IsObject())
					{
						const hl::json::Value &basempVal = tmp_v["remote_server"];
						if(basempVal.HasMember("username") && basempVal["username"].IsString())
						{
							Transfer = basempVal["username"].GetString();
							rs_strcpy_s(logcollectparam.username, sizeof(logcollectparam.username), Transfer.c_str());
						}
						
						if(basempVal.HasMember("base_enc_password") && basempVal["base_enc_password"].IsObject())
						{
							const hl::json::Value &cltmpVal = basempVal["base_enc_password"];
							if(cltmpVal.HasMember("cipher") && cltmpVal["cipher"].IsString() && \
							cltmpVal.HasMember("peer_key") && cltmpVal["peer_key"].IsString() && \
							cltmpVal.HasMember("seq") && cltmpVal["seq"].IsInt())
							{
								string out;
								if (RSKeyAgreenment::instance()->translate(cltmpVal["peer_key"].GetString(), cltmpVal["seq"].GetInt(), cltmpVal["cipher"].GetString(), out) && out.size())
								{
									rs_strcpy_s(logcollectparam.password, sizeof(logcollectparam.password), out.c_str());
								}
							}
						}
						if(basempVal.HasMember("password") && basempVal["password"].IsString())
						{
							Transfer = basempVal["password"].GetString();
							if(Transfer.empty())
							{
								rs_memset_s(logcollectparam.password, sizeof(logcollectparam.password), 0, sizeof(logcollectparam.password));
							}
						}
						
						if(basempVal.HasMember("server_address") && basempVal["server_address"].IsString())
						{
							Transfer = basempVal["server_address"].GetString();
							rs_memset_s(logcollectparam.server_address, sizeof(logcollectparam.server_address), 0, sizeof(logcollectparam.server_address));
							rs_memcpy_s(logcollectparam.server_address, sizeof(logcollectparam.server_address), Transfer.c_str(), Transfer.length());
						}
					}					
				}
			}
			if(memcmp(&stP2pParam, &stP2pParamBP, sizeof(IpcSysJsonPara::P2P_ServerParam_t)) != 0)
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2PSERVER, stP2pParam, false);  
			} 
			if(memcmp(&logcollectparam, &logcollectparamBP, sizeof(IpcSysJsonPara::LogCollectParam_t)) != 0)
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam, true);  
			} 
		}	
		
		if((logcollectparam.logcollectenable != logcollectparamBP.logcollectenable) && (logcollectparam.logcollectenable == 1 ))
		{
			startSer();
		}
		else if((logcollectparam.logcollectenable == logcollectparamBP.logcollectenable) && (logcollectparam.logcollectenable == 0 )) 
		{
			AutoReply rep(v,handle);
			return rep.SetRespond(1);
		}		
		
		hl::json::document documen_t;
		documen_t.SetObject();
		hl::json::document::AllocatorType& allocator = documen_t.GetAllocator();
		documen_t.AddMember("msgtype","request",allocator);
		documen_t.AddMember("cmd","logupload_set",allocator);

		const IpcSysJsonPara::NtpParam_t* pstNtpParam = NULL;
		GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
		
		RS_S8 timezonestr[128];
		rs_memset_s(timezonestr, sizeof(timezonestr), 0, sizeof(timezonestr));
		RS_S32 s32TimeZone = 0;
		s32TimeZone = pstNtpParam->TimeZone - 14;
		if (0 != GetTimeZoneStr(s32TimeZone, timezonestr, sizeof(timezonestr)))
		{
			DEBUG("tz parameter err ...");
			return ;
		}
		Transfer = timezonestr;
		documen_t.AddMember("time_zone",Transfer,allocator);

		 
		rapidjson::StringBuffer  buffer_doc;
		rapidjson::Writer<rapidjson::StringBuffer> writer_doc(buffer_doc);
		documen_t.Accept(writer_doc);
		std::string doc_str = buffer_doc.GetString();
		CDEBUG(DBG_COLOR_RED, "write to client == %s\n", doc_str.c_str());
		if(m_Listening == SOCK_TRUE)
		{
			UnixSocket_SER::Instance()->writeToCli(doc_str.c_str()); 
		}
		m_curType = SET_HTTPAPI_LOG;
	}
}

void UnixSocket_SER::action_LoguploadfileConfig(const hl::json::Value& v, const web::reply_handle_type& handle, UnixSocket_SER::CMD_TYPE pgType)
{
	HTTP_API_CALL_DBG
	CDEBUG(DBG_COLOR_RED, "action_LoguploadfileConfig OK");
	AutoReply rep(v,handle);
	ApiRangeNode<string> ndfilename("file_name",1,128);
	ApiRangeNode<string> nddirname("dir_name",1,16);
	ApiRangeNode<string> ndlog_file_data("log_file_data");
	string Transfer;
	string fileName;
	string dirnamestr;
	char dirname[16];
	char file_path[128];
	char rm_file[128];
	struct stat statbuf;
	if(pgType == GET_LOGFILE)
	{
		rep.FindMember(ndfilename,fileName);
		rep.FindMember(nddirname,dirnamestr);
		rep.AddMember(ndfilename,fileName);
		rep.AddMember(nddirname,dirnamestr);
		
		rs_sprintf_s(file_path,sizeof(file_path), "/tmp/%s",fileName.c_str());
		if(access(file_path, F_OK) == 0)
		{	
			CDEBUG(DBG_COLOR_RED, "action_LoguploadfileConfig dirname:[%s] filename:[%s]",dirnamestr.c_str(),fileName.c_str());
			stat(file_path, &statbuf);
			char buff[statbuf.st_size + 1]={0};
			size_t n_read;
			int pos = 0;
			
			FILE *fp;
			fp = fopen(file_path,"rb");
			if(fp==NULL)
			{
				perror("fopen error");
			}
			else
			{
				unsigned int tfree = statbuf.st_size;
				while(pos < tfree){
					if (tfree-pos == 0) break;
					n_read = fread(buff+pos, sizeof(char), tfree-pos, fp);
					pos += n_read;
					if(n_read == 0)
					{
						break;
					}
				}
				fclose(fp);
			}
			
			SharedCArray img1Enc = AiTools::base64Encode(buff, pos);		
			hl::json::Value strbuffData(rapidjson::kStringType);
			strbuffData.SetString(img1Enc.data(), img1Enc.size(), rep.GetDoc().GetAllocator());
			rep.AddMember(ndlog_file_data,strbuffData);
			
			rs_sprintf_s(rm_file,sizeof(rm_file), "rm /tmp/%s -rf",fileName.c_str());
			Cmder::system(rm_file);
			return rep.SetRespond(1);
		}
		else
		{
			CDEBUG(DBG_COLOR_RED, "action_LoguploadfileConfig fileName:[%s] no exit",fileName.c_str());
			return rep.SetRespond(0,"file_name vaule no exit");
		}
	}
	
}

void UnixSocket_SER::action_NowPackUpload(const hl::json::Value& v, const web::reply_handle_type& handle, UnixSocket_SER::CMD_TYPE pgType)
{
	HTTP_API_CALL_DBG
	AutoReply rep(v, handle);
	if(!ApiSessionManage::instanc()->APIRequestInterval())
	{
		return rep.SetRespond(0, "network params are configing!!!", "data_saving_busy");
	}
	else
	{
		hl::json::document documen_t;
		documen_t.SetObject();
		hl::json::document::AllocatorType& allocator = documen_t.GetAllocator();
		documen_t.AddMember("now_uploadflag",1,allocator);
		rapidjson::StringBuffer  buffer_doc;
		rapidjson::Writer<rapidjson::StringBuffer> writer_doc(buffer_doc);
		documen_t.Accept(writer_doc);
		std::string doc_str = buffer_doc.GetString();
		if(m_Listening == SOCK_TRUE)
		{
			UnixSocket_SER::Instance()->writeToCli(doc_str.c_str()); 
		}
		return rep.SetRespond(1);
	}
	
}

void UnixSocket_SER::action_UpdateTimeZone(const hl::json::Value& v, const web::reply_handle_type& handle, UnixSocket_SER::CMD_TYPE pgType)
{
	HTTP_API_CALL_DBG
	string Transfer;
	hl::json::document documen_t;
	documen_t.SetObject();
	hl::json::document::AllocatorType& allocator = documen_t.GetAllocator();

	const IpcSysJsonPara::NtpParam_t* pstNtpParam = NULL;
	GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
	
	RS_S8 timezonestr[128];
    rs_memset_s(timezonestr, sizeof(timezonestr), 0, sizeof(timezonestr));
	RS_S32 s32TimeZone = 0;
    s32TimeZone = pstNtpParam->TimeZone - 14;
    if (0 != GetTimeZoneStr(s32TimeZone, timezonestr, sizeof(timezonestr)))
    {
        DEBUG("tz parameter err ...");
        return ;
    }
	Transfer = timezonestr;
	documen_t.AddMember("time_zone",Transfer,allocator);
	rapidjson::StringBuffer  buffer_doc;
	rapidjson::Writer<rapidjson::StringBuffer> writer_doc(buffer_doc);
	documen_t.Accept(writer_doc);
	std::string doc_str = buffer_doc.GetString();
	if(m_Listening == SOCK_TRUE)
	{
		UnixSocket_SER::Instance()->writeToCli(doc_str.c_str()); 
	}
}

void UnixSocket_SER::processMsg_Logupload_SET(const hl::json::Value& v, const web::reply_handle_type& handle, std::string readframe)
{
	AutoReply rep(v,handle);
	string Key_Transfer;
	string Value_Transfer;
	string Transfer;
	hl::json::document read_doc;
	IpcSysJsonPara::LogCollectParam_t logcollectparam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam);
	read_doc.Parse(readframe);
	if(read_doc.HasMember("result") || read_doc.HasMember("msgtype"))
	{
		for(rapidjson::Value::ConstMemberIterator it = read_doc.MemberBegin(); it != read_doc.MemberEnd(); ++it)
		{
			Key_Transfer = it->name.GetString();
			Value_Transfer = it->value.GetString();
			if(read_doc.HasMember(it->name) && it->value.IsString())
			{
				if(Key_Transfer == "result")
				{
					if(Value_Transfer == "true")
					{	
						CDEBUG(DBG_COLOR_RED, "result:true");
					}
					else
					{
						CDEBUG(DBG_COLOR_RED, "result: false");
						return rep.SetRespond(0,"The request data error!");
					}
				}
			}
			else
			{
				CDEBUG(DBG_COLOR_RED, "result value no string type\n");
				return rep.SetRespond(0,"The request data error!");
			}
		}
	}
	else
	{
		CDEBUG(DBG_COLOR_RED, "result || msg no exist\n");
		return rep.SetRespond(0,"The request data error!");
	}
	
	hl::json::document documen_t;
	documen_t.SetObject();
	hl::json::document::AllocatorType& allocator = documen_t.GetAllocator();
	documen_t.AddMember("log_collect_enable",logcollectparam.logcollectenable,allocator);
	documen_t.AddMember("log_collect_mode",logcollectparam.logcollectmode,allocator);
	if(logcollectparam.logcollectmode == 2)
	{
		Transfer = logcollectparam.username;
		documen_t.AddMember("username",Transfer,allocator);
		Transfer = logcollectparam.password;
		documen_t.AddMember("password",Transfer,allocator);
		Transfer = logcollectparam.server_address;
		documen_t.AddMember("server_address",Transfer,allocator);
	}
	else if(logcollectparam.logcollectmode == 1)
	{
		std::string SDmountpath = EXTEND_MOUNT_DIR;
		documen_t.AddMember("SD_mountpath",SDmountpath,allocator);
	}
	rapidjson::StringBuffer  buffer_doc;
	rapidjson::Writer<rapidjson::StringBuffer> writer_doc(buffer_doc);
	documen_t.Accept(writer_doc);
	std::string doc_str = buffer_doc.GetString();
	if(m_Listening == SOCK_TRUE)
	{
		UnixSocket_SER::Instance()->writeToCli(doc_str.c_str()); 		
	}
	if(logcollectparam.logcollectenable == 0)
	{
		stopSer();
	}
	return rep.SetRespond(1);
}

void UnixSocket_SER::processMsg_Logupload_SET(std::string readframe)
{
	string Key_Transfer;
	string Value_Transfer;
	string Transfer;
	hl::json::document read_doc;
	read_doc.Parse(readframe);
	const IpcSysJsonPara::LogCollectParam_t* logcollectparam = NULL;
	GetStructPtrM(logcollectparam, IpcSysJsonPara::LogCollectParam_t, IpcSysJsonPara::TYPE_LOG_COLLECT);
	if(read_doc.HasMember("result") || read_doc.HasMember("msgtype"))
	{
		for(rapidjson::Value::ConstMemberIterator it = read_doc.MemberBegin(); it != read_doc.MemberEnd(); ++it)
		{
			Key_Transfer = it->name.GetString();
			Value_Transfer = it->value.GetString();
			if(read_doc.HasMember(it->name) && it->value.IsString())
			{
				if(Key_Transfer == "result")
				{
					if(Value_Transfer == "true")
					{	
						CDEBUG(DBG_COLOR_RED, "result:true");
						
					}
					else
					{
						CDEBUG(DBG_COLOR_RED, "result: false");
					}
				}
			}
			else
			{
				CDEBUG(DBG_COLOR_RED, "result value no string type\n");
			}
		}
	}
	else
	{
		CDEBUG(DBG_COLOR_RED, "result || msg no exist\n");
	}
	hl::json::document documen_t;
	documen_t.SetObject();
	hl::json::document::AllocatorType& allocator = documen_t.GetAllocator();
	documen_t.AddMember("log_collect_enable",logcollectparam->logcollectenable,allocator);
	documen_t.AddMember("log_collect_mode",logcollectparam->logcollectmode,allocator);
	if(logcollectparam->logcollectmode == 2)
	{
		Transfer = logcollectparam->username;
		documen_t.AddMember("username",Transfer,allocator);
		Transfer = logcollectparam->password;
		documen_t.AddMember("password",Transfer,allocator);
		Transfer = logcollectparam->server_address;
		documen_t.AddMember("server_address",Transfer,allocator);
	}
	else if(logcollectparam->logcollectmode == 1)
	{
		std::string SDmountpath = EXTEND_MOUNT_DIR;
		documen_t.AddMember("SD_mountpath",SDmountpath,allocator);
	}
	rapidjson::StringBuffer  buffer_doc;
	rapidjson::Writer<rapidjson::StringBuffer> writer_doc(buffer_doc);
	documen_t.Accept(writer_doc);
	std::string doc_str = buffer_doc.GetString();
	if(m_Listening == SOCK_TRUE)
	{
		UnixSocket_SER::Instance()->writeToCli(doc_str.c_str()); 		
	}
	sleep(1);
	g_First_online = 0;
}

int UnixSocket_SER::processframedata(Task *t, std::string readframe, int& flag)
{
	msgTask *pTask = (msgTask *)t;
	MsgTask *pTask_V1 = (MsgTask *)t;
	std::string get_msg_type;

	if(keeplive(readframe) == 1) 
	{
		keeplive_flag = 1;
		return 0;
	}
	else
	{
		hl::json::document read_doc;
		read_doc.Parse(readframe);
		if(read_doc.HasParseError())
		{
			CDEBUG(DBG_COLOR_RED, "parse error!");
			return -1;
		}

		if(read_doc.HasMember("msgtype") && read_doc["msgtype"].IsString())
		{
			get_msg_type = read_doc["msgtype"].GetString();
		}

		if(get_msg_type == "respond")
		{
			
			
			if(m_curType != pTask->Type)
			{
				flag = 0;
				CDEBUG(DBG_COLOR_RED, "processframedata error!");
				return 0;
			}
			switch(pTask->Type)
			{	
				case SET_HTTPAPI_LOG:
					processMsg_Logupload_SET(pTask->sV.access(), pTask->taskHandle, readframe);
					m_curType = MAX_TASK;
					break;
				default:
					if(g_First_online)
					{
						processMsg_Logupload_SET(readframe);
						CDEBUG(DBG_COLOR_RED, "First_online OK");
					}
					if(checksd == 1)
					{
						IpcSysJsonPara::LogCollectParam_t logcollectparam;
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam);
						logcollectparam.logcollectenable = 0;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam, true);
						
						CDEBUG(DBG_COLOR_RED, "No SdCardm, notify close debug_tools\n!");
						hl::json::document documen_t;
						documen_t.SetObject();
						hl::json::document::AllocatorType& allocator = documen_t.GetAllocator();
						documen_t.AddMember("log_collect_enable",logcollectparam.logcollectenable,allocator);
						rapidjson::StringBuffer  buffer_doc;
						rapidjson::Writer<rapidjson::StringBuffer> writer_doc(buffer_doc);
						documen_t.Accept(writer_doc);
						std::string doc_str = buffer_doc.GetString();
						if(m_Listening == SOCK_TRUE)
						{
							UnixSocket_SER::Instance()->writeToCli(doc_str.c_str()); 		
						}
						stopSer();
						checksd = 0;
					}
					break;		
			}
		}
		else if(get_msg_type == "request")
		{
			if((read_doc.HasMember("file_name") && read_doc["file_name"].IsString()) || (read_doc.HasMember("dir_name") && read_doc["dir_name"].IsString()))
			{
				std::string cmdstr = read_doc["file_name"].GetString();
				std::string cmdstrdate = read_doc["dir_name"].GetString();
				if(filenameBP != cmdstr)
				{
					
					CDEBUG(DBG_COLOR_RED, "WriteAlarmIntoList file_name[%s] dir_name[%s]\n",cmdstr.c_str(),cmdstrdate.c_str());
					ALARM_INFO_S stAlarmInfo {};
                    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
				    stAlarmInfo.AlarmType = LOG_COLLECTION_E;
					rs_strncpy_s(stAlarmInfo.LogCollectionAlarm.filename, sizeof(stAlarmInfo.LogCollectionAlarm.filename), cmdstr.c_str(), cmdstr.size());
					rs_strncpy_s(stAlarmInfo.LogCollectionAlarm.date, sizeof(stAlarmInfo.LogCollectionAlarm.date), cmdstrdate.c_str(), cmdstrdate.size());
					newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
					filenameBP = cmdstr;
				}
				else
				{
					CDEBUG(DBG_COLOR_RED, "WriteAlarmIntoList file_name[%s] dir_name[%s]\n",cmdstr.c_str(),cmdstrdate.c_str());
					CDEBUG(DBG_COLOR_RED, "The log file name is the same as the previous time, No WriteAlarmIntoList");
				}
				
			}
		}

		flag = 1;
	}
	return 0;
}

int UnixSocket_SER::comm_processmsg(Task *t)
{
	
	int ret_read = 0;
	int timeout = 10; 
	if(m_Listening == SOCK_TRUE)
	{
		ret_read = readFromCli();
		if(ret_read > 0) 
		{
			int data_flag =0;
			int ret =0;
			while(m_Listening == SOCK_TRUE)
			{
				if(data_flag == 1)
				{
					CDEBUG(DBG_COLOR_RED, "readFromClt get data handle over!\n");
					break;
				}

				std::string readframe;
				readframe.clear();
				ret = read_frame(readframe, &data_flag);
				if(ret == -1)
				{
					break;
				}
				
				processframedata(t, readframe, flag);		
				if(flag)
				{
					flag = 0;
					CDEBUG(DBG_COLOR_RED, "API data ok\n");
					continue;
				}
				else
				{
					sleep(1);
					timeout--;
					CDEBUG(DBG_COLOR_RED, "processMsg_OverTime timeout:[%d]\n",timeout);
					if(data_flag == 1)
					{
						ret_read = readFromCli();
						data_flag = 0;
						CDEBUG(DBG_COLOR_RED, "processMsg_OverTime readFromCli:[%d]\n",ret_read);
					}
					if(0 >= timeout)
					{
						m_curType = MAX_TASK;
						msgTask *pTask = (msgTask *)t;
						processMsg_OverTime(pTask->sV.access(), pTask->taskHandle, pTask->Type);
						timeout = 10;
						//continue;
						break;
					}
						
				}
			}
		}
	}
	
	return 0;
}

int UnixSocket_SER::comm_processmsg_keeplive(Task *t)
{
	
	int ret_read = 0;
	string Transfer;
	const IpcSysJsonPara::LogCollectParam_t *logcollectparam = NULL;
	GetStructPtrM(logcollectparam, IpcSysJsonPara::LogCollectParam_t, IpcSysJsonPara::TYPE_LOG_COLLECT);
	if(m_Listening == SOCK_TRUE)
	{
		if(g_First_online)
		{
			hl::json::document documen_t;
			documen_t.SetObject();
			hl::json::document::AllocatorType& allocator = documen_t.GetAllocator();
			documen_t.AddMember("msgtype","request",allocator);
			documen_t.AddMember("cmd","logupload_set",allocator);

			const IpcSysJsonPara::NtpParam_t* pstNtpParam = NULL;
			GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
			
			RS_S8 timezonestr[128];
			rs_memset_s(timezonestr, sizeof(timezonestr), 0, sizeof(timezonestr));
			RS_S32 s32TimeZone = 0;
			s32TimeZone = pstNtpParam->TimeZone - 14;
			if (0 != GetTimeZoneStr(s32TimeZone, timezonestr, sizeof(timezonestr)))
			{
				DEBUG("tz parameter err ...");
				return -1;
			}
			Transfer = timezonestr;
			documen_t.AddMember("time_zone",Transfer,allocator);

			rapidjson::StringBuffer  buffer_doc;
			rapidjson::Writer<rapidjson::StringBuffer> writer_doc(buffer_doc);
			documen_t.Accept(writer_doc);
			std::string doc_str = buffer_doc.GetString();
			UnixSocket_SER::Instance()->writeToCli(doc_str.c_str());
			CDEBUG(DBG_COLOR_RED, "writeToCli first online\n!");
			sleep(1);	
		}
		 
		if(logcollectparam->logcollectmode == 1)
		{
			bool isAnyHddStatusOK = false;
			RS_U32 u32HddStatus[MAX_REC_HDD_NUM] = {0};
			CHddManage::Instance()->GetHddState((HDD_STATE_E *)u32HddStatus);
			if(u32HddStatus[0] == HDDS_OK || u32HddStatus[0] == HDDS_FULL)
			{
				isAnyHddStatusOK = true;
			}
			
			if(!CHddManage::Instance()->CheckSdCard() || !isAnyHddStatusOK) 
			{ 
				hl::json::document documen_t;
				documen_t.SetObject();
				hl::json::document::AllocatorType& allocator = documen_t.GetAllocator();
				documen_t.AddMember("msgtype","request",allocator);
				documen_t.AddMember("cmd","logupload_set",allocator);

				const IpcSysJsonPara::NtpParam_t* pstNtpParam = NULL;
				GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
				
				RS_S8 timezonestr[128];
				rs_memset_s(timezonestr, sizeof(timezonestr), 0, sizeof(timezonestr));
				RS_S32 s32TimeZone = 0;
				s32TimeZone = pstNtpParam->TimeZone - 14;
				if (0 != GetTimeZoneStr(s32TimeZone, timezonestr, sizeof(timezonestr)))
				{
					DEBUG("tz parameter err ...");
					return -1;
				}
				Transfer = timezonestr;
				documen_t.AddMember("time_zone",Transfer,allocator);

				rapidjson::StringBuffer  buffer_doc;
				rapidjson::Writer<rapidjson::StringBuffer> writer_doc(buffer_doc);
				documen_t.Accept(writer_doc);
				std::string doc_str = buffer_doc.GetString();
				UnixSocket_SER::Instance()->writeToCli(doc_str.c_str());
				CDEBUG(DBG_COLOR_RED, "No SdCard，close logcollection\n!");
				sleep(1);	
				checksd = 1;
			}
		}
		
		ret_read = readFromCli();
	
		if(ret_read > 0)
		{
			int data_flag =0;
			int ret =0;
			while(m_Listening == SOCK_TRUE)
			{
				if(data_flag == 1)
				{
					CDEBUG(DBG_COLOR_RED, "readFromClt get data handle over!\n");
					break;
				}
				
				std::string readframe;
				readframe.clear();
				ret = read_frame(readframe, &data_flag);
				if(ret == -1)
				{
					break;
				}
				
				processframedata(t, readframe, keeplive_flag);
				if(keeplive_flag == 1)
				{
					keeplive_flag = 0;
					continue;
				}
			}
			return ret_read;
		}
	}
	return 0;
}


void UnixSocket_SER::Add_sockTask(const hl::json::shared_value v, const web::reply_handle_type& handle,  UnixSocket_SER::CMD_TYPE pgType)
{
	 msgTask* pMsgTask = new msgTask();
	 pMsgTask->sV = v;
	 pMsgTask->taskHandle = handle;
	 pMsgTask->Type = pgType;
	 addTask(pMsgTask);
}

void UnixSocket_SER::Add_sockTask(const hl::json::shared_value v, const web::reply_handle_type& handle,  UnixSocket_SER::CMD_TYPE pgType,const std::string& user_name, const std::string& remoteip, const std::string& sid)
{
	 MsgTask* pMsgTask = new MsgTask();
	 pMsgTask->sV = v;
	 pMsgTask->taskHandle = handle;
	 pMsgTask->Type = pgType;
	 pMsgTask->user_name = user_name;
	 pMsgTask->remoteip = remoteip;
 	 pMsgTask->sid = sid;
	 addTask(pMsgTask);
}


int UnixSocket_SER::processTask(Task *t)
{
	msgTask *pTask = (msgTask *)t;
	MsgTask *pTask_v1 = (MsgTask *)t;

	const IpcSysJsonPara::LogCollectParam_t* logcollectparam = NULL;
	GetStructPtrM(logcollectparam, IpcSysJsonPara::LogCollectParam_t, IpcSysJsonPara::TYPE_LOG_COLLECT);
	switch(pTask->Type)
	{	
		case GET_HTTPAPI_LOG:
			action_LoguploadConfig(pTask_v1->sV.access(), pTask_v1->taskHandle, pTask_v1->Type,pTask_v1->user_name, pTask_v1->remoteip, pTask_v1->sid);
			break;
		case SET_HTTPAPI_LOG:
			action_LoguploadConfig(pTask_v1->sV.access(), pTask_v1->taskHandle, pTask_v1->Type,pTask_v1->user_name, pTask_v1->remoteip, pTask_v1->sid);
			comm_processmsg(t);
			break;
		case GET_LOGFILE:
			action_LoguploadfileConfig(pTask->sV.access(), pTask->taskHandle, pTask->Type);
			break;
		case GET_LOGUPLOAD:
			action_NowPackUpload(pTask->sV.access(), pTask->taskHandle, pTask->Type);
			break;
		case SET_UpdateTimeZone:
			action_UpdateTimeZone(pTask->sV.access(), pTask->taskHandle, pTask->Type);
			break;
		case SOCKET_TASK:
		default:
			if(logcollectparam->logcollectenable)
			{
				m_curType = SOCKET_TASK;
				comm_processmsg_keeplive(t);
				const hl::json::Value *v = &hl::json::null_value();
				Add_sockTask(*v, NULL,SOCKET_TASK);
			}
			break;		
	}
	return true;
}
 