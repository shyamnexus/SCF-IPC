#include <hl/version_check/boost_impl.h>
#include <hl/net_driver.h>

#include "ddns_vantech.h"
//#include <ddns.h>

void cb(const std::string& ret)
{
	std::cout << "update ret:" << ret << std::endl;
}

int main()
{
	ddns_vantech::update_info param;
	param.host_name = "hfs.vantechddns.com";
	param.user = "huy@vantech.pro";
	param.password = "1111111111"; 

	ddns_vantech::updater u(param, cb);
	u.start();

	ho::thread::sleep(7000);
	u.stop();

	while (1)
		ho::thread::sleep(1000);
	return 0;
}