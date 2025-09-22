#include "vinaddns.h"

void data_cb(ddns::vinaddns::ddns_result result)
{
	std::cout << result << std::endl;
}

int main()
{
	ddns::vinaddns::ddns_param p; 
	p.username = "wrong";
	p.password = "NE7G6E2LQJ";
	p.hostname = "";
	p.timeout = 30;
	p.cb = std::bind(data_cb, std::placeholders::_1);
	ddns::vinaddns::start_ddns(p);
	while (1)
	{
		Sleep(1000);
	}
	return 0;
}