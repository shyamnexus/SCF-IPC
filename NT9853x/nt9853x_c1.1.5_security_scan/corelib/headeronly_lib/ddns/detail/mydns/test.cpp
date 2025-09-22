#include "mydns.h"
#include "mydns_impl.h"
/*
* MasterID & Password :
	mydns582073 ekt26hBgVbV

Child ID & Password :
None


IPv4 :
POP3(S)/IMAP4(S)/FTP(S) Server = ipv4.mydns.jp
HTTP-BASIC URL = http(s)://ipv4.mydns.jp/login.html

IPv6 :
POP3(S)/IMAP4(S)/FTP(S) Server = ipv6.mydns.jp
HTTP-BASIC URL = http(s)://ipv6.mydns.jp/login.html

MyDNS.JP Admin & Support.
https://www.MyDNS.JP/
*/

void callback(const std::string& mid, mydns_code result)
{
	std::cout << mid << " ddns result:" << result << std::endl;
}

int main()
{
	ddns::mydns_param t;
	t.mid = "mydns582073";
	t.pwd = "ekt26hBgVbV";
	t.ipv4_addr = "125.89.62.181";
	t.ipv6_addr = "fe80::c5e4:f8d8:b001:2254";
	t.time_out = 20;
	t.cacert_pem_path = "cacert.pem";
	ddns::mydns_start(t,callback);
	while (1);
}