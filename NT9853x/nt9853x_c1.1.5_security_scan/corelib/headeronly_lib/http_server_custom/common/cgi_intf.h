#ifndef __cgi_intf_h__
#define __cgi_intf_h__
#include <string>


typedef enum 
{
	RSCGI_DEV_IPC = 0,
	RSCGI_DEV_DVR,
	RSCGI_DEV_NVR_HYDVR
}RS_CGI_DEVTYPE_E;

typedef struct _cgi_param_
{
	int mediaport;
	int uiversion;//ui 1.0, 2.0, 3.0, 3.1 ui5.0-50
	unsigned long long devtype;
	char lang_strs[256];
	char cur_lang[32];
	char custom_str[32];
	char interfaceName[36];
	char puredvrflag;
	char sdflag;
	char logo[32];
	char firstloginflag;
	char serverid[32];
}cgi_param_s;

typedef struct _newcgi_param_
{
	int mediaport;
	int uiversion;//ui 1.0, 2.0, 3.0, 3.1 ui5.0-50
	unsigned long long devtype;
	char lang_strs[256];
	char cur_lang[32];
	int custom_str;
	char interfaceName[36];
	char puredvrflag;
	char sdflag;
	int logo;
	char firstloginflag;
	char serverid[32];
	int mediaportEx;	// export mediaport
	unsigned char localip[32];	// local ip
	unsigned char wifiip[32];	// wifi ip
	char useInfaceName;// 1 use , 0 not use
    unsigned char pppoeip[32];	// pppoe ip
    unsigned char localipv6[64];	// local ipv6
}newcgi_param_s;


namespace mini_http
{
	RS_CGI_DEVTYPE_E GetDevType();
	void get_cgi_param(cgi_param_s &param);
	void get_newcgi_param(newcgi_param_s &param);
	bool IsFirstLogin();

	int get_local_time(char* pOutTime);
	void getCgiXml(std::string &st);

	void getNewCgiXml(std::string &st);
}

#endif // __cgi_http_h__
