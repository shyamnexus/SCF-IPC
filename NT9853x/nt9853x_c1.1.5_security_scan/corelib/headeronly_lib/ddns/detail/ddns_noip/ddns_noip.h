#pragma once

#include <hl/net_driver.h>
#include <hl/strand.h>
#include <ddns/detail/ddns_dbg.h>
#include <ddns/detail/base64.h>

#include <boost/asio.hpp>
#include <boost/format.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio/steady_timer.hpp>

#include <string>
#include <iostream>

#define DDNS_CAMPLUS_NOIP_DBG(...) DDNS_DBG("DDNS_CAMPLUS_NOIP", ##__VA_ARGS__)

namespace ddns_noip
{
	enum update_result
	{
		succes,
		badauth,
		abuse, //用户名滥用，被阻止
		service_error
	};

	struct noip_ddns_param
	{
		std::string hostname;
		std::string username;
		std::string password;
		std::string IPaddr;
		std::function<void(update_result)> callback;
		unsigned int time_out;
	}; 

	class updater : public hl::strand::cpu, public std::enable_shared_from_this<updater>
	{
		class impl : public hl::strand::cpu, public std::enable_shared_from_this<impl>, public boost::asio::coroutine
		{
			bool _dead{ false };
			noip_ddns_param _hp;
			std::string _host{ "dynupdate.no-ip.com" };
			boost::asio::steady_timer _timer{ get_strand() };
			boost::asio::ip::tcp::resolver _resolver{ get_strand() };
			boost::asio::ssl::context _ctx{ boost::asio::ssl::context::sslv23 };
			boost::asio::ssl::stream<boost::asio::ip::tcp::socket> _socket{ get_strand(), _ctx};

			std::string _send_buffer;
			char _recv_buffer[4096];
			size_t _recv_len{ 0 };

			void resolver()
			{
				boost::asio::ip::tcp::resolver::query query(_host, "443");
				_resolver.async_resolve(query, std::bind(&impl::connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void connect(const boost::system::error_code& error, const boost::asio::ip::tcp::resolver::results_type& endpoints)
			{
				if (error)
				{
					go(error);
					return;
				}

				boost::asio::async_connect(_socket.lowest_layer(), endpoints, std::bind(&impl::handshake, shared_from_this(), std::placeholders::_1));
			}

			void handshake(const boost::system::error_code& error)
			{
				if (_dead)
					return;

				if (error)
				{
					go(error);
					return;
				}

				_socket.async_handshake(boost::asio::ssl::stream_base::client, std::bind(&impl::go, shared_from_this(), std::placeholders::_1, 0));
			}

			void write()
			{
				if (_hp.IPaddr.empty())
				{
					boost::format body("GET /nic/update?hostname=%1% HTTP/1.1\r\nHost: %2%\r\nAuthorization: Basic %3%\r\nUser-Agent: Company DeviceName-Model/FirmwareVersionNumber maintainer-contact@example.com\r\n\r\n");
					body% _hp.hostname% _host% ddns::base64_encode((boost::format("%1%:%2%") % _hp.username % _hp.password).str());
					_send_buffer = body.str();
				}
				else
				{
					boost::format body("GET /nic/update?hostname=%1%&myip=%2% HTTP/1.1\r\nHost: %3%\r\nAuthorization: Basic %4%\r\nUser-Agent: Company DeviceName-Model/FirmwareVersionNumber maintainer-contact@example.com\r\n\r\n");
					body% _hp.hostname% _hp.IPaddr% _host% ddns::base64_encode((boost::format("%1%:%2%") % _hp.username % _hp.password).str());
					_send_buffer = body.str();
				}
				
                DDNS_CAMPLUS_NOIP_DBG("impl send :\n%1%", _send_buffer);
				boost::asio::async_write(_socket, boost::asio::buffer(_send_buffer), std::bind(&impl::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void on_timer()
			{
				if (_dead)
					return;

                DDNS_CAMPLUS_NOIP_DBG("impl up time out");
				close(service_error);
			}

			void close(update_result result)
			{
				if (!_dead)
				{
					_dead = true;
					_timer.cancel();
					_socket.lowest_layer().close();

					if (_hp.callback)
					{
						_hp.callback(result);
						_hp.callback = NULL;
					}
				}
			}

#include <boost/asio/yield.hpp>
			void go(const boost::system::error_code& error_code = boost::system::error_code(), size_t bytes_transferred = 0)
			{
				if (_dead)
					return;

				if (error_code)
				{
                    DDNS_CAMPLUS_NOIP_DBG("error_code : %1%", error_code.message());
					close(service_error);
					return;
				}

				reenter(this)
				{
					_timer.expires_from_now(boost::chrono::seconds(_hp.time_out));
					_timer.async_wait(std::bind(&impl::on_timer, shared_from_this()));

					yield resolver();
					yield write();

					for (;;)
					{
						yield _socket.async_read_some(boost::asio::buffer((char*)_recv_buffer + _recv_len, 4096 - _recv_len),
							std::bind(&impl::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

						_recv_len += bytes_transferred;
						if (_recv_len >= 4096)
						{
                            DDNS_CAMPLUS_NOIP_DBG("recv msg too length");
							close(service_error);
							return;
						}

						*(_recv_buffer + _recv_len) = '\0';
                        DDNS_CAMPLUS_NOIP_DBG("impl recv :\n%1%", _recv_buffer);
						{
							char* p = strstr(_recv_buffer, "\r\n\r\n");
							if (!p)
								continue;

							if (strstr(_recv_buffer, "401 Authorization Required"))
							{
								DDNS_CAMPLUS_NOIP_DBG("Authorization fail");
								close(service_error);
								return;
							}
		
							char* cl = strstr(_recv_buffer, "Transfer-Encoding:");
							if (!cl)
							{
                                DDNS_CAMPLUS_NOIP_DBG("no Transfer-Encoding");
								close(service_error);
								return;
							}

							char* s = strstr(p + sizeof("\r\n\r\n") - 1, "\r\n");
							unsigned int length = 0;
							std::string offset = std::string(p + sizeof("\r\n\r\n") - 1, s);
							int i = offset.length();
							for (auto it : offset)
							{
								if(it >= '0' && it <= '9')
									length += static_cast<unsigned int>((it - '0') * pow(16, (--i)));
								else if(it >= 'a' && it <= 'f')
									length += static_cast<unsigned int>((it - 'a' + 0xa) * pow(16, (--i)));
								else if(it >= 'A' && it <= 'F')
									length += static_cast<unsigned int>((it - 'A' + 0xa) * pow(16, (--i)));
								else
								{
									DDNS_CAMPLUS_NOIP_DBG("size error");
									close(service_error);
									return;
								}
							}

							offset.clear();
							offset.append(s + sizeof("\r\n") - 1, s + sizeof("\r\n") - 1 + length - 2);
							size_t record_index = 0;
							std::string result;
							for (;;)
							{
								size_t index = offset.find("\n", record_index);
								if (index == std::string::npos)
								{
									if (record_index != offset.length())
										index = offset.length();
								}

								for (char* it = (char*)(offset.data() + record_index); it < (char*)(offset.data() + index); ++it)
								{
									if (*it == ' ')
									{
										result.append((char*)(offset.data() + record_index), it);
										break;
									}
								}

								if (result.empty())
									result.append((char*)(offset.data() + record_index), (char*)(offset.data() + index));
													
								if (index == offset.length())
									break;
								else
									record_index = index + 1;
							}

							if (result == "nochg" || result == "good")
								close(succes);
							else if (result == "badauth")
								close(badauth);
							else if (result == "abuse")
								close(abuse);
							else
								close(service_error);
						}
					}
				}
			}
#include <boost/asio/unyield.hpp>

		public:
			impl(const noip_ddns_param& hp) : _hp(hp)
			{
				memset(_recv_buffer, 0, 4096);

				if (!SSL_set_tlsext_host_name(_socket.native_handle(), _host.c_str()))
					DDNS_CAMPLUS_NOIP_DBG("SSL_set_tlsext_host_name fail");
			}

			void start()
			{
				HL_STRAND_ENSURE(&impl::start, shared_from_this());
				go();		
			}
		};

		std::shared_ptr<impl> _impl;
	public:
		updater(const noip_ddns_param& hp) : _impl(std::make_shared<impl>(hp)) {}

		void start()
		{
			_impl->start();
		}
	};
}

