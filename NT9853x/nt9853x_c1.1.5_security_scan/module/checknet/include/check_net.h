#pragma once

#include "commontype.h"
#include "commonthread.h"
#include <queue>

#if defined(__PLATFORM_NT9856X__)
#define CHECK_ETH0_DHCP_ORDER "rm /tmp/dhcp_eth0 -fr; ps | grep \"/sbin/udhcpc -i eth0\" | grep -v grep >> /dev/null;fg=$?;if [ 0 -eq ${fg} ]; then echo ${fg} > /tmp/dhcp_eth0; fi"
#define CHECK_WLAN0_DHCP_ORDER "rm /tmp/dhcp_wlan0 -fr; ps | grep \"/sbin/udhcpc -i wlan0\" | grep -v grep >> /dev/null;fg=$?;if [ 0 -eq ${fg} ]; then echo ${fg} > /tmp/dhcp_wlan0; fi"
#define GET_ETH0_DHCP_PID_ORDER "ps | grep \"/sbin/udhcpc -i eth0\" | grep -v grep | awk '{printf $1}' > /tmp/eth0_dhcp_pid"
#define GET_WLAN0_DHCP_PID_ORDER "ps | grep \"/sbin/udhcpc -i wlan0\" | grep -v grep | awk '{printf $1}' > /tmp/wlan0_dhcp_pid"
#else
#define CHECK_ETH0_DHCP_ORDER "rm /tmp/dhcp_eth0 -fr; ps -ef | grep \"/sbin/udhcpc -i eth0\" | grep -v grep >> /dev/null;fg=$?;if [ 0 -eq ${fg} ]; then echo ${fg} > /tmp/dhcp_eth0; fi"
#define CHECK_WLAN0_DHCP_ORDER "rm /tmp/dhcp_wlan0 -fr; ps -ef | grep \"/sbin/udhcpc -i wlan0\" | grep -v grep >> /dev/null;fg=$?;if [ 0 -eq ${fg} ]; then echo ${fg} > /tmp/dhcp_wlan0; fi"
#define GET_ETH0_DHCP_PID_ORDER "ps -ef | grep \"/sbin/udhcpc -i eth0\" | grep -v grep | awk '{printf $1}' > /tmp/eth0_dhcp_pid"
#define GET_WLAN0_DHCP_PID_ORDER "ps -ef | grep \"/sbin/udhcpc -i wlan0\" | grep -v grep | awk '{printf $1}' > /tmp/wlan0_dhcp_pid"
#endif

typedef enum _check_state_e_
{
	INITAL = 0,
	NORMAL,
	OFFLINE,
	CHECK_PPPOE,
	CONNECT_PPPOE,
	CONNECT_WIFI,
	CONNECTING_WIFI,
	ERROR,
	NET_STATE_MAX
}CheckState_E;

class CheckNet
{

public:
	enum ChkNetLib_Em
	{
		CHKNETLIB_normal = 0,
		CHKNETLIB_except_01,
		CHKNETLIB_max
	};
	static CheckNet* Instance() { static CheckNet s_obj; return &s_obj; }

	RS_BOOL InitCheckNet();
    RS_VOID CheckNetLibUserslimit();
    RS_U8 GetEthernetStatus() { return m_u8NetBreak; }
    RS_U8 GetPPPOEStatus() { return m_u8PPPOENetBreak; }
	bool GetNetStateString(CheckState_E stidx, std::string& stmStr);
	RS_U8 GetCheckNetState() { return m_CheckNetState; }
	
	#ifdef _SUPPORT_NETWORK_WIFI_
    RS_U8 GetWlanIpConflictStatus() { return m_u8Wlan0IpPusable; }
	#endif

	void ModifyCheckNetState(CheckState_E state);
	void PushDhcpCmdQueue(std::string cmd);
	void ExecuteDhcpCmd();
	
	CheckState_E m_CheckNetState;
	pthread_mutex_t    m_StateChangeLock;
private:
	CheckNet();
	~CheckNet();


private:
	static RS_VOID *CheckNetStateThread(RS_VOID *para);
	

    RS_U8 m_u8NetBreak;                                         /* eth0: 1 --> normal ;;; 0 --> offline */
    RS_U8 m_u8IpPusable;                                        /* eth0: 1 --> ippusable ;;; 0 --> normal */

	RS_U8 m_u8PPPOENetBreak;									/* ppp0: 1 --> offline ;;; 0 --> normal */

	#ifdef _SUPPORT_NETWORK_WIFI_
    RS_U8 m_u8Wlan0NetBreak;                                    /* wlan0: 1 --> offline ;;; 0 --> normal */
    RS_U8 m_u8Wlan0IpPusable;                                   /* wlan0: 1 --> ippusable ;;; 0 --> normal */
	#endif
	
	RS_U8 m_u8CheckPeriod;
	ChkNetLib_Em m_NetLib_chkState;
	unsigned int m_NetLib_trys;
	unsigned int m_NetLib_userMax;
	modCommon::Mutex m_quelock;
	std::queue<std::string> queDhcpCmd;
};



