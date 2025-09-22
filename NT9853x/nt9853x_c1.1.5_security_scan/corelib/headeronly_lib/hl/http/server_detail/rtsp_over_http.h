#pragma once

#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/asio/coroutine.hpp>
#include <functional>
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>

#include <hl/strand.h>
#include <hl/socket.h>

namespace hl
{
	namespace http
	{
		class rtsp_over_http : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<rtsp_over_http>
		{
			void connect()
			{
				boost::asio::ip::tcp::resolver::query query("127.0.0.1", "6969");
				_resolver.async_resolve(query, std::bind(&rtsp_over_http::on_connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void on_connect(const boost::system::error_code& error, const boost::asio::ip::tcp::resolver::iterator& endpoints)
			{
				if (error)
				{
					//printf("%s\n", error.message().c_str());
					close();
					return;
				}

				boost::asio::async_connect(_rtsp_sock, endpoints, std::bind(&rtsp_over_http::go, shared_from_this(), std::placeholders::_1, 0));
			}

			void close()
			{
				if (_dead)
					return;

				_dead = true;

				if (_sock)
					_sock->close();

				_rtsp_sock.close();
			}

		public:
			rtsp_over_http(bool is_get, const hl::socket::ptr& sock,
				const boost::shared_ptr<std::vector<char> >& recv_head, const boost::shared_ptr<std::vector<char> >& recv_body)
				: _dead(false), _is_get(is_get), _sock(sock), _recv_head(recv_head), _recv_body(recv_body),
				_rtsp_sock(get_strand()), _resolver(get_strand())
			{

			}

			void start()
			{
				HL_STRAND_ENSURE(&rtsp_over_http::start, shared_from_this());
				go();
			}

#include <boost/asio/yield.hpp>
			void go(const boost::system::error_code& error_code = boost::system::error_code(), size_t bytes_transferred = 0)
			{
				if (_dead)
					return;

				if (error_code)
				{
					//printf("%s\n", error_code.message().c_str());
					close();
					return;
				}

				reenter(this)
				{
					yield connect();
					yield boost::asio::async_write(_rtsp_sock, boost::asio::buffer(_recv_head->data(), _recv_head->size()),
						std::bind(&rtsp_over_http::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

					if (_recv_body->size())
					{
						yield boost::asio::async_write(_rtsp_sock, boost::asio::buffer(_recv_body->data(), _recv_body->size()),
							std::bind(&rtsp_over_http::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					}

					if (_is_get)
					{
						for (;;)
						{
							yield _rtsp_sock.async_read_some(boost::asio::buffer(_send_buffer, 4 * 1024), std::bind(&rtsp_over_http::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
							yield _sock->async_write(boost::asio::buffer(_send_buffer, bytes_transferred),
								HL_STRAND_BIND(&rtsp_over_http::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
						}
					}
					else
					{
						for (;;)
						{
							yield _sock->async_read_some(boost::asio::buffer(_send_buffer, 4 * 1024), HL_STRAND_BIND(&rtsp_over_http::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
							yield boost::asio::async_write(_rtsp_sock, boost::asio::buffer(_send_buffer, bytes_transferred),
								HL_STRAND_BIND(&rtsp_over_http::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
						}
					}
				}
			}
#include <boost/asio/unyield.hpp>

		private:
			bool _dead;
			bool _is_get;
			hl::socket::ptr _sock;

			boost::shared_ptr<std::vector<char> > _recv_head;
			boost::shared_ptr<std::vector<char> > _recv_body;
			char _send_buffer[4 * 1024];

			boost::asio::ip::tcp::socket _rtsp_sock;
			boost::asio::ip::tcp::resolver _resolver;
		};
	}
}
