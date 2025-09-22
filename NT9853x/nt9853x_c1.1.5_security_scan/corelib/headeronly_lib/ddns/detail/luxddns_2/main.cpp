#include <hl/version_check/boost_impl.h>
#include "luxddns.h"
#include "hl/io_service.h"
#include "hl/thread.h"
#include <iostream>
#include <stdio.h>

using namespace luxddns;

static void luxddns_cb(e_luxddns err)
{
	switch (err)
	{
	case register_success:
	{
		std::cout << "ddns registe success" << std::endl;
		break;
	}
		case success:
		{
			std::cout << "ddns update success" << std::endl;
			break;
		}
		case hostname_err:
		{
			std::cout << "input hostname err" << std::endl;
			break;
		}
		case other_err:
		{
			std::cout << "other err" << std::endl;
			break;
		}
		case mac_err:
		{
			std::cout << "input mac err" << std::endl;
			break;
		}
		case hostname_used:
		{
			std::cout << "input hostname  has used" << std::endl;
			break;
		}
		default:
		{
			break;
		}
	}
}

#define MACADDROK "00:23:63:6E:04:7E"
#define MACADDR "02:23:63:6E:04:8F"
#define VERNUM ""
struct __luxddns_server;
static void user_do_up_luddns()
{
	luxddns_parm parm;
	sprintf(parm.mac_addr, "%s", MACADDR);
	parm.version_number.append(VERNUM);
	std::string hostname;

	while (true)
	{
		std::cin >> hostname;

		if (hostname.at(0) == 'q' && hostname.length() == 1)
			stop_luxddns();
		else
		{
			parm.hostname.clear();
			parm.hostname.append(hostname);
			up_luxddns(parm, &luxddns_cb);
		}
	}
}

int main()
{
	luxddns_parm parm;
	parm.up_cycle = 2;
	sprintf(parm.mac_addr, "%s", MACADDR);
	parm.version_number.append(VERNUM);
	parm.hostname.append("Raysharp20180509");
	up_luxddns(parm, &luxddns_cb);
	hl::thread::sleep(3000);
	up_luxddns(parm, &luxddns_cb);
	hl::static_io_service<__luxddns_server>().post(&user_do_up_luddns);

	while (true)
		hl::thread::sleep(3000);
}
