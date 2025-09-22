#pragma once
#include <boost/bind/bind.hpp>
#include <chrono>
#include <string>
#include "hl/io_service.h"
#include "hl/event.h"
#include "enc.h"
#include "dbg.h"

#include <vector>
#include <string>   
#include <iostream>

#include <boost/asio/io_service.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/steady_timer.hpp> 
#include <boost/make_shared.hpp>
#include <boost/smart_ptr/enable_shared_from_this.hpp>
#include <boost/asio/deadline_timer.hpp>  
#include <boost/asio/read_until.hpp> 
#include <boost/asio/write.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/asio/ip/tcp.hpp>
namespace luxddns
{
#define ENC_MAC		"GET /cipher.aspx?mac=%s HTTP/1.1\r\n" \
						"Host: luxddns2.com\r\n\r\n"

#define ADD_DDNS	"GET /add.aspx?mac=%s&dm=%s&myip=%s HTTP/1.1\r\n" \
						"Host: luxddns2.com\r\n" \
						"User-Agent: %s\r\n\r\n"

#define UPDATE_DDNS  "GET /update.aspx?mac=%s&myip=%s HTTP/1.1\r\n" \
						"Host: luxddns2.com\r\n" \
						"User-Agent: %s\r\n\r\n"

#define REMOVE_DDNS "GET /remove.aspx?mac=%s HTTP/1.1\r\n" \
						"Host: luxddns2.com\r\n" \
						"User-Agent: %s\r\n\r\n"

#define REGIST_IP  "GET /ipcheck.aspx?mac=%s HTTP/1.1\r\n" \
						"Host: luxddns2.com\r\n" \
						"User-Agent: %s\r\n\r\n"

#define CURRENT_IP "GET /ipdetect.aspx? HTTP/1.1\r\n" \
						"Host: luxddns2.com\r\n" \
						"User-Agent: %s\r\n\r\n"
	typedef enum _e_luxddns
	{
		success = 0
		,register_success
		,hostname_err
		,hostname_used 
		,mac_err
		,other_err = 99
	}e_luxddns;

	struct luxddns_parm
	{
		unsigned int up_cycle; // Minute
		char mac_addr[64];
		std::string hostname;
		std::string version_number;
	};

	typedef void(*luxddns_callback)(e_luxddns err);
	typedef boost::function<void(bool, char*)> func_type;
	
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

		data_wr(const char* send_buf, unsigned int len, func_type cb, boost::asio::io_service &ios = hl::default_io_service()) : m_socket(ios), m_timer(ios)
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
					m_timer.expires_from_now(std::chrono::seconds(15));
					m_timer.async_wait(boost::bind(&data_wr::time_out, shared_from_this()));
					yield connet();
					if (error_code)
					{
						DBG_HTTP_PRINT(0, "connet fail, error_code: %s\n", error_code.message().c_str()); 
						m_cb(false, NULL);
						break;
					}

					if (connet_flag)
					{
						DBG_HTTP_PRINT(0, "connet fail, error_code: no wlan\n");
						m_cb(false, NULL);
						break;
					}

					DBG_HTTP_PRINT(0, "Connection Sucesse\n");
					DBG_HTTP_PRINT(0, "%s\n", m_send_buf->data());
					yield boost::asio::async_write(m_socket, boost::asio::buffer(&m_send_buf->at(0), m_send_buf->size()), boost::bind(&data_wr::request,
						shared_from_this(), boost::placeholders::_1, 0, false));

					if (error_code)
					{
						DBG_HTTP_PRINT(0, "write fail, error_code: %s\n", error_code.message().c_str());
						m_cb(false, NULL);
						break;
					}

					while (true)
					{
						yield m_socket.async_read_some(boost::asio::buffer(m_recv_buf + bytes_transferred, sizeof(m_recv_buf)),
							boost::bind(&data_wr::request, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2, false));
						if (error_code)
						{
							DBG_HTTP_PRINT(0, "read fail, error_code: %s\n", error_code.message().c_str());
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
							m_cb(false, NULL);
							break;
						}

						sscanf(Content_Length + sizeof("Content-Length"), "%*[^0-9]%i", &body_len);
						if ((unsigned int)strlen(m_recv_body) - sizeof("\r\n\r\n") + 1 < body_len)
						{
							continue;
						}
						memcpy(m_body, m_recv_body + sizeof("\r\n\r\n") - 1, body_len);
						m_cb(true, m_body);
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
			boost::asio::ip::tcp::resolver::query query("www.luxddns2.com", "80");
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
	
	struct __mac;
	struct luxddns_parm_manage : public boost::enable_shared_from_this<luxddns_parm_manage>
	{
	private:
		luxddns_parm m_luxddns_parm_enc;
    private:
        std::string dst_enc;
        boost::shared_ptr<data_wr> dw1;

	public:
		luxddns_parm m_luxddns_parm_enc_new;
		std::string m_ip;
		unsigned int m_up_cycle;
		bool parm_lock;


		luxddns_parm_manage()
		{
			memset(m_luxddns_parm_enc.mac_addr, '\0', sizeof(m_luxddns_parm_enc.mac_addr));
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

		bool get_parm(luxddns_parm& parm, std::string &ip, bool key = false)
		{
			if (!key)
				if (parm_lock)
					return false;

			if (m_luxddns_parm_enc.hostname == "" || m_luxddns_parm_enc.version_number == "" || strcmp(m_luxddns_parm_enc.mac_addr, "") == 0)
				return false;

			parm.hostname.clear();
			parm.hostname.assign(m_luxddns_parm_enc.hostname);
			parm.version_number.clear();
			parm.version_number.assign(m_luxddns_parm_enc.version_number);
			memset(parm.mac_addr, '\0', sizeof(parm.mac_addr));
			sprintf(parm.mac_addr, "%s", m_luxddns_parm_enc.mac_addr);
			ip.clear();
			ip.assign(m_ip);
			return true;
		}

		void store_lux_parm()
		{
			m_luxddns_parm_enc.hostname.clear();
			m_luxddns_parm_enc.hostname.assign(m_luxddns_parm_enc_new.hostname);
			m_luxddns_parm_enc.version_number.clear();
			m_luxddns_parm_enc.version_number.assign(m_luxddns_parm_enc_new.version_number);

			memset(m_luxddns_parm_enc.mac_addr, '\0', sizeof(m_luxddns_parm_enc.mac_addr));
			sprintf(m_luxddns_parm_enc.mac_addr, "%s", m_luxddns_parm_enc_new.mac_addr);
		}

		void push_ip_parm(const std::string& ip)
		{
			m_ip.clear();
			m_ip.assign(ip);
		}

		bool comp_lux_parm()
		{
			std::cout << __FUNCTION__ << " " << __LINE__ << "  hostname:" << m_luxddns_parm_enc.hostname << std::endl;
			std::cout << __FUNCTION__ << " " << __LINE__ << "  mac_addr:" << m_luxddns_parm_enc.mac_addr << std::endl;
			std::cout << __FUNCTION__ << " " << __LINE__ << "  version_number:" << m_luxddns_parm_enc.version_number << std::endl;

			std::cout << __FUNCTION__ << " " << __LINE__ << "  hostname:" << m_luxddns_parm_enc_new.hostname << std::endl;
			std::cout << __FUNCTION__ << " " << __LINE__ << "  mac_addr:" << m_luxddns_parm_enc_new.mac_addr << std::endl;
			std::cout << __FUNCTION__ << " " << __LINE__ << "  version_number:" << m_luxddns_parm_enc_new.version_number << std::endl;

			if (m_luxddns_parm_enc.hostname != m_luxddns_parm_enc_new.hostname)
				return false;
			if (m_luxddns_parm_enc.version_number != m_luxddns_parm_enc_new.version_number)
				return false;
			if (strcmp(m_luxddns_parm_enc.mac_addr, m_luxddns_parm_enc_new.mac_addr) != 0)
				return false;
			return true;
		}

		bool comp_ip_parm(const std::string& ip)
		{
			return(ip == m_ip);
		}

		void push_new_lux_parm(const luxddns_parm& parm)
		{
			m_up_cycle = parm.up_cycle;

			m_luxddns_parm_enc_new.hostname.clear();
			m_luxddns_parm_enc_new.hostname.assign(UrlEncode(parm.hostname.c_str()));
			m_luxddns_parm_enc_new.version_number.clear();
			m_luxddns_parm_enc_new.version_number.assign(UrlEncode(parm.version_number.c_str()));

			std::string src_mac(parm.mac_addr);
			std::string enc_mac;

			get_enc_mac(src_mac, enc_mac);
			std::cout << "enc_mac :" << enc_mac << std::endl;
			memset(m_luxddns_parm_enc_new.mac_addr, '\0', sizeof(m_luxddns_parm_enc_new.mac_addr));
			if(enc_mac != "")
				sprintf(m_luxddns_parm_enc_new.mac_addr, "%s", enc_mac.c_str());
		}

		void get_enc_mac(const std::string &src, std::string& dst)
		{
			hl::event_one_off e;
			hl::static_io_service<__mac>().post(boost::bind(&luxddns_parm_manage::do_get_enc_mac, shared_from_this(), boost::ref(src), boost::ref(dst), boost::ref(e)));
			e.wait();

			dst = dst_enc;
		}
		
		void do_get_enc_mac(const std::string &src, std::string& dst, hl::event_one_off& e)
		{
			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, ENC_MAC, src.c_str());
			dw1 = boost::make_shared<data_wr>(send_buf, len, boost::bind(&luxddns_parm_manage::get_enc_mac_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2, boost::ref(e)), boost::ref(hl::static_io_service<__mac>()));
			dw1->request();
		}

		void get_enc_mac_func(bool res, char *recv_buf, hl::event_one_off& e)
		{
			do 
			{
				if (!res)
					break;

				DBG_HTTP_PRINT(0, "ENCODE MAC %s\n", recv_buf);

				char *p = strstr(recv_buf, "value=\"");
				if (p == NULL)
					break;

				p += sizeof("value=\"") - 1;

				dst_enc.clear();
				for (unsigned int i = 0; i < 128; i++)
				{
					if (*(p + i) == '"')
						break;
					dst_enc.push_back(*(p + i));
				}
				e.signal();
				return;
				
			} while (false);
			
			dst_enc = "";
			e.signal();
		}
	};
	
	class luxddns;
	static boost::shared_ptr<luxddns> g_luxddns;
	class luxddns : public boost::enable_shared_from_this<luxddns>
	{
	private:
		boost::shared_ptr<data_wr> dw1;
		boost::shared_ptr<data_wr> dw2;
		boost::asio::coroutine m_cor1;
		boost::asio::coroutine m_cor2;
		boost::asio::steady_timer m_update_timer;
		boost::shared_ptr<luxddns_parm_manage> m_lpm;
		luxddns_callback m_cb;
		bool m_is_update;
		bool m_dead;

	public:
		luxddns() : m_update_timer(hl::default_io_service())
		{
			m_lpm = boost::make_shared<luxddns_parm_manage>();
			m_dead = false;
			m_is_update = false;
		}
	private:
		void get_wan_ip_func(bool res, char *recv_buf)
		{
			if (!res)
			{
				update_ddns(other_err);
				return;
			}

			DBG_HTTP_PRINT(0, "WAN IP : %s\n", recv_buf);
			m_lpm->push_ip_parm(recv_buf);
			update_ddns(success);
		}

		void do_update_ddns_func(bool res, char *recv_buf)
		{
			if (!res)
			{
				update_ddns(other_err);
				return;
			}

			DBG_HTTP_PRINT(0, "UP BODY %s\n", recv_buf);
			int body = atoi(recv_buf);
			if (body == 8 || body == 9)
				update_ddns(success);
			else if (body == 2)
				update_ddns(mac_err);
			else
				update_ddns(other_err);
		}

		void add_ddns_func(bool res, char *recv_buf)
		{
			if (!res)
			{
				update_ddns(other_err);
				return;
			}

			DBG_HTTP_PRINT(0, "ADD BODY %s\n", recv_buf);

			int body = atoi(recv_buf);

			if (body == 10)
				update_ddns(register_success);
			else if (body == 8 || body == 9)
				update_ddns(success);
			else if (body == 1)
				update_ddns(hostname_err);
			else if (body == 2)
				update_ddns(mac_err);
			else if (body == 7)
				update_ddns(hostname_used);
			else
				update_ddns(other_err);
		}

		void remove_ddns_func(bool res, char *recv_buf)
		{
			DBG_HTTP_PRINT(0, "RM BODY %s\n", recv_buf);
			update_ddns(success);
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

				g_luxddns.reset();
			}
		}

		void start_update_ddns(const luxddns_parm& parm, luxddns_callback cb)
		{
			if (m_is_update)
			{
				cb(other_err);
				return;
			}

			m_is_update = true;
			m_cb = cb;
			m_lpm->lock_parm();
			m_lpm->push_new_lux_parm(parm);
			update_ddns();
		}

#include <boost/asio/yield.hpp>
		void update_ddns(e_luxddns res = success)
		{
			if (m_dead)
				return;

			reenter(m_cor1)
			{
				while (true)
				{
					do
					{
						yield get_wan_ip(boost::bind(&luxddns::get_wan_ip_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2));
						if (res != success)
						{
							m_cb(res);
							break;
						}

						if (!m_lpm->comp_lux_parm())
						{
							yield add_ddns(boost::bind(&luxddns::add_ddns_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2));
							if (res == success || res == register_success)
								m_lpm->store_lux_parm();
							m_cb(res);
						}
						else
						{
							yield do_update_ddns(boost::bind(&luxddns::do_update_ddns_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2));
							m_cb(res);
						}
					}while (false);

					m_lpm->unlock_parm();
					m_is_update = false;
					yield;
				}
			}
		}
#include <boost/asio/unyield.hpp>
	private:
		void get_wan_ip(func_type cb)
		{
			if (m_dead)
				return;

			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, CURRENT_IP, m_lpm->m_luxddns_parm_enc_new.version_number.c_str());
			dw1 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw1->request();
		}

		void do_update_ddns(func_type cb)
		{
			if (m_dead)
				return;

			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, UPDATE_DDNS, m_lpm->m_luxddns_parm_enc_new.mac_addr, m_lpm->m_ip.c_str(), 
														m_lpm->m_luxddns_parm_enc_new.version_number.c_str());
			dw1 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw1->request();
		}

		void add_ddns(func_type cb)
		{
			if (m_dead)
				return;

			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, ADD_DDNS, m_lpm->m_luxddns_parm_enc_new.mac_addr, m_lpm->m_luxddns_parm_enc_new.hostname.c_str(), m_lpm->m_ip.c_str(), m_lpm->m_luxddns_parm_enc_new.version_number.c_str());
			dw1 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw1->request();
		}

		void remove_ddns(func_type cb)
		{
			if (m_dead)
				return;

			luxddns_parm parm;
			std::string ip;
			if (!m_lpm->get_parm(parm, ip, true))
			{
				update_ddns(success);
				return;
			}

			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, REMOVE_DDNS, parm.mac_addr, parm.version_number.c_str());
			dw1 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw1->request();
		}

#include <boost/asio/yield.hpp>
	public:
		void loop_update_ddns(bool res = true)
		{
			if (m_dead)
				return;

			reenter(m_cor2)
			{
				while (true)
				{
					yield get_wan_ip_loop(boost::bind(&luxddns::get_wan_ip_loop_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2));
					if (res)
					{
						yield do_update_ddns_loop(boost::bind(&luxddns::do_update_ddns_loop_func, shared_from_this(),  boost::placeholders::_1,  boost::placeholders::_2));
					}

					m_update_timer.expires_from_now(std::chrono::seconds(m_lpm->m_up_cycle * 60));
					m_update_timer.async_wait(boost::bind(&luxddns::loop_update_ddns, shared_from_this(), true));
					yield;
				}
			}
		}
#include <boost/asio/unyield.hpp>
	private:
		void get_wan_ip_loop(func_type cb)
		{
			if (m_dead)
				return;

			luxddns_parm parm;
			std::string ip;
			if (!m_lpm->get_parm(parm, ip))
			{
				loop_update_ddns(false);
				return;
			}

			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, CURRENT_IP, parm.version_number.c_str());
			dw2 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw2->request();
		}

		void do_update_ddns_loop(func_type cb)
		{
			if (m_dead)
				return;

			luxddns_parm parm;
			std::string ip;
			if (!m_lpm->get_parm(parm, ip))
			{
				loop_update_ddns(false);
				return;
			}

			char send_buf[1024] = { '\0' };
			unsigned int len = sprintf(send_buf, UPDATE_DDNS, parm.mac_addr, m_lpm->m_ip.c_str(), 
										m_lpm->m_luxddns_parm_enc_new.version_number.c_str());
			dw2 = boost::make_shared<data_wr>(send_buf, len, cb);
			dw2->request();
		}

		void get_wan_ip_loop_func(bool res, char *recv_buf)
		{
			if (!res)
			{
				loop_update_ddns(false);
				return;
			}

			DBG_HTTP_PRINT(0, "LOOP WAN IP %s\n", recv_buf);
			std::string tmp_ip(recv_buf);
			loop_update_ddns(m_lpm->m_ip != tmp_ip);
		}

		void do_update_ddns_loop_func(bool res, char *recv_buf)
		{
			if (!res)
			{
				loop_update_ddns(false);
				return;
			}

			DBG_HTTP_PRINT(0, "LOOP UP BODY %s\n", recv_buf);
			loop_update_ddns(true);
		}

	};
	
	inline void up_luxddns_internal(const luxddns_parm& parm, luxddns_callback cb)
	{
		if (!g_luxddns)
		{
			g_luxddns = boost::make_shared<luxddns>();
			g_luxddns->loop_update_ddns();
		}
			
		g_luxddns->start_update_ddns(parm, cb);
	}
	
	inline void up_luxddns(const luxddns_parm& parm, luxddns_callback cb)
	{
		if (parm.hostname == "" || strcmp(parm.mac_addr, "") == 0 || parm.version_number == "")
		{
			cb(hostname_err);
			return;
		}

		std::cout << __FUNCTION__ << " " << __LINE__ << "  hostname:" << parm.hostname << std::endl;
		std::cout << __FUNCTION__ << " " << __LINE__ << "  mac_addr:" << parm.mac_addr << std::endl;
		std::cout << __FUNCTION__ << " " << __LINE__ << "  version_number:" << parm.version_number << std::endl;
        
		hl::default_io_service().post(boost::bind(&up_luxddns_internal, parm, cb));
	}
	inline void stop_luxddns_internal()
	{
		if (g_luxddns)
			g_luxddns->stop_update_ddns();
	}
	inline void stop_luxddns()
	{
		hl::default_io_service().post(boost::bind(&stop_luxddns_internal));
	}
}
