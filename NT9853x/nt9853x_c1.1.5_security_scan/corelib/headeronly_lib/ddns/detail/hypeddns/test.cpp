#pragma comment(lib, "libssl.lib")
#pragma comment(lib, "libcrypto.lib")

#include <hl/version_check/boost_impl.h>
#include <hl/version_check/openssl_impl.h>
#include "hypeddns.h"

#include <iostream>

static void hypeddns_callback(bool r)
{
	printf("[%s]<%d>: error_code : %d\n", __FUNCTION__, __LINE__, r);
}
  
int main()
{
	ddns::hypeddns_param hp;
	hp.callback = hypeddns_callback;
	hp.token = "8dd87d2e51b54d1be7520464ef87738bf7d96ba1";
	hp.user = "rcrema@octoncorp.com";
	hp.pass = "#partnership-test#1"; 
	hp.url = "";
	hp.is_cacert_pem = true;
	hp.cacert_pem_path = "cacert.pem";
	hp.time_out = 60;

	ddns::hypeddns::ipv4_up(hp);

	int i;
	std::cin >> i;
}
