
// #include <hl/version_check/boost_impl.h>
#include <unistd.h>
#include <errno.h>
#include "securec/securec.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <sys/types.h>
#include <ifaddrs.h>
#include <curl/curl.h>
#include "network.h"
#include "replace_xml.h"

namespace onvif
{
	namespace client
	{
		static int onvifFindNumStr(const char *srcStr, const char *keyStr, const char *endStr, std::string &result)
		{
			if (srcStr == NULL || keyStr == NULL || endStr == NULL)
			{
				return -1;
			}

			const char *start = NULL, *end = NULL;
			start = strcasestr(srcStr, keyStr);
			if (start != NULL && strlen(start) > strlen(keyStr))
			{
				start += strlen(keyStr);
				end = strstr(start, endStr);
				if (end)
				{
					result = std::string(start, end - start);
				}
				else
				{
					return -1;
				}
			}
			else
			{
				return -1;
			}

			return 0;
		}

		TcpServer::TcpServer(const boost::shared_ptr<EventPush_s> &param) : m_param(param), m_socket(event_service::get_io_service()), m_timer(event_service::get_io_service()), m_dead(false)
		{
			memset_s(m_message, MAX_BUFFER_LEN, 0, MAX_BUFFER_LEN);
			m_len = 0;
			port = 0;
		}

		TcpServer::~TcpServer(void) {}

		boost::asio::ip::tcp::socket &TcpServer::get_sock()
		{
			return m_socket;
		}

#include <boost/asio/yield.hpp>

		void TcpServer::start(const boost::system::error_code &ec, std::size_t len)
		{
			if (m_dead)
			{
				return;
			}
			if (ec)
			{
				close();
				return;
			}

			reenter(this)
			{
				start_timer();
				for (;;)
				{
					yield m_socket.async_receive(boost::asio::buffer(m_message + m_len, MAX_BUFFER_LEN - 1 - m_len), boost::bind(&TcpServer::start, shared_from_this(), boost::placeholders::_1, boost::placeholders::_2));
					if (check_message(len))
						return;
				}
			}
		}

#include <boost/asio/unyield.hpp>

		int TcpServer::check_message(std::size_t len)
		{
			m_len += len;
			if (m_len > MAX_BUFFER_LEN - 1)
			{
				close();
				return -1;
			}
			m_message[m_len] = '\0';
			char *p = NULL;
			if ((p = strstr(m_message, "\r\n\r\n")) != NULL)
			{
				std::string length;
				std::size_t m_contentLength = 0, recv_contentLength = 0;
				if (onvifFindNumStr(m_message, "Content-Length:", "\r\n", length) == 0)
				{
					m_contentLength = atoi(length.c_str());
					recv_contentLength = m_len - (p + 4 - m_message);
					if (!m_contentLength || m_contentLength > MAX_BUFFER_LEN || recv_contentLength > m_contentLength)
					{
						close();
						return -1;
					}

					if (recv_contentLength == m_contentLength)
					{
						char *startPtr = NULL;
						startPtr = strstr(m_message, ":NotificationMessage");
						if (startPtr != NULL)
						{
							try
							{
								TcpServer::ipaddress = m_socket.remote_endpoint().address().to_string();
								TcpServer::port = m_socket.remote_endpoint().port();
							}
							catch (std::exception &e)
							{
								close();
								return -1;
							}

							if (m_param && m_param->Alarmfun != NULL)
							{
								std::string temp(m_message + (m_len - m_contentLength));
								std::string msg = onvif::xml_handle::XmlSoapReplace(temp);
								m_param->Alarmfun(msg.c_str(), m_contentLength, TcpServer::ipaddress.c_str(), static_cast<int>(TcpServer::port), m_param->puser);
							}
						}

						close();
						return -1;
					}
				}
				else
				{
					close();
					return -1;
				}
			}
			return 0;
		}

		void TcpServer::close()
		{
			if (!m_dead)
			{
				m_dead = true;
				m_socket.close();
				m_timer.cancel();
				m_param.reset();
			}
		}

		void TcpServer::start_timer()
		{
			try
			{
				boost::asio::socket_base::linger option(true, 0);
				m_socket.set_option(option);
			}
			catch (std::exception &e)
			{
				std::cerr << "m_acceptor: " << e.what() << "\n";
			}

			m_timer.expires_after(std::chrono::seconds(5));
			m_timer.async_wait(boost::bind(&TcpServer::on_timer, shared_from_this()));
		}

		void TcpServer::on_timer()
		{
			if (m_dead)
				return;
			close();
		}

		boost::asio::ip::tcp::endpoint EventServer::get_endpoint(const char *ip, unsigned short port)
		{
			boost::asio::ip::tcp::socket socket(event_service::get_io_service());
			boost::system::error_code ec;
			socket.open(boost::asio::ip::tcp::v4(), ec);
			return boost::asio::ip::tcp::endpoint(boost::asio::ip::make_address(ip), port);
		}

		void EventServer::start_timer()
		{
			m_timer.expires_after(std::chrono::seconds(10));
			m_timer.async_wait(boost::bind(&EventServer::on_timer, shared_from_this()));
		}

		char EventServer::onvif_check_ip_change(std::string &src_ip, std::string &interfacename)
		{
			char status = -1;
			struct ifaddrs *ifAddrStruct = NULL;
			struct ifaddrs *ifa = NULL;
			void *tmpAddrPtr = NULL;
			int ret = getifaddrs(&ifAddrStruct);
			if (ret != 0)
			{
				return status;
			}

			for (ifa = ifAddrStruct; ifa != NULL; ifa = ifa->ifa_next)
			{
				char addressBuffer[INET_ADDRSTRLEN] = {'\0'};
				if (!ifa->ifa_addr)
				{
					continue;
				}
				if (ifa->ifa_addr->sa_family == AF_INET && strcmp(ifa->ifa_name, interfacename.c_str()) == 0)
				{
					// is a valid IP4 Address
					tmpAddrPtr = &((struct sockaddr_in *)ifa->ifa_addr)->sin_addr;
					inet_ntop(AF_INET, tmpAddrPtr, addressBuffer, INET_ADDRSTRLEN);
					const char *s_zeor_ip = "0.0.0.0";
					if (src_ip != addressBuffer)
					{
						status = 0;
						src_ip = addressBuffer;
					}

					if (strcmp(addressBuffer, s_zeor_ip) == 0)
					{
						status = -1;
					}
				}
			}
			if (ifAddrStruct != NULL)
			{
				freeifaddrs(ifAddrStruct);
				ifAddrStruct = NULL;
			}
			return status;
		}

		void EventServer::on_timer()
		{
			if (!onvif_check_ip_change(m_ip, m_interface))
			{
				m_dead = true;
				if (m_tcpserver)
					m_tcpserver->close();

				if (m_acceptor)
					m_acceptor->close();

				m_timer.expires_after(std::chrono::seconds(5));
				m_timer.async_wait(boost::bind(&EventServer::start_internel, shared_from_this()));
			}
			else
				start_timer();
		}

		void EventServer::back_start()
		{
			m_timer.expires_after(std::chrono::seconds(10));
			m_timer.async_wait(boost::bind(&EventServer::start_internel, shared_from_this()));
		}

		void EventServer::go(void)
		{
			if (m_dead)
			{
				return;
			}
#include <boost/asio/yield.hpp>
			reenter(this)
			{
				for (;;)
				{
					m_tcpserver = boost::make_shared<TcpServer>(m_param);
					yield m_acceptor->async_accept(m_tcpserver->get_sock(), boost::bind(&EventServer::go, shared_from_this()));
					m_tcpserver->start();
				}
			}
#include <boost/asio/unyield.hpp>
		}
		void EventServer::start_internel()
		{
			try
			{
				// std::cout << "EventServer:: start_internel m_interface:=%s" << m_interface << "\n";
				onvif_check_ip_change(m_ip, m_interface);
				m_acceptor = boost::shared_ptr<boost::asio::ip::tcp::acceptor>(new boost::asio::ip::tcp::acceptor(event_service::get_io_service(), get_endpoint(m_ip.c_str(), m_port)));
				boost::asio::socket_base::linger option(true, 0);
				m_acceptor->set_option(option);
				m_dead = false;
				start_timer();
				go();
			}
			catch (std::exception &e)
			{
				// std::cerr << "EventServer_start_internel m_acceptor: " << e.what() << "\n";
				m_dead = true;
				m_timer.cancel();
				back_start();
				return;
			}
		}

		void EventServer::start(void)
		{
			event_service::async_call(boost::bind(&EventServer::start_internel, shared_from_this()));
		}

		static size_t file_write_data(void *ptr, size_t size, size_t nmemb, void *userp)
		{
			std::string &strUserp = *(std::string *)userp;
			strUserp.insert(strUserp.end(), (char *)ptr, (char *)ptr + size * nmemb);
			return size * nmemb;
		}
		static size_t read_callback(char *ptr, size_t size, size_t nmemb, void *userdata)
		{

			FILE *readhere = (FILE *)userdata;
			size_t retcode = fread(ptr, size, nmemb, readhere);
			// curl_off_t nread = (curl_off_t)retcode;

			return retcode;
		}

		int ONVIF_ProcessStartFirmwareUpgradeHttpMsg(const onvif::client::DevInfo_s &dev, std::string filePath, const std::string &url)
		{
			CURL *curl;
			// struct curl_httppost* post = NULL;
			// struct curl_httppost* last = NULL;
			curl = curl_easy_init();
			std::string body;
			std::string data;
			if (curl)
			{
				auto fp = fopen(filePath.c_str(), "rb");
				if (fp)
				{
					struct stat st
					{
					};
					if (stat(filePath.c_str(), &st) == -1)
						return -1;
					curl_slist *pList = NULL;
					pList = curl_slist_append(pList, "Content-Type: application/octet-stream");
					pList = curl_slist_append(pList, "Expect:");
					curl_easy_setopt(curl, CURLOPT_HTTPHEADER, pList);
					curl_easy_setopt(curl, CURLOPT_HTTPAUTH, CURLAUTH_ANY);
					curl_easy_setopt(curl, CURLOPT_USERNAME, dev.user.c_str());
					curl_easy_setopt(curl, CURLOPT_PASSWORD, dev.passwd.c_str());
					curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
					curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L); // thread safe requirement
					curl_easy_setopt(curl, CURLOPT_TIMEOUT, 60);
					curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, false);
					curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, false);
					// curl_easy_setopt(curl, CURLOPT_CAINFO, dev_handle->cacert_file);
					curl_easy_setopt(curl, CURLOPT_POST, 1);
					curl_easy_setopt(curl, CURLOPT_READDATA, (void *)fp);
					curl_easy_setopt(curl, CURLOPT_READFUNCTION, read_callback);
					curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, st.st_size);

					// curl_easy_setopt(curl, CURLOPT_CAINFO, dev_handle->cacert_file);
					curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
					curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, file_write_data);
					CURLcode res = curl_easy_perform(curl);
					curl_slist_free_all(pList);
					curl_easy_cleanup(curl);
					fclose(fp);

					if (res != CURLE_OK)
						printf("curl execute fail,%d,%s\n", res, curl_easy_strerror(res));
					else
						return 0;
				}
			}
			return -1;
		}

	}
}