#include <hl/version_check/boost_impl.h>
#include <hl/version_check/openssl_impl.h>
#include "ddns_luxv.h"
#include <string>

void test_callback(int ret)
{
	DDNS_LUXV_DBG("ret:%d", ret);
}

int main(int argc, char* argv[])
{
	ddns_luxv::ddns_luxv_param dlp;
	dlp.username = "";
	dlp.userpwd = "lux@123";
	dlp.serial = "0000000000100";
	dlp.IPVser = ddns_luxv::e_IPV4;
	dlp.callback = test_callback;

    int count = 0;
	while (1)
	{
		ddns_luxv::updater up(dlp);
        up.start();
    
        count++;
        if (10 == count)
        {
            up.stop();
            break;
        }
		ho::thread::sleep(1000);
	}
    
    _exit(0);
	return 0;
}