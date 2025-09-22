#pragma once
#include <boost/bind/bind.hpp>
#include <chrono>
#include <string>
#include <boost/chrono.hpp>
#include <boost/system/system_error.hpp>
#include "hl/io_service.h"  

#include <vector>
#include <string>   
#include <iostream>

#include <boost/asio/write.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/make_shared.hpp>
#include <boost/smart_ptr/enable_shared_from_this.hpp>
#include <boost/asio/deadline_timer.hpp>  
#include <boost/asio/read_until.hpp>
#include <boost/function.hpp>

namespace livezon_ddns
{
#define SERVER_HOSTMAME "www.nyxdns.com"
// "www.dyndns.org"
#define DDNS_DBG_PRINT(pszFmt, ...) fprintf(stderr, "[%s]F:%s, L:%d " pszFmt, "livezon_ddns", __FUNCTION__, __LINE__,  ##__VA_ARGS__)

//				
#define LIVEZON_UPDATE_DDNS	\
				"GET /ddns/dvrs/update?"	\
				"username=%s&"				\
				"password=%s&"				\
				"system=itxm&"				\
				"hostname=%s&"				\
				"myip=%s&"					\
				"mymac=%s&"					\
				"myport=%d&"				\
				"myport_ctl=%d&"			\
				"myport_pl=%d&"				\
				"myport_pb=%d"				\
				" HTTP/1.1\r\n"				\
				"Connection: keep-alive\r\n"	\
				"Host: www.nyxdns.com\r\n"		\
				"Accept: text/html, */*\r\n"	\
				"Accept-Encoding: identity\r\n"	\
				"User-Agent: Mozilla/3.0 (compatible;)\r\n\r\n"

#define LIVEZON_CURRENT_IP	\
				"GET /ddns/dvrs/checkmyip?"	\
				"username=%s&"				\
				"password=%s&"				\
				"system=itxm&"				\
				"hostname=%s"				\
				" HTTP/1.1\r\n"				\
				"Connection: keep-alive\r\n"	\
				"Host: www.ddns.itxm.com\r\n"	\
				"Accept: text/html, */*\r\n"	\
				"Accept-Encoding: identity\r\n"	\
				"User-Agent: Mozilla/3.0 (compatible;)\r\n\r\n"

#define WLAN_IP  \
				"GET /ddns/dvrs/checkip/ HTTP/1.1\r\n" \
				"Connection: keep-alive\r\n"	\
				"Host: www.nyxdns.com\r\n"		\
				"Accept: text/html, */*\r\n"	\
				"Accept-Encoding: identity\r\n"	\
				"User-Agent: Mozilla/3.0 (compatible;)\r\n\r\n"

				
	typedef enum _e_livezon
	{
		success = 0,
		user_or_password_err,
		mac_no_regist,
		hostname_err,
		other_err
	}e_livezon;

	struct input_parm
	{
		unsigned int up_cycle;  // min
		std::string username;
		std::string password;
		std::string hostname;
		std::string mac_addr;
		unsigned short webport;
		unsigned short clientport;
		unsigned short clientport_live;
		unsigned short clientport_playback;
	};

	typedef void(*up_callback)(e_livezon err);
	typedef boost::function< void(bool, char*) > func_type;
	struct data_wr : public boost::enable_shared_from_this<data_wr>
	{
		boost::shared_ptr<std::vector<char> > m_send_buf;
		func_type m_cb;

		boost::asio::ip::tcp::socket m_socket;
		boost::asio::coroutine m_cor;

		char m_body[512];
		char m_recv_buf[1024];
		char *m_recv_body;
		char *Content_Length;
		unsigned int body_len;

		bool m_dead;
		boost::asio::steady_timer m_timer;

		data_wr(const char* send_buf, unsigned int len, func_type cb) : m_socket(hl::default_io_service()), m_timer(hl::default_io_service())
		{
			m_dead = false;
			m_cb = cb;
			m_send_buf = boost::make_shared<std::vector<char> >();
			m_send_buf->insert(m_send_buf->end(), send_buf, send_buf + len);
			memset(m_recv_buf, '\0', sizeof(m_recv_buf));
			memset(m_body, '\0', sizeof(m_body));
			m_recv_body = NULL;
			Content_Length = NULL;
			body_len = 0;
		}

#include <boost/asio/yield.hpp>

		void time_out()
		{
			if (close())
				m_cb(false, NULL);
		}

		bool close()
		{
			if (!m_dead)
			{
				m_dead = true;
				m_socket.close();
				m_timer.cancel();
				return true;
			}
			
			return false;
		}

		void request(const boost::system::error_code& error_code = boost::system::error_code(), size_t bytes_transferred = 0, bool connet_flag = false)
		{
			if (m_dead)
				return;

			reenter(m_cor)
			{
				do
				{
					m_timer.expires_from_now(std::chrono::seconds(30));
					m_timer.async_wait(boost::bind(&data_wr::time_out, shared_from_this()));
					yield connet();
					if (error_code)
					{
						DDNS_DBG_PRINT("connet fail, error_code: %s\n", error_code.message().c_str());
						m_cb(false, NULL);
						break;
					}

					if (connet_flag)
					{
						DDNS_DBG_PRINT("connet fail, error_code: %s\n", error_code.message().c_str());
						m_cb(false, NULL);
						break;
					}

					DDNS_DBG_PRINT("Connection Sucesse\n");
					DDNS_DBG_PRINT("---%s\n", m_send_buf->data());
					yield boost::asio::async_write(m_socket, boost::asio::buffer(&m_send_buf->at(0), m_send_buf->size()), boost::bind(&data_wr::request,
						shared_from_this(), boost::placeholders::_1, 0, false));
					if (error_code)
					{
						DDNS_DBG_PRINT("write fail, error_code: %s\n", error_code.message().c_str());
						m_cb(false, NULL);
						break;
					}

					while (true)
					{
						yield m_socket.async_read_some(boost::asio::buffer(m_recv_buf + bytes_transferred, sizeof(m_recv_buf)),
							boost::bind(&data_wr::request, shared_from_this(), boost::placeholders::_1, boost::placeholders::_2, false));
						if (error_code)
						{
							DDNS_DBG_PRINT("read fail, error_code: %s\n", error_code.message().c_str());
							m_cb(false, NULL);
							break;
						}

						*(m_recv_buf + bytes_transferred) = '\0';
						//printf("len = %d, %s\n", bytes_transferred, m_recv_buf);

						m_recv_body = strstr(m_recv_buf, "\r\n\r\n");
						if (m_recv_body == NULL)
						{
							continue;
						}

						Content_Length = strstr(m_recv_buf, "Content-Length");
						if (Content_Length == NULL)
						{
							do 
							{
								yield m_socket.async_read_some(boost::asio::buffer(m_recv_buf + bytes_transferred, sizeof(m_recv_buf)),
									boost::bind(&data_wr::request, shared_from_this(), boost::placeholders::_1, boost::placeholders::_2, false));

								if (error_code)
								{
									//DDNS_DBG_PRINT("read fail, %d, error_code: %s\n", error_code.value()  ,error_code.message().c_str());
									if (error_code.value() == boost::system::errc::no_such_file_or_directory)
										m_cb(true, m_recv_body + sizeof("\r\n\r\n") - 1);
									else
										m_cb(false, NULL);
									break;
								}
								else
								{
									continue;
								}
							} while (true);
						}
						else
						{
							sscanf(Content_Length + sizeof("Content-Length"), "%*[^0-9]%i", &body_len);
							if ((unsigned int)strlen(m_recv_body) - sizeof("\r\n\r\n") + 1 < body_len)
							{
								continue;
							}

							memcpy(m_body, m_recv_body + sizeof("\r\n\r\n") - 1, body_len);
							m_cb(true, m_body);
						}
						
						break;
					}
					break;
				} while (true);
				close();
			}
		}
#include <boost/asio/unyield.hpp>

		void connet()
		{
			boost::asio::ip::tcp::resolver resolver(hl::default_io_service());
			boost::asio::ip::tcp::resolver::query query(SERVER_HOSTMAME, "80");
			boost::system::error_code ec;
			boost::asio::ip::tcp::resolver::iterator iterator = resolver.resolve(query, ec);
			if (ec)
			{
				request(boost::system::error_code(), 0, true);
				return;
			}

			boost::asio::ip::tcp::endpoint endpoint = *iterator;
			m_socket.async_connect(endpoint, boost::bind(&data_wr::request, shared_from_this(),  boost::placeholders::_1, 0, false));
		}
	};
	
	struct parm_manage
	{
	private:
		input_parm m_input_parm;

	public:
		unsigned int m_up_cycle;
		input_parm m_input_parm_new;
		std::string m_ip;
		bool parm_lock;


		parm_manage()
		{
			m_up_cycle = 2;
			parm_lock = true;
		}

		void lock_parm()
		{
			parm_lock = true;
		}

		void unlock_parm()
		{
			parm_lock = false;
		}

		bool get_parm(input_parm& parm, std::string &ip, bool key = false)
		{
			if (!key)
				if (parm_lock)
					return false;

			parm.username.assign(m_input_parm.username);
			parm.password.assign(m_input_parm.password);
			parm.hostname.assign(m_input_parm.hostname);
			parm.mac_addr.assign(m_input_parm.mac_addr);
			parm.webport = m_input_parm.webport;
			parm.clientport = m_input_parm.clientport;
			parm.clientport_live = m_input_parm.clientport_live;
			parm.clientport_playback = m_input_parm.clientport_playback;
			ip.assign(m_ip);
			return true;
		}

		void store_lux_parm()
		{
			m_input_parm.username.clear();
			m_input_parm.username.assign(m_input_parm_new.username);
			m_input_parm.password.clear();
			m_input_parm.password.assign(m_input_parm_new.password);
			m_input_parm.hostname.clear();
			m_input_parm.hostname.assign(m_input_parm_new.hostname);
			m_input_parm.mac_addr.clear();
			m_input_parm.mac_addr.assign(m_input_parm_new.mac_addr);
			m_input_parm.webport = m_input_parm_new.webport;
			m_input_parm.clientport = m_input_parm_new.clientport;
			m_input_parm.clientport_live = m_input_parm_new.clientport_live;
			m_input_parm.clientport_playback = m_input_parm_new.clientport_playback;
		}

		void push_ip_parm(const std::string& ip)
		{
			m_ip.clear();
			m_ip.assign(ip);
		}

		bool comp_lux_parm()
		{
			return true;
		}

		bool comp_ip_parm(const std::string& ip)
		{
			return(ip == m_ip);
		}

		void push_new_lux_parm(const input_parm& parm)
		{
			m_up_cycle = parm.up_cycle;
			m_input_parm_new.username.clear();
			m_input_parm_new.username.assign(parm.username);
			m_input_parm_new.password.clear();
			m_input_parm_new.password.assign(parm.password);
			m_input_parm_new.hostname.clear();
			m_input_parm_new.hostname.assign(parm.hostname);
			m_input_parm_new.mac_addr.clear();
			m_input_parm_new.mac_addr.assign(parm.mac_addr);
			m_input_parm_new.webport = parm.webport;
			m_input_parm_new.clientport = parm.clientport;
			m_input_parm_new.clientport_live = parm.clientport_live;
			m_input_parm_new.clientport_playback = parm.clientport_playback;
		}

	};
	class livezon;
	static boost::shared_ptr<livezon> g_livezon;
	class livezon : public boost::enable_shared_from_this<livezon>
	{

	private:
		boost::shared_ptr<data_wr> dw1;
		boost::shared_ptr<data_wr> dw2;
		boost::asio::coroutine m_cor1;
		boost::asio::coroutine m_cor2;
		boost::asio::steady_timer m_update_timer;
		parm_manage m_lpm;
		up_callback m_cb;
		bool m_is_update;
		bool m_dead;

	public:
		livezon() : m_update_timer(hl::default_io_service())
		{
			m_dead = false;
			m_is_update = false;
		}
	private:
#define IPFLAG "My IP Address:"
		void get_wan_ip_func(bool res, char *body)
		{

			if (!res)
			{
				update_ddns(other_err);
				return;
			}

			DDNS_DBG_PRINT("%s\n", body);
			char *p = strstr(body, IPFLAG);
			if (!p)
			{
				update_ddns(other_err);
				return;
			}

			p += sizeof(IPFLAG) - 1;

			std::string s(p);
			if (!s.empty())
			{
				s.erase(0, s.find_first_not_of(" "));
				s.erase(s.find_last_not_of(" ") + 1);
			}

			m_lpm.push_ip_parm(s.c_str());
			update_ddns(success);
		}

		void do_update_ddns_func(bool res, char *body)
		{
			if (!res)
			{
				update_ddns(other_err);
				return;
			}

			DDNS_DBG_PRINT("UP BODY %s\n", body);
		
			std::string s(body);

			if (s == "good" || s == "nochg")
				update_ddns(success);
			else if (s == "badsys" || s == "badagent" || s == "notyours" || s == "badparam") 
				update_ddns(other_err);
			else if (s == "badauth")
				update_ddns(user_or_password_err);
			else if (s == "uknmac")
				update_ddns(mac_no_regist);
			else if (s == "notfqdn" || s == "nohost")
				update_ddns(hostname_err);
			else
				update_ddns(other_err);
		}

	public:
		void stop_update_ddns()
		{
			if (!m_dead)
			{
				m_dead = true;
				m_update_timer.cancel();
				m_is_update = false;

				if (dw1)
					dw1->close();
				if (dw2)
					dw2->close();

				g_livezon.reset();
			}
		}

		void go(const input_parm& parm, up_callback cb)
		{
			if (m_is_update)
				return;

			m_is_update = true;
			m_cb = cb;
			m_lpm.lock_parm();
			m_lpm.push_new_lux_parm(parm);
			update_ddns();
		}

#include <boost/asio/yield.hpp>
		void update_ddns(e_livezon res = success)
		{
			if (m_dead)
				return;

			reenter(m_cor1)
			{
				while (true)
				{
					do
					{						
						yield get_wan_ip(boost::bind(&livezon::get_wan_ip_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2));
						if (res != success) 
							break;

						yield do_update_ddns(boost::bind(&livezon::do_update_ddns_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2));
						if (res != success)
							break;

						m_lpm.store_lux_parm();
					}while (false);

					m_cb(res);
					m_lpm.unlock_parm();
					m_is_update = false;
					yield;
				}
			}
		}
#include <boost/asio/unyield.hpp>

		void get_wan_ip(func_type cb)
		{
			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, "%s", WLAN_IP);

			dw1 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw1->request();
		}
		//m_lpm.m_ip.c_str(),
		void do_update_ddns(func_type cb)
		{
			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, LIVEZON_UPDATE_DDNS, m_lpm.m_input_parm_new.username.c_str(), m_lpm.m_input_parm_new.password.c_str(),
														m_lpm.m_input_parm_new.hostname.c_str(), m_lpm.m_ip.c_str(),
														m_lpm.m_input_parm_new.mac_addr.c_str(), m_lpm.m_input_parm_new.webport,
														m_lpm.m_input_parm_new.clientport, m_lpm.m_input_parm_new.clientport_live,
														m_lpm.m_input_parm_new.clientport_playback);
			dw1 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw1->request();
		}

#include <boost/asio/yield.hpp>

		void loop_update_ddns(bool res = true)
		{
			if (m_dead)
				return;

			reenter(m_cor2)
			{
				while (true)
				{
					do
					{
						yield get_wan_ip_loop(boost::bind(&livezon::get_wan_ip_loop_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2));
						if (!res)
							break;
						
						//yield do_current_ip_loop(boost::bind(&livezon::do_current_ip_loop_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2));
						//if (!res)
							//break;

						yield do_update_ddns_loop(boost::bind(&livezon::do_update_ddns_loop_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2));
					} while (false);

					m_update_timer.expires_from_now(std::chrono::seconds(m_lpm.m_up_cycle * 60));
					m_update_timer.async_wait(boost::bind(&livezon::loop_update_ddns, shared_from_this(), true));
					yield;
				}
			}
		}
#include <boost/asio/unyield.hpp>

		void get_wan_ip_loop(func_type cb)
		{
			input_parm parm;
			std::string ip;
			if (!m_lpm.get_parm(parm, ip))
			{
				loop_update_ddns(false);
				return;
			}

			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, "%s", WLAN_IP);
			dw2 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw2->request();
		}

		void do_current_ip_loop(func_type cb)
		{
			input_parm parm;
			std::string ip;
			if (!m_lpm.get_parm(parm, ip))
			{
				loop_update_ddns(false);
				return;
			}

			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, LIVEZON_CURRENT_IP, parm.username.c_str(), parm.password.c_str(),
																	parm.hostname.c_str());
			dw2 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw2->request();
		}

		void do_update_ddns_loop(func_type cb)
		{
			input_parm parm;
			std::string ip;
			if (!m_lpm.get_parm(parm, ip))
			{
				loop_update_ddns(false);
				return;
			}

			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, LIVEZON_UPDATE_DDNS, parm.username.c_str(), parm.password.c_str(), parm.hostname.c_str(), ip.c_str(),
																 parm.mac_addr.c_str(), parm.webport,parm.clientport, 
																parm.clientport_live, parm.clientport_playback);

			dw2 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw2->request();
		}

#define CURRENT_IP_FLAG "current MyIP Address:"
		void do_current_ip_loop_func(bool res, char *body)
		{
			if (!res)
			{
				loop_update_ddns(false);
				return;
			}

			DDNS_DBG_PRINT("%s\n", body);

			char *p = strstr(body, IPFLAG);
			if (!p)
			{
				loop_update_ddns(false);
				return;
			}

			p += sizeof(IPFLAG) - 1;

			std::string s(p);
			if (!s.empty())
			{
				s.erase(0, s.find_first_not_of(" "));
				s.erase(s.find_last_not_of(" ") + 1);
			}

			loop_update_ddns(s != m_lpm.m_ip);
		}


		void get_wan_ip_loop_func(bool res, char *body)
		{
			if (!res)
			{
				loop_update_ddns(false);
				return;
			}

			DDNS_DBG_PRINT("%s\n", body);
			char *p = strstr(body, IPFLAG);
			if (!p)
			{
				update_ddns(other_err);
				return;
			}

			p += sizeof(IPFLAG) - 1;

			std::string s(p);
			if (!s.empty())
			{
				s.erase(0, s.find_first_not_of(" "));
				s.erase(s.find_last_not_of(" ") + 1);
			}

			m_lpm.push_ip_parm(s.c_str());
			loop_update_ddns(true);
		}

		void do_update_ddns_loop_func(bool res, char *recv_buf)
		{
			if (!res)
			{
				loop_update_ddns(false);
				return;
			}

			DDNS_DBG_PRINT("LOOP UP BODY %s\n", recv_buf);
			loop_update_ddns(true);
		}

	};
	inline void up_livezon_internal(const input_parm& parm, up_callback cb)
	{
		if (!g_livezon)
		{
			g_livezon = boost::make_shared<livezon>();
			g_livezon->loop_update_ddns();
		}

		g_livezon->go(parm, cb);
	}
	inline void up(const input_parm& parm, up_callback cb)
	{
		if (parm.up_cycle == 0 || parm.username == "" || parm.password == "" ||  parm.hostname == "" ||  parm.mac_addr == "")
		{
			cb(other_err);
			return;
		}

		std::cout << "up_cycle = " << parm.up_cycle << std::endl;
		std::cout << "username = " << parm.username << std::endl;
		std::cout << "password = " << parm.password << std::endl;
		std::cout << "hostname = " << parm.hostname << std::endl;
		std::cout << "mac_addr = " << parm.mac_addr << std::endl;

		hl::default_io_service().post(boost::bind(&up_livezon_internal, parm, cb));
	}
	inline void stop_livezon_internal()
	{
		if (g_livezon)
			g_livezon->stop_update_ddns();
	}
	inline void stop()
	{
		hl::default_io_service().post(boost::bind(&stop_livezon_internal));
	}
}