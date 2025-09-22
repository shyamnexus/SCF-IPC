#pragma once

#include <hl/net_driver.h>
//#include "upnp_intf.h"
#include <upnp_client/upnp_client.h>
#include "bitoperation.h"

typedef enum
{
    RUSE_WEB_PORT,
    RUSE_CLIENT_PORT,
    RUSE_HTTPS_PORT,
    RUSE_RTSP_PORT,

    RUSE_BOTTON,
}RSIPC_UPnP_STATUS_E;

class Intf_UPnP
{
public:
	static Intf_UPnP* Instance() { static Intf_UPnP s_obj; return &s_obj; }

    void startUpnpServer();
    void stopUpnpServer();
    void startUpnpDiscover();
    void stopUpnpDiscover();

    unsigned short checkExternClientPort() { return m_u16ClientPortEx; }
    unsigned short checkExternWebPort() { return m_u16WebPortEx; }
    unsigned short checkExternHttpsPort() { return m_u16httpsPortEx; }
    unsigned short checkExternRtspPort() { return m_u16RtspPortEx; }
    unsigned char checkExternPortVaild(RSIPC_UPnP_STATUS_E enType) { return CHK_BIT_SHORT(&m_u16UPnPMapStatus, enType); }
    std::string& checkExternIPAdrress() { return m_sExternIPAddr; }

public:
    Intf_UPnP();
    ~Intf_UPnP() {}

private:
    void new_upnp_funcs_cb(const std::string &estring, const std::map<std::string, std::string> &portmaps, upnp_client_name_spec::UPNP_OPT_E opt);

private:
	unsigned short  m_u16ClientPortEx;	/* upnp mapping client port to outside */
	unsigned short  m_u16WebPortEx;
	unsigned short  m_u16httpsPortEx;
	unsigned short  m_u16RtspPortEx;
	std::string     m_sExternIPAddr;
	unsigned short  m_u16UPnPMapStatus;	/* according ot RSIPC_UPnP_STATUS_E */

};

