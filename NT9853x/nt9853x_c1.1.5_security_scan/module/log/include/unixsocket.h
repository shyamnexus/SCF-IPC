#ifndef __UNIXSOCKET__H__
#define __UNIXSOCKET__H__
#include <string>
#include "commonfunc.h"
#include <hl/certificate_manager.h>
#include <web/login/login.h>
#include "autoreply.h"
#include "rskeyagreement.h"
#include "upgrade.h"


#define BACKLOG 5 // ��������
#define UNIX_DOMAIN "/tmp/unix.socket"


class UnixSocket_SER : TaskQueue
{
public:
	UnixSocket_SER(): TaskQueue(MAX_CHN_NUM * 20){}
	static UnixSocket_SER* Instance() { static UnixSocket_SER s_stress;return &s_stress; }

    enum CMD_TYPE
    {
		SET_HTTPAPI_LOG,
		GET_HTTPAPI_LOG,
		GET_LOGFILE,
		GET_LOGUPLOAD,
        SOCKET_TASK,			//���� socket ����
		SET_UpdateTimeZone,
        MAX_TASK,		
    };

    enum SOCK_STATE
    {
        SOCK_FALSE = 0,		
        SOCK_TRUE,		//����������	
        SOCK_MAX,		
    };

	struct unix_sPara 
    {
		int SerSockFD;
		struct sockaddr_un srv_addr;
		struct sockaddr_un clt_addr;
	};

	struct unit_client_t 
	{
		int CliSockfd;
	};


	//�������� 
	void Add_sockTask(const hl::json::shared_value v, const web::reply_handle_type& handle,  UnixSocket_SER::CMD_TYPE pgType,const std::string& user_name, const std::string& remoteip, const std::string& sid);
	
	void Add_sockTask(const hl::json::shared_value v, const web::reply_handle_type& handle, CMD_TYPE type);

public:

	//�������� �����������ȴ��ͻ�������
	int startSer();

	//�رշ���
	int stopSer();

	//WEB���ò������������͸��ͻ��� �Լ���ӦWEB
	int keeplive(std::string readframe);

	//д���ͻ���
	int writeToCli(std::string str);

	//�ӿͻ��˶�ȡ
	int readFromCli();
	void action_LoguploadConfig(const hl::json::Value& v, const web::reply_handle_type& handle, UnixSocket_SER::CMD_TYPE pgType,const std::string& user_name, const std::string& remoteip, const std::string& sid);
	void action_LoguploadfileConfig(const hl::json::Value& v, const web::reply_handle_type& handle, UnixSocket_SER::CMD_TYPE pgType);
	void action_NowPackUpload(const hl::json::Value& v, const web::reply_handle_type& handle, UnixSocket_SER::CMD_TYPE pgType);
	void action_UpdateTimeZone(const hl::json::Value& v, const web::reply_handle_type& handle, UnixSocket_SER::CMD_TYPE pgType);
	void processMsg_Logupload_SET(const hl::json::Value& v, const web::reply_handle_type& handle, std::string readframe);
	void processMsg_Logupload_SET(std::string readframe);

    struct msgTask : public Task 
    {
        CMD_TYPE Type;			
		hl::json::shared_value sV;
		web::reply_handle_type taskHandle;
        //std::string Msg;
    };
		struct MsgTask : public Task 
    {
        CMD_TYPE Type;			
		hl::json::shared_value sV;
		web::reply_handle_type taskHandle;
		std::string user_name;
        std::string remoteip;
        std::string sid;
    };
private:

	int processframedata(Task *t, std::string readframe, int& flag);
	int comm_processmsg(Task *t);
	int comm_processmsg_keeplive(Task *t);
	void processMsg_OverTime(const hl::json::Value& v, const web::reply_handle_type& handle, UnixSocket_SER::CMD_TYPE pgType);
    int processTask(Task *t);
    const char *threadName() const { return "UnixSocketSER"; }

	CMD_TYPE m_curType;

	int flag;
	int keeplive_flag;
	int checksd;

	struct unix_sPara *m_param;
	unit_client_t cliSockpara;
	fd_set fds;
    struct timeval tv;
	SOCK_STATE m_Listening;		//�Ƿ����ڼ����ͻ��� 
	pthread_mutex_t mut;
	std::string filenameBP;

};
int read_frame(std::string &readframe, int *data_flag);
bool Alive_time(time_t &t_now,time_t &t_old);
void printJsonA(const hl::json::Value&in);



#endif 
