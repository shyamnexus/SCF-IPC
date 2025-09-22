#include <hl/version_check/boost_impl.h>
#include <iostream>
#include <stdio.h>
#include "speco_ddns_api.h"

void aaa(speco_ddns::e_speco a)
{
	std::cout << a << std::endl;
}
static void bbb(speco_ddns::e_speco a)
{
	std::cout << a << std::endl;
}
int main()
{	//http://specoddns.net/123/register/?name=123321&mac=112233445566&port=80&video=556&model=ad&version=123321123321
	//http://specoddns.net/123/register/?name=SPECO445566&mac=112233445566&port=80&video=556&model=123123&version=123123
	speco_ddns::input_parm pram;
	speco_ddns::input_parm pram2;
	speco_ddns::input_parm pram3;
	pram.series = "123";
	pram.model = "123123";
	pram.fw_version = "123123";
	pram.mac_addr = "112233445566";
	pram.ddns_name = "SPECO445566";
	pram.web_port = "80";
	pram.rtsp_port = "556";
	pram2.series = "123";
	pram2.model = "1231";
	pram2.fw_version = "1231";
	pram2.mac_addr = "112233aa4466";
	pram2.ddns_name = "SPECOaa4466";
	pram2.web_port = "80";
	pram2.rtsp_port = "556";
	
	pram3.series = "aaa";
	pram3.model = "ddd";
	pram3.fw_version = "ccc";
	pram3.mac_addr = "bbb";
	pram3.ddns_name = "eee";
	pram3.web_port = "fff";
	pram3.rtsp_port = "ggg";

	speco_ddns::init(pram, bbb);
	while (true)
	{
		char c = getchar();
		if (c == 's')
		{
			speco_ddns::init(pram2,bbb);
		}
		if (c == 'd')
			speco_ddns::init(pram,aaa);
		if (c == 'e')
			speco_ddns::init(pram3, aaa);
		if (c == 'q')
			speco_ddns::stop();
	}
	return 0;
}
