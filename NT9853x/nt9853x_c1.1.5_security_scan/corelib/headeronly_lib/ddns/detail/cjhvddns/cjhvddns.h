#pragma once

#include <boost/asio.hpp>
#include <boost/asio/coroutine.hpp>
#include <ddns/detail/base64.h>
#include <iostream>
#include <string>
#include <thread>
#include <sl/std/memory>
#include <sl/std/functional>
#include <hl/strand.h>

namespace ddns
{
	namespace cjhv_ddns
	{
		struct ddns_param_t
		{
			std::string username;
			std::string userpwd;
			std::string mac;
			std::string host;
			std::string port;
			std::function<void(int)> callback;
		};

		enum ENUM_RESP_ERRORS
		{
			RESP_OK = 0,               /* -0 - Success */
			RESP_WRONG_PASSWD = -1,    /* -1 - Password is wrong */
			RESP_CONFICT_IP = -2,    /* -2 - Conflict IP address, is normal responses */
			RESP_NO_DOMAIN = -3,    /* -3 - Not using domain name */
			RESP_FREQ_REQ = -4,    /* -4 - Frequent request, Request within one minutee */
			RESP_DATABASE_ERR = -11,   /* -11 - Server database error */
			RESP_MAC_ERR = -12,   /* -12 - Not available mac address*/
			RESP_OTHER_ERR = -99,   /* -99 - other errors*/
		};

		namespace __detail
		{ 
			inline std::string to_String(int t) noexcept {
				std::ostringstream stream;
				stream << t;
				return stream.str();
			}

			struct client : public std::enable_shared_from_this<client>, public hl::strand::cpu, public boost::asio::coroutine 
			{
				boost::asio::ip::tcp::socket _sock;
				boost::asio::ip::tcp::resolver _resolve;
				ddns::cjhv_ddns::ddns_param_t _pddpt;
				boost::asio::steady_timer _timer;
				bool _dead{};

				std::string _send_message = "POST /cgi-bin/ddns.cgi HTTP/1.1\r\n" \
					"HOST: hellocctv.biz\r\n" \
					"content-type: text/plain\r\n" \
					"content-length: ";

				std::string _receive_message;

				client(const ddns_param_t& _pddpt1) : _sock(get_strand()), _resolve(get_strand()), _timer(get_strand())
				{
					fill_send_message(_pddpt1);
					_pddpt = _pddpt1;
					_receive_message.resize(4096);
				}

				void start()
				{
					HL_STRAND_ENSURE(&client::start, shared_from_this());
					_resolve.async_resolve(_pddpt.host, _pddpt.port, std::bind(&client::resolve_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				}

				~client()
				{
					_sock.cancel();
					_resolve.cancel();
					std::cout << "de-construction~" << std::endl;
				}

				void close(int cb)
				{
					if (!_dead)
					{
						_dead = true;
					}
					_timer.cancel();

					if(_pddpt.callback)
						_pddpt.callback(cb);
				}

				void on_timer()
				{
					if (_dead)
						return;

					close(RESP_OTHER_ERR);
				}

				void resolve_handler(const boost::system::error_code& error, boost::asio::ip::tcp::resolver::results_type results)
				{
					if (_dead)
					{
						return;
					}

					if (error || results.empty())
					{
						std::cout << "[" << __FUNCTION__ << "]<" << __LINE__ << ">:async resolve fail : " << error.message().c_str() << std::endl;
						
						close(RESP_OTHER_ERR);
					}

					boost::asio::async_connect(_sock,results, std::bind(&client::go, shared_from_this(), std::placeholders::_1, 1));
				}

			#include <boost/asio/yield.hpp>
				void go(const boost::system::error_code& error, size_t bytes_transferred)
				{
					if (_dead)
						return;

					if (error || !bytes_transferred)
					{
						std::cout << "connect handler error code: " << error.message() << std::endl;
						
						close(RESP_OTHER_ERR);
					}

					reenter(this)
					{
						_timer.expires_after(std::chrono::seconds(60));
					
						_timer.async_wait(std::bind(&client::on_timer, shared_from_this()));

						yield boost::asio::async_write(_sock, boost::asio::buffer(_send_message), std::bind(&client::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
						std::cout << "send: " << _send_message << std::endl;
						std::cout << "send len: " << bytes_transferred << std::endl;

						yield _sock.async_read_some(boost::asio::buffer(_receive_message), std::bind(&client::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

						std::cout << "received: " << _receive_message << std::endl;
						std::cout << "received len: " << bytes_transferred << std::endl;
						std::cout << "read_handler error code: " << error.message() << std::endl;
						
						close(get_error_num(_receive_message));
					}
				}
			#include <boost/asio/unyield.hpp>

				void fill_send_message(const ddns_param_t& _pddpt)
				{
					std::string tmpbuf = "t=" + _pddpt.username + "&passwd=" + _pddpt.userpwd + "&mac=" + _pddpt.mac;

					std::string base64buf = ddns::base64_encode(tmpbuf);

					_send_message = _send_message + to_String(base64buf.size()) + "\r\n\r\n" + base64buf;
				}

				int get_error_num(std::string data)
				{
					int err;
					if (!data.find("200 OK"))
					{
						std::cout << "Connected Failed!" << std::endl;
						err = -1;
					}
					else if (data.find("ERROR"))
					{
						std::string res = data.assign(data, data.find_last_of(" ", -1), 4);
						std::cout << "The error code :" << res << "means : ";
						int ec = atoi(res.c_str());
						err = ec;
					}
					else if (data.find("OK"))
					{
						err = 0;
					}
					else
					{
						err = -99;
					}
					
					return err;
				}
			};
		}

		void cjhv_test(ddns::cjhv_ddns::ddns_param_t pddpt)
		{
			std::shared_ptr<ddns::cjhv_ddns::__detail::client> t = std::make_shared<ddns::cjhv_ddns::__detail::client>(pddpt);
			t->start();
		}
	}
}
