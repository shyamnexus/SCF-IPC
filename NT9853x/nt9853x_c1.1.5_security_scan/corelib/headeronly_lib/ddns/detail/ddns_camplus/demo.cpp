#pragma comment(lib, "libssl.lib")
#pragma comment(lib, "libcrypto.lib")

#include <hl/version_check/boost_impl.h>
#include "ddns_camplus.h"

static void noip_ddns_callback(ddns_noip::update_result r)
{
	DDNS_CAMPLUS_NOIP_DBG("update result %s\n", r == ddns_noip::update_result::succes ? "succse" : (r == ddns_noip::update_result::badauth ? "badauth" : "false"));
}

// https://abc@gmail.com:1234@ddnsipcam.com/ddns/update?hostname=tsaiwenchi&myip=192.168.3.81&&extip=59.124.49.26&extport=8088&mac=000ffc310022

int main()
{
	ddns_noip::noip_ddns_param ldp;
	ldp.callback = noip_ddns_callback;
	ldp.password = "6939YZ.0";
	ldp.hostname = "yangzhen11.ddns.net";
	ldp.username = "1477086970@qq.com";
	ldp.IPaddr = "172.16.8.31";
	//ldp.password = "tj7072588";
	//ldp.hostname = "camplus.ddns.net";
	//ldp.username = "camplusyou@gmail.com";
	ldp.time_out = 60;

	std::shared_ptr<ddns_noip::updater> s_ddns_noip = std::make_shared<ddns_noip::updater>(ldp);
	s_ddns_noip->start();

	int i;
	std::cin >> i;
}
