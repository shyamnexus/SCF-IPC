#pragma once
#include "hl/net_driver.h"
namespace speco_ddns
{
	struct service_tag;
	typedef ho::net_service2<service_tag> service;

	using std::placeholders::_1;
    using std::placeholders::_2;
    using std::placeholders::_3;
	using std::placeholders::_4;
    using std::placeholders::_5;
    using std::placeholders::_6;
}
