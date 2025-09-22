#pragma once

#include <boost/foreach.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/smart_ptr/make_shared.hpp>
#include <map>
#include <set>

#include <hl/strand.h>

#include <string>
#ifndef _WIN32
#include <sys/types.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#endif

#include <app_interface/app_interface.h>

namespace hl
{
	struct extern_ips
	{
		std::string ipv4;
		std::string ipv6;
		std::string ipv6_link;

		bool operator!=(const extern_ips& ips)
		{
			if (ipv4 != ips.ipv4 || ipv6 != ips.ipv6 || ipv6_link != ips.ipv6_link)
				return true;

			return false;
		}
	};

	struct extern_ips2
	{
		std::set<std::string> ips;

		extern_ips2()
		{

		}

		extern_ips2(const std::map<std::string, extern_ips>& ipss) 
		{
			for (auto& it : ipss)
			{
				if (it.second.ipv4.size())
					ips.emplace(it.second.ipv4);

				if (it.second.ipv6.size())
					ips.emplace(it.second.ipv6);

				if (it.second.ipv6_link.size())
					ips.emplace(it.second.ipv6_link);
			}
		}

		bool operator!=(const extern_ips2& other) const
		{
			return ips != other.ips;
		}
	};

	class ipchg_notify : public hl::strand::cpu
	{
		typedef hl::strand::callback<void(const std::map<std::string, extern_ips>&)> extern_ips_callback_t;
		std::map<size_t, extern_ips_callback_t> _cbs;
		std::map<std::string, extern_ips> _ips;
		boost::asio::steady_timer _timer;

		static ipchg_notify& instance()
		{
			static ipchg_notify s_ipchg_restart_server;
			return s_ipchg_restart_server;
		}

		ipchg_notify() : _timer(get_strand())
		{
			get_addr();
			start_check_ip_change_timer();
		}

		void register_server_internal(const extern_ips_callback_t& cb, size_t id)
		{
			HL_STRAND_ENSURE(&ipchg_notify::register_server_internal, this, cb, id);

			_cbs.insert(std::pair<size_t, extern_ips_callback_t>(id, cb));

			for (auto& it : _ips)
				if (it.second.ipv4.size() || it.second.ipv6.size() || it.second.ipv6_link.size())
				{
					cb(_ips);
					return;
				}
		}

		void on_timer()
		{
			if (get_addr())
			{
				for (BOOST_AUTO(it, _cbs.begin()); it != _cbs.end(); ++it)
				{
					it->second(_ips);
				}
			}

			start_check_ip_change_timer();
		}

		void start_check_ip_change_timer()
		{
			_timer.expires_after(boost::asio::chrono::seconds(5));
			_timer.async_wait(HL_STRAND_BIND(&ipchg_notify::on_timer, this));
		}

		void unregister_server_internal(size_t id)
		{
			HL_STRAND_ENSURE(&ipchg_notify::unregister_server_internal, this, id);
			_cbs.erase(id);
		}

		bool get_addr()
		{
			std::vector<std::string> net_interface = get_extern_net_interface();

			std::map<std::string, extern_ips> ips;

#if _WIN32
			ips["eth0"].ipv4 = "172.16.8.38";
			ips["lo"].ipv4 = "127.0.0.1";
			//ips["eth0"].ipv6 = "fe80::3148:dfb5:63c4:2cde";
#else
			for (auto &it : net_interface)
			{
				struct ifaddrs* ifAddrStruct = NULL;
				struct ifaddrs* ifa = NULL;
				void* tmpAddrPtr = NULL;
				int ret = getifaddrs(&ifAddrStruct);
				if (ret != 0)
				{
					return false;
				}

				for (ifa = ifAddrStruct; ifa != NULL; ifa = ifa->ifa_next)
				{
					if (!ifa->ifa_addr)
					{
						continue;
					}

					if (ifa->ifa_addr->sa_family == AF_INET && strcmp(ifa->ifa_name, it.c_str()) == 0)
					{
						// is a valid IP4 Address
						tmpAddrPtr = &((struct sockaddr_in*)ifa->ifa_addr)->sin_addr;
						char addressBuffer[INET_ADDRSTRLEN] = { '\0' };
						inet_ntop(AF_INET, tmpAddrPtr, addressBuffer, INET_ADDRSTRLEN);
						const static std::string s_zeor_ip = "0.0.0.0";
						if (memcmp(addressBuffer, s_zeor_ip.c_str(), s_zeor_ip.size()) != 0)
						{
							ips[it].ipv4 = addressBuffer;
						}
					}
					else if (ifa->ifa_addr->sa_family == AF_INET6 && strcmp(ifa->ifa_name, it.c_str()) == 0)
					{
						// is a valid IP6 Address
						tmpAddrPtr = &((struct sockaddr_in6*)ifa->ifa_addr)->sin6_addr;
						char addressBuffer[INET6_ADDRSTRLEN] = { '\0' };

						inet_ntop(AF_INET6, tmpAddrPtr, addressBuffer, INET6_ADDRSTRLEN);

						if (IN6_IS_ADDR_LINKLOCAL(tmpAddrPtr))
						{
							ips[it].ipv6_link = addressBuffer;
						}
						else if (IN6_IS_ADDR_SITELOCAL(tmpAddrPtr))
						{

						}
						else if (IN6_IS_ADDR_V4MAPPED(tmpAddrPtr))
						{

						}
						else if (IN6_IS_ADDR_V4COMPAT(tmpAddrPtr))
						{

						}
						else if (IN6_IS_ADDR_LOOPBACK(tmpAddrPtr))
						{

						}
						else if (IN6_IS_ADDR_UNSPECIFIED(tmpAddrPtr)) {

						}
						else
						{
							ips[it].ipv6 = addressBuffer;
						}
					}
				}

				if (ifAddrStruct != NULL)
				{
					freeifaddrs(ifAddrStruct);
				}
			}
#endif

			bool is_change = false;
			for (auto& it : net_interface)
				if (_ips[it] != ips[it])
				{
					is_change = true;
					break;
				}
					
			_ips = ips;

			return is_change;
		}

	public:
		static const std::vector<std::string> get_extern_net_interface()
		{
			return app_interface::get_extern_net_interface();
		}

		static boost::shared_ptr<void> register_server(const extern_ips_callback_t& cb)
		{
			boost::shared_ptr<int> ret = boost::make_shared<int>();
			instance().register_server_internal(cb, (size_t)ret.get());
			return ret;
		}

		static void unregister_server(const boost::shared_ptr<void>& id)
		{
			instance().unregister_server_internal((size_t)id.get());
		}
		
		static std::map<std::string, extern_ips> get_extern_ips()
		{
			return instance()._ips;
		}
	};
}

