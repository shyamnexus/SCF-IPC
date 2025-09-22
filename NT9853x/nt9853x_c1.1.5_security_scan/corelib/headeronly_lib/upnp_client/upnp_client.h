#ifndef __UPNP_CLIENT_H__
#define __UPNP_CLIENT_H__
#include <iostream>
#include <map>
#include <hl/strand.h>
using namespace std;

/* UpnpDiscovParam */
typedef struct
{
    char device_ip[32];
    char sn[32];
    char name[64]; //NVR DeviceName[36]
    unsigned short web_port;
    const char *url;
    const char *flag;
    const char *manufacturer;
    unsigned short port;
}UpnpDiscovParam_t;

namespace upnp_client_name_spec
{
#define UPNP_MAX_MULTI_COUNT 3
#define UPNP_MIN_MULTI_COUNT 1
#define RSUPNP_HANDLE_BUFF_SIZE 8192
#define PRINT_UPNP_CLIENT(pszModeName, pszFmt, ...) \
    fprintf(stderr, " [%s]F:%s, L:%d " pszFmt, pszModeName, __func__, __LINE__,  ##__VA_ARGS__)

#define DBG_UPNP 9
#define DLEVE_DBG 7
#define  DLEVE_ERR      6
#if (DBG_UPNP == 0)
#define DBG_UPNP_PRINT(Level, pszFmt, ...)
#else
#define DBG_UPNP_PRINT(Level, pszFmt, ...)\
do\
{\
	if (DBG_UPNP >= Level)\
	{\
		PRINT_UPNP_CLIENT("UPNP_CLIENT", pszFmt, ##__VA_ARGS__);\
	}\
}\
while(0)

#endif
	typedef enum
	{
		ADD_PORT_E = 0,
		DEL_PORT_E,
		GET_CTR_RUL_E,
		GET_IP_E,
		UDP_RECV_E
	}UPNP_OPT_E;

	/*****************
	@ opt :
	0 add map,1 del map , 3 get extern ip
	@ protmaps:
	map port;
	@ estring:
	200 success indicate ok,others are reasons for fail
	******************/
	typedef hl::strand::callback<void(const string& estring, map<string, string>& portmaps, UPNP_OPT_E opt)> RetCB_F;
	typedef hl::strand::callback<void(const string &ip, const string &port, const string &lc,const string &interIp, const string &resp)> cb_func_t;

	void startUpnpServer(const map<std::string, std::string>& maps, RetCB_F retCB, const string& eths, int sec);
	void stopUpnpServer();
	void UpdatePortMaps(const map<std::string, std::string>& newMaps, const map<std::string, std::string>& delMaps);
    void startUpnpDiscover(const UpnpDiscovParam_t &upt);
    void stopUpnpDiscover();
	void startUpnpSearch(const cb_func_t &cb);
}
#endif