#include "dnsexit.h"

void ddns_cb(ddns::exitddns::exitddns_enum status)
{
	if (status == ddns::exitddns::IP_NOT_CHANGE || status == ddns::exitddns::OK)
		std::cout << status << std::endl;
	else
		std::cout << status << std::endl;
}

int main()
{
	ddns::exitddns::exitddns_param p;
	p.hostname = "";
	p.key = "yUS5qMHQuPlJr4jHtoMuXDO883BqsO";
	p.timeout = 30;
	p.cacert_pem_path = "cacert.pem";
	ddns::dnsexit_start(p, ddns_cb);
	while (1)
	{
		Sleep(1000);
	}
	return 0;
}