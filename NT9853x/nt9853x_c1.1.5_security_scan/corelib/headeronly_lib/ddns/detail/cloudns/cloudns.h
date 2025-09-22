#pragma once
#include <iostream>
#include <functional>
#include <vector>
namespace ddns
{
	namespace cloudns
	{
		using ddns_cb_type = std::function<void(bool, const std::string&,const std::string&)>;
		using cb_type = std::function<void(bool)>;
		struct cloudns_param
		{
			std::string domain_name;//Ҫ����������
			std::string host;//������
			std::string verify_file;//֤��
			int time_out;//������ʱʱ��
			ddns_cb_type ddns_cb;//ddns��ز����Ļص�����
			cb_type poll_cb;//��ѯ�ص�����
			cb_type stop_cb;//����cloudns�ص�����
		};
		static void do_ddns(const cloudns_param& ddns_param);
		static void do_poll(const cloudns_param& ddns_param, const std::string& v4_url, const std::string& v6_url);
		static void stop(const cloudns_param& ddns_param);
	}
}