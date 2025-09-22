#ifndef __SSDP_HTTP_SERVER_H__
#define __SSDP_HTTP_SERVER_H__
#include <http_server_custom/Control4/detail/Sddp.h>
#include <http_server_custom/common/RSIPCProtocol.h>
#include <http_server_custom/common/http_intf.h>

#include <web/login/login.h>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <hl/net_driver.h>
typedef struct _Control4devicedvrInfo
{
	char product_name[64];
	char primary_proxy[128];
	char proxies[256];
	char manufacturer[128];
	char model[128];
	char driver[128];
	int  max_age;
	char reserve[4];
}Control4deviceInfo;

typedef struct
{
	char  UserName[32];     //userName
	char  PassWd[32];       //password
	int MessageType;      //Request http api:Web_DeviceStatus_e, Web_PtzCtrl_e.....
}Control4_AuthorParam_t;


namespace Control_http_service
{
	int Control4GetDevInfo(Control4deviceInfo* pstDevInfo, int iLocalUserID);
	int Control4CgiConfig(std::string& opertortype);
	char Control4LoginConfig(Control4_AuthorParam_t* Author);
}

#include <http_server_custom/Control4/detail/SddpServer.h>

namespace hl
{
	namespace http_server_custom
	{
		const char DAEMON_NAME[] = "sddpd";
		const char CONFIG_FILE[] = "./sddpd.conf";
		volatile int& identify_signal();
		volatile int& termination_signal();
		char* config_file();
		struct ssdp_Service_tag;
		typedef ho::net_service2<ssdp_Service_tag> ssdp_service;

		struct ssdpservice :public boost::enable_shared_from_this<ssdpservice>
		{
			bool Is_check_status;
			boost::asio::steady_timer check_timer;
			ssdpservice();
			~ssdpservice();
			int check_ssdpservice_process();
			void Start_timer();
			void on_timer();
		};

		void Control4_ssdp_handel_internal();
		void* Control4_ssdp_handel(void* arg);
		int Control4_ssdp(void);
		void Control4SavepParam(const std::string& s, std::map<std::string, std::string>& parambuf, const std::string& c);
		void Control4SplitpParam(const std::string& querystr, std::map<std::string, std::string>& parambuf);
		int base64_64_to_bits(char* out, const char* in);
		int Control4ParseClientBase(const char* AuthorData, char* pUsername, char* pPasswd);
		int Control4ParseClientDigest(const char* msgbuf, Digest_Auth_t* pDigestInfo);
		int Control4LoginProcess(const boost::shared_ptr<web::api_req_info>& req, const web::reply_handle_type& reply_handle);
		void register_Control4_service(bool is_internal);
		void Control4_cgi_handler(const boost::shared_ptr<web::api_req_info>& req, const web::reply_handle_type& reply_handle);
		///////////////////////////////////////
			// Function Prototypes
			///////////////////////////////////////
		int HandleArgs(int argc, char* argv[], const SDDPHandle handle);
		void SignalHandler(int iSignal);
		void daemonize();
		void PrintUsage(int argc, char* argv[]);
		int ReadSddpConfig(const SDDPHandle handle, const char* configFile);
		char* trimRight(char* str, char* end);
		char* skipWhitespace(char* str);
	}
}
#endif