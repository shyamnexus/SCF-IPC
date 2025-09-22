#pragma comment(lib, "libssl.lib")
#pragma comment(lib, "libcrypto.lib")

#include <hl/version_check/boost_impl.h>
#include <hl/version_check/openssl_impl.h>
#include "lilin_ddns.h"

static void lilin_ddns_callback(const std::string& r)
{
	LLDDNS_DBG("result %1%", r);
}

// https://abc@gmail.com:1234@ddnsipcam.com/ddns/update?hostname=tsaiwenchi&myip=192.168.3.81&&extip=59.124.49.26&extport=8088&mac=000ffc310022

int main()
{
	ddns::lilin_ddns_param ldp;
	ldp.callback = lilin_ddns_callback;
	ldp.account = "abc@gmail.com";
	ldp.password = "1234";
	ldp.hostname = "tsaiwenchii";
	ldp.local_ip = "192.168.3.81";
	ldp.extern_ip = "59.124.49.27";
	ldp.extern_port = 80;
	ldp.is_cacert_pem = false;
	ldp.cacert_pem_path = "cacert.pem";
	ldp.time_out = 60;
	ldp.mac = "000ffc310022";

	ddns::lilin_ddns::up(ldp);

	int i;
	std::cin >> i;
}
