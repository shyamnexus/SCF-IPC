#include "specoddns.h"
void on_update_cb(ddns::speco_ddns::ddns_status status)
{
	std::cout << status << std::endl;
}

void on_register_cb(ddns::speco_ddns::ddns_status status)
{
	if (!status)
	{
		ddns::speco_ddns::update_param up;
		up.series = "NVR";
		up.mac_addr = "5cf2072a3b4c";
		up.web_port = "80";
		up.rtsp_port = "554";
		ddns::speco_ddns::speco_update_ddns(up, on_update_cb);
	}
}
int main()
{
	//http://specoddns.net/nr/register/?name=speco2a3b4c&mac=5cf2072a3b4c&port=80&video=554&model=N32NRE&version=1.4.1.30733&sn=N0D8B049B2FI
	//http://specoddns.net/nr/update/?mac=5cf2072a3b4c
	//�����ĵ�Ҫ������������²���ֻ��������
	ddns::speco_ddns::reg_param rp;
	rp.series = "nr";
	rp.ddns_name = "speco2a3b4c";
	rp.mac_addr = "5cf2072a3b4c";
	rp.web_port = "80";
	rp.rtsp_port = "554";
	rp.model = "N32NRE";
	rp.fw_version = "1.4.1.30733";
	rp.serial_number = "N0D8B049B2FI";
	ddns::speco_ddns::speco_register_ddns(rp, on_register_cb);
	while (1)
	{
		Sleep(3000);
	}
}