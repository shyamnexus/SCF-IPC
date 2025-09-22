#pragma once
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/make_shared.hpp>
#include <boost/function.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/bind.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/enable_shared_from_this.hpp>

#include <curl/curl.h>
#include <hl/net_driver.h>
#include <hl/timing.h>
#include <hl/context.h>

#include <iostream>
#include <ddns/detail/ddns_dbg.h>
#include <string.h>

#define DDBS_HIVIEW_DBG(...) DDNS_DBG("ddns_hiview", ##__VA_ARGS__)
#define HIVIEW_DBG

namespace ddns
{
	struct ddns_hiview_param
	{
		std::string user;
		std::string password;
		std::string hostname;
		unsigned int time_out;
		boost::function<void(bool)> callback;
	};

	class ddns_hiview : public hl::context::object
	{
		class impl : public hl::context::object_impl<impl>, public boost::asio::coroutine, public hl::timing::timer
		{
			bool _dead;
			boost::asio::io_context& _ios;

			ddns_hiview_param _dsp;
			std::string _host;
			hl::timing::timer _timer;

			boost::asio::ip::tcp::resolver _resolver;
			boost::asio::ip::tcp::socket _socket;

			std::string _send_buffer;
			char _recv_buffer[4096];

			size_t _recv_len;

			void resolver()
			{
				boost::asio::ip::tcp::resolver::query query(_host, "80");
				_resolver.async_resolve(query, boost::bind(&impl::connect, shared_from_this(), _1, _2));
			}

			void connect(const boost::system::error_code& error, boost::asio::ip::tcp::resolver::iterator endpoints)
			{
				if (_dead)
					return;

				boost::asio::async_connect(_socket, endpoints, boost::bind(&impl::go, shared_from_this(), _1, 0));
			}

			std::string  hiview_curl_escape(CURL* curl, const std::string src)
			{
				std::string des;
				char* destmp = curl_easy_escape(curl, (char*)src.c_str(), src.size());
				des = destmp;

				curl_free(destmp);
				return des;
			}

			void ddns_hiview_curl()
			{
				CURL* curl = curl_easy_init();

				_dsp.hostname = hiview_curl_escape(curl, _dsp.hostname);
				_dsp.user = hiview_curl_escape(curl, _dsp.user);
				_dsp.password = hiview_curl_escape(curl, _dsp.password);
				curl_easy_cleanup(curl);

				return;
			}

			void send_request()
			{
				ddns_hiview_curl();
				boost::format body("GET /dns?hostname=%s.hiview.org&username=%s&password=%s HTTP/1.1\r\nHOST: %s\r\n\r\n");
				body% _dsp.hostname% _dsp.user% _dsp.password% _host;
				_send_buffer = body.str();
				  
#ifdef HIVIEW_DBG
				DDBS_HIVIEW_DBG("ddns_hiview send :\n%1%", _send_buffer);
#endif
				boost::asio::async_write(_socket, boost::asio::buffer(_send_buffer), boost::bind(&impl::go, shared_from_this(), _1, _2));
			}

			void close(bool res = false)
			{
				if (!_dead)
				{
					_dead = true;
					_resolver.cancel();
					_socket.lowest_layer().close();
					_timer.stop();

					if (_dsp.callback)
					{
						_dsp.callback(res);
						_dsp.callback = NULL;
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
					DDBS_HIVIEW_DBG("error_code: %s", error_code.message().c_str());
					close();
					return;
				}

				reenter(this)
				{
					_timer.once(3 * 60 * 1000, boost::bind(&impl::close, shared_from_this(), "error:time out"));

					yield resolver();
					yield send_request();

					for (;;)
					{
						yield _socket.async_read_some(boost::asio::buffer((char*)_recv_buffer + _recv_len, sizeof(_recv_buffer) - _recv_len),
								boost::bind(&impl::go, shared_from_this(), _1, _2));

						_recv_len += bytes_transferred;
						if (_recv_len >= 4096)
						{
							DDBS_HIVIEW_DBG("recv the length more than max size");
							close();
							return;
						}
						
						*(_recv_buffer + _recv_len) = '\0';
						{
							char* p = strstr(_recv_buffer, "\r\n\r\n");
							if (!p)
								continue;

							char* cl = strstr(_recv_buffer, "Content-Length:");
							if (!cl)
							{
								DDBS_HIVIEW_DBG("no Content-Length");
								close();
								return;
							}

							unsigned int body_len = 0;
							sscanf(cl, "%*[^0-9]%i", &body_len);
							if ((_recv_len - (p - _recv_buffer + sizeof("\r\n\r\n") - 1)) < body_len)
								continue;

#ifdef HIVIEW_DBG
							DDBS_HIVIEW_DBG("ddns_hiview recv :\n%1%", _recv_buffer);
#endif
							std::string result = p + sizeof("\r\n\r\n") - 1;

							if (result == "good" || result == "success" || result == "DNS hostname update successful")
								close(true);
							else
								close(false);

							return;
						}
					}
				}
			}
#include <boost/asio/unyield.hpp>

		public:
			impl(const ddns_hiview_param& dsp) : _dead(false), _ios(get_io_context()), _dsp(dsp),
				_host("www.hiview.org"), _resolver(_ios), _socket(_ios), _recv_len(0)
			{
				std::fill(_recv_buffer, _recv_buffer + sizeof(_recv_buffer), 0);
			}

			void start()
			{
				go();
			}

			void stop()
			{
				_dsp.callback = NULL;
				close();
			}
		};

		impl::ptr _p;

	public:
		ddns_hiview(const ddns_hiview_param& dsp) : _p(boost::make_shared<impl>(dsp))
		{
		}

		void start()
		{
			call_in_main(_p, &impl::start);
		}

		void stop()
		{
			call_in_main(_p, &impl::stop);
		}
	};
}
