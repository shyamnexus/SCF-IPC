#include <boost_config.h>
#include <cjhvddns.h>
#include <boost/asio/impl/src.hpp>
//#include <exception>


static void cjhv_ddns_callback(int error_code)
{
	std::cout << "[" << __FUNCTION__ << "]<" << __LINE__ << ">:error code: " << error_code << std::endl;
}

int main(int argc, char* argv[])
{
	ddns::cjhv_ddns::ddns_param_t pddpt;
	
	pddpt.username = "CJHV";
	pddpt.userpwd = "!hellocctv!";
	pddpt.mac = "000c29e8e210";
	pddpt.host = "hellocctv.biz";
	pddpt.port = "8787";
	pddpt.callback = std::bind(&cjhv_ddns_callback, std::placeholders::_1);
	
	ddns::cjhv_ddns::cjhv_test(pddpt);

	int i;
	std::cin >> i;

}
