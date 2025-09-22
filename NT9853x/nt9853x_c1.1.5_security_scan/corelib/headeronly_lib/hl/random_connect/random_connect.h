#pragma once
#include <iostream>
#include <functional>
#include <memory>
#include <vector>
#include <hl/net_driver.h>
namespace random_connect
{
	using data_cb_type = std::function<void(const std::shared_ptr<void>& ,const std::shared_ptr<std::vector<char>>&)>;
	struct resolver_param
	{
		std::string host;
		std::string port;
		std::string send_content;
		std::string verify_file;
		data_cb_type data_cb;
		bool is_ssl;
		int time_out;
		resolver_param(const std::string& h, const std::string& p, const std::string& content,const data_cb_type& cb,bool ssl = false,std::string file = "" ,int time = 10) :host(h),
			port(p), send_content(content), verify_file(file), data_cb(cb),is_ssl(ssl), time_out(time)
		{
		}
		resolver_param(){}
	};
	void start(boost::asio::io_context& ioc, const resolver_param& param);
	void read(const std::shared_ptr<void>& ptr);
	void close(const std::shared_ptr<void>& ptr);
}