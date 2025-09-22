#pragma once
#include <boost/assert.hpp>
#include <boost/function.hpp>
#include <boost/ref.hpp>
#include <boost/format.hpp>
#include <boost/utility/string_view.hpp>
#include <iostream>
#include <boost/asio.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/logic/tribool.hpp>




#include "speco_ddns_api.h"
#include "service.h"

namespace speco_ddns
{
#pragma once
#define PRINT_UPGRADE(pszModeName, pszFmt, ...) \
    fprintf(stderr, "[%s]F:%s, L:%d " pszFmt, pszModeName, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#define PRINT_DEBUG(pszFmt,...)\
	PRINT_UPGRADE("http",pszFmt,##__VA_ARGS__)
	struct net_connect :public boost::enable_shared_from_this<net_connect>
	{
	private:

		boost::asio::io_service& _ios;
		boost::asio::steady_timer _timer;
		boost::asio::ip::tcp::socket _socket;
		boost::asio::ip::tcp::resolver _resovler;

		std::string _ip;
		std::string _port;
		std::string _url;

		int _tick;
		bool _dead;
		unsigned int _len;
		std::vector<char> _buf;
		char _result[4];

		boost::asio::ip::tcp::resolver::iterator _ep;
		boost::asio::coroutine _cor;

		std::function<void(boost::tribool, const char*, size_t len, const char* error_code)> _cb;

		void pack(const std::string& url)
		{
			boost::format head("GET %s HTTP/1.1\r\nHOST: %s\r\nAccept: */*\r\n\r\n");
			head% url;
			head% _ip;

			_buf.resize(head.size());
			memcpy(&_buf.front(), head.str().c_str(), head.size());
			std::cout.write(&_buf.front(), _buf.size()) << std::endl;
		}

		unsigned int parse_len(size_t pos)
		{
			boost::string_view sv(&_buf.front(), pos);
			size_t http_pos = sv.find("HTTP/");
			if (http_pos == boost::string_view::npos)
			{
				return 0;
			}
			http_pos += 8;
			if (http_pos >= pos)
				return 0;
			while (_buf[http_pos] == ' ')
			{
				http_pos++;
			}

			if (http_pos + 2 >= pos)
				return 0;
			int i;
			for (i = 0; i < 3; i++)
			{
				if (!(_buf[http_pos] >= '0' && _buf[http_pos] <= '9'))
					return 0;
				else
				{
					_result[i] = _buf[http_pos];
					http_pos++;
				}
			}

			size_t len_pos = sv.find("Content-Length");
			if (len_pos == boost::string_view::npos)
				return 0;

			len_pos = len_pos + 14;
			while (_buf[len_pos] == ' ')
			{
				len_pos++;
			}
			if (_buf[len_pos] == ':')
			{
				len_pos++;
			}
			else
			{
				std::cout << "[speco_ddns]: the data isn't standard,can't find the \':\'\n";
				return 0;
			}
			while (_buf[len_pos] == ' ')
			{
				len_pos++;
			}
			char tmp[16] = {};

			for (int i = 0; i < 15; i++)
			{
				if (_buf[len_pos] >= '0' && _buf[len_pos] <= '9')
				{
					tmp[i] = _buf[len_pos];
					len_pos++;
				}
				else
					break;
			}
			unsigned int msg_size = atoi(tmp);
			return msg_size;
		}

		boost::tribool parse_header(size_t len)
		{
			_len += len;//recv len
			boost::string_view sv(&_buf.front(), _len);
			size_t pos = sv.find("\r\n\r\n");
			if (pos == boost::string_view::npos)
			{
				if (_len == _buf.size())
					return false;
				else
					return boost::indeterminate;
			}
			else
			{
				unsigned int msg_size = parse_len(pos);//file length
				pos += 4;//header length
				if (msg_size == 0)
				{
					return false;
				}

				std::cout << "the recv :\n";
				std::cout.write(&_buf.front(), pos);//printf header

				if (_len > pos)
				{
					BOOST_ASSERT(_cb);
					_cb(boost::indeterminate, &_buf.front() + pos, _len - pos, _result);
				}
				_len = msg_size - (_len - pos);
				return true;
			}
		}

		void start_time()
		{
			_timer.expires_from_now(std::chrono::seconds(10));
			_timer.async_wait(std::bind(&net_connect::on_time, shared_from_this()));
		}

		void on_time()
		{
			if (_dead)
				return;

			if (++_tick >= 3)
			{
				std::cout << "[speco_ddns]: time out\n";
				stop();
			}
			else
				start_time();
		}

		void resolve()
		{
			boost::asio::ip::tcp::resolver::query query(_ip.c_str(), _port.c_str());
			_resovler.async_resolve(query, std::bind(&net_connect::resolve_handle, shared_from_this(), _1, _2));
		}

		void resolve_handle(const boost::system::error_code& ec, boost::asio::ip::tcp::resolver::iterator it)
		{
			if (ec || _dead)
			{
				stop();
				return;
			}
			_ep = it;
			go_interval(ec);

		}

		void connect()
		{
			_socket.async_connect(*_ep, std::bind(&net_connect::go_interval, shared_from_this(), _1, 0));
		}

		void write()
		{

			boost::asio::async_write(_socket, boost::asio::buffer(_buf), std::bind(&net_connect::go_interval, shared_from_this(), _1, 0));
		}

#include <boost/asio/yield.hpp>
		void go_interval(const boost::system::error_code& ec = boost::system::error_code(), size_t len = 0)
		{
			if (_dead || ec)
			{
				if (ec)
					std::cout << " [speco_ddns]: " << ec.message() << std::endl;
				stop();
				return;
			}
			_tick = 0;

			reenter(_cor)
			{
				start_time();

				yield resolve();

				yield connect();

				pack(_url);
				yield write();

				_buf.resize(4096);
				while (true)
				{
					yield _socket.async_read_some(boost::asio::buffer(&_buf.front(), _buf.size() - _len), std::bind(&net_connect::go_interval, shared_from_this(), _1, _2));
					boost::tribool ret = parse_header(len);

					if (ret == true)
						break;
					else if (ret == false)
					{
						stop();
						_len = 0;
						return;
					}
					else
						continue;
				}
				while (_len > 0)
				{
					if (_len < _buf.size())
						_buf.resize(_len);
					else
						yield _socket.async_read_some(boost::asio::buffer(_buf), std::bind(&net_connect::go_interval, shared_from_this(), _1, _2));

					BOOST_ASSERT(_cb);
					_cb(boost::indeterminate, &_buf.front(), len, _result);
					_len -= len;
				}

				stop(true);
			}
		}
#include <boost/asio/unyield.hpp>



	public:
		net_connect(const std::string& ip, const std::string& port, const std::string& url,
			std::function<void(boost::tribool, const char*, size_t, const char*)> cb, boost::asio::io_service& ios) : _ios(ios), _timer(ios)
			, _socket(ios), _resovler(ios)
		{
			memset(_result, '\0', 4);
			_ip = ip;
			_port = port;
			_url = url;
			_tick = 0;
			_dead = false;
			_len = 0;
			_cb = cb;
			PRINT_DEBUG("[speco_ddns]: create connet! the address : %p\n", this);
		}

		~net_connect()
		{
			PRINT_DEBUG("[speco_ddns]: delete connet!the address : %p\n", this);
		}

	    void stop(bool ret = false)
	    {
			if (!_dead)
			{
				_dead = true;
				_resovler.cancel();
				_timer.cancel();
				_socket.close();
				BOOST_ASSERT(_cb);
				if (ret)
					_cb(true, NULL, 0, _result);
				else
					_cb(false, NULL, 0, _result);
			}
		}

		void go()
		{
			_ios.post(std::bind(&net_connect::go_interval, shared_from_this(), boost::system::error_code(), 0));
		}
	};
    #include <boost/asio/yield.hpp>

	
}
