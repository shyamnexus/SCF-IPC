#include "cloudns.h"
#include "cloudns_impl.h"
#ifdef _WIN32
#pragma comment(lib, "libcurl.lib")
#pragma comment(lib, "libssl.lib")
#pragma comment(lib, "libcrypto.lib")
#endif
#include <hl/version_check/rapidjson_impl.h>
ddns::cloudns::cloudns_param p;
std::string v4_url;
std::string v6_url;
int ddns_failed_times = 0;
int poll_failed_times = 0;
int stop_failed_times = 0;

void stop_cb(bool success)
{
	if (success)
	{
		stop_failed_times = 0;
		v4_url.clear();
		v6_url.clear();
		//cloudns����
		std::cout << "cloudns end" << std::endl;
		return;
	}
	else
	{
		stop_failed_times++;
		if (stop_failed_times == 3)
		{
			//����1
			v4_url.clear();
			v6_url.clear();
			return;
		}
		ddns::cloudns::stop(p);
		return;
	}
}

void poll_cb(bool success)
{
	if (success)
	{
		std::cout << "poll success" << std::endl;
		poll_failed_times = 0;
		//����Ӻ������һ��
		Sleep(5000);
		ddns::cloudns::do_poll(p, v4_url, v6_url);
	}
	else
	{
		poll_failed_times++;
		if (poll_failed_times == 3)
		{
			//����2
			ddns::cloudns::stop(p);
			return;
		}
		ddns::cloudns::do_ddns(p);
		return;
	}
}

void ddns_cb(bool success, const std::string& ipv4_url, const std::string& ipv6_url)
{
	if (success)
	{
		ddns_failed_times = 0;
		std::cout << "ddns success" << std::endl;
		std::cout << ipv6_url << std::endl;
		if (!ipv4_url.empty())
			v4_url = ipv4_url;
		if (!ipv6_url.empty())
			v6_url = ipv6_url;
		ddns::cloudns::do_poll(p, v4_url, v6_url);
	}
	else
	{
		ddns_failed_times++;
		if (ddns_failed_times == 3)
		{
			//����2
			ddns::cloudns::stop(p);
			return;
		}
		ddns::cloudns::do_ddns(p);
		return;
	}

}

//����ڻ��ߴ����ɹ�������ddns
int main()
{
	p.domain_name = "cctv1.jpnetddns.com";
	p.host = "9F82019DF6104101";//mac��ַ��ת
	p.time_out = 10;
	p.verify_file = "cacert.pem";
	p.ddns_cb = std::bind(ddns_cb, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
	p.poll_cb = std::bind(poll_cb, std::placeholders::_1);
	p.stop_cb = std::bind(stop_cb, std::placeholders::_1);
	ddns::cloudns::do_ddns(p);
	while (1)
		Sleep(1000);
	return 0;
}