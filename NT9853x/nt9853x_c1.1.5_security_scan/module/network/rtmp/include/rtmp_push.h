#pragma once
#include <string>
#include <functional>
namespace rtmp
{
	struct param
	{
		std::string url_name;
		std::string url_client;
		std::string ip;
		unsigned short port{};
		int channel{};
		int stream{};

		param(const std::string& url_name, const std::string url_client, const std::string& ip, unsigned short port, int channel, int stream)
			: url_name(url_name), url_client(url_client), ip(ip), port(port), channel(channel), stream(stream)
		{

		}

		param()
		{

		}
	};

	//������urlΪ url_name/url_client
	//��Ƶ h264 h265(h265��Ҫ�޸�srs����������֧��)
	//��Ƶ aac g711a g711u
}