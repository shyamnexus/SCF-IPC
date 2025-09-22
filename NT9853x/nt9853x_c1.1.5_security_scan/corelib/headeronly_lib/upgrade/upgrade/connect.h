#pragma once 

#include <boost/asio.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/function.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio/ssl/stream.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/assert.hpp>
#include <boost/function.hpp>
#include <boost/ref.hpp>
#include <boost/format.hpp>
#include <boost/utility/string_view.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/algorithm/string.hpp>
#include <vector>

namespace firmware_upgrade
{
	typedef hl::strand::callback<void(boost::tribool tribool, unsigned int total_size, const hl::shared_buffer& data)> connect_callback_type;

	struct net_connect : public hl::strand::cpu, public boost::enable_shared_from_this<net_connect>
	{
	private:
		boost::asio::steady_timer _timer;
    	boost::asio::ssl::context _ctx;
		boost::asio::ssl::stream<boost::asio::ip::tcp::socket> _socket_ssl;
		boost::asio::ip::tcp::socket _socket;
		boost::asio::ip::tcp::resolver _resolver;

		std::string _ip;
		std::string _port;
		bool _is_ssl;
		std::string _url;
		std::string _range;
		std::string _certificate;

		int _tick;
		bool _dead;
		unsigned int _len;
		boost::shared_ptr<std::vector<char> > _buf;

		boost::asio::ip::tcp::resolver::iterator _ep;
		boost::asio::coroutine _cor;
	
		connect_callback_type _cb;
		unsigned int _body_size;
		
		void start_time()
		{
			_timer.expires_after(std::chrono::seconds(1));
			_timer.async_wait(HL_STRAND_BIND(&net_connect::on_time, shared_from_this()));
		}

		void on_time()
		{
			if (_dead)
				return;

			if (++_tick >= 3)
				stop();
			else
				start_time();
		}

		void resolve()
		{
			_resolver.async_resolve(_ip, _port, HL_STRAND_BIND(&net_connect::resolve_handle, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void resolve_handle(const boost::system::error_code& ec, const boost::asio::ip::tcp::resolver::results_type& ep)
		{
			if (ec || ep.empty() || _dead)
			{
				if(ec)
					std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << ec.message() << std::endl;
				if(ep.empty())
					std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << "results are empty\n";

				stop();
				return;
			}

			_ep = ep;
			go_interval(ec);
		}

		void connect()
		{
			if (_is_ssl)
				_socket_ssl.lowest_layer().async_connect(*_ep, HL_STRAND_BIND(&net_connect::go_interval, shared_from_this(), std::placeholders::_1, 0));
			else
				_socket.async_connect(*_ep, HL_STRAND_BIND(&net_connect::go_interval, shared_from_this(), std::placeholders::_1, 0));
		}
		
		void write()
		{
			std::cout.write(_buf->data(), _buf->size());

			if(_is_ssl)
			_socket_ssl.async_write_some(boost::asio::buffer((*_buf)), HL_STRAND_BIND(&net_connect::go_interval, shared_from_this(), std::placeholders::_1,0));
			else
			boost::asio::async_write(_socket, boost::asio::buffer((*_buf)), HL_STRAND_BIND(&net_connect::go_interval, shared_from_this(), std::placeholders::_1, 0));
		}

		unsigned int parse_len(size_t pos)
		{
			(*_buf)[pos] = '\0';
			boost::string_view sv(&_buf->front(), pos);
			size_t http_pos = sv.find("HTTP/");
			if (http_pos == boost::string_view::npos)
				return 0;
			
			http_pos += 8;
			if (http_pos >= pos)
				return 0;

			while ((*_buf)[http_pos] == ' ')
			{
				http_pos++;
			}

			if (http_pos + 2 >= pos)
				return 0;

			if (_range.empty())
			{
				if (!((*_buf)[http_pos] == '2'&& (*_buf)[http_pos + 1] == '0' &&(*_buf)[http_pos + 2] == '0'))
					return 0;
			}
			else
			{
				if (!((*_buf)[http_pos] == '2'&& (*_buf)[http_pos + 1] == '0' &&(*_buf)[http_pos + 2] == '6'))
					return 0;
			}

			boost::iterator_range<boost::string_view::const_iterator> ifind_first;
			ifind_first = boost::algorithm::ifind_first(sv, "Content-Length", std::locale());

			if (ifind_first.empty())
				return 0;

			size_t len_pos = ifind_first.end() - _buf->data();

			while ((*_buf)[len_pos] == ' ')
			{
				len_pos++;
			}
			if ((*_buf)[len_pos] == ':')
			{
				len_pos++;
			}
			else
			{
				std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << "the data isn't standard,can't find the \':\'\n";
				return 0;
			}
			while ((*_buf)[len_pos] == ' ')
			{
				len_pos++;
			}

			unsigned int msg_size = 0;
			try
			{
				char tmp[16] = { 0 };

				for (int i = 0; i < 15; i++)
				{
					if ((*_buf)[len_pos] >= '0' && (*_buf)[len_pos] <= '9')
					{
						tmp[i] = (*_buf)[len_pos];
						len_pos++;
					}
					else
						break;
				}
				msg_size = boost::lexical_cast<unsigned int>(tmp);
			}
			
			catch (const boost::bad_lexical_cast& e)
			{
				std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << e.what() << std::endl;
			}

			return msg_size;
		}
		
		boost::tribool parse_header(size_t len)
		{
			_len += len;
			boost::string_view sv(&_buf->front(), _len);
			size_t pos = sv.find("\r\n\r\n");
			if (pos == boost::string_view::npos)
			{
				if (_len == _buf->size())
					return false;
				else
					return boost::indeterminate;
			}
			else
			{
				unsigned int msg_size = parse_len(pos);
				_body_size = msg_size;
				pos += 4;
				if (msg_size == 0)
				{
					return false;
				}

				if (_len > pos)
				{
					if (_cb)
						_cb(boost::indeterminate, _body_size, hl::shared_buffer(_buf->data() + pos, _len - pos, _buf));		
				}

				if(msg_size > (_len - pos))
				{
					_len = msg_size - (_len - pos);
					return true;
				}
				else 
					return false;
			}
		}
		
		void pack()
		{
			std::string s = (boost::format("GET %s HTTP/1.1\r\nHOST: %s:%s\r\nAccept: */*\r\n"
				"Range: bytes=%s\r\n\r\n") % _url % _ip % _port % _range).str();

			_buf->resize(s.size());
			std::copy(s.begin(), s.end(), _buf->begin());	
		}
		
#include <boost/asio/yield.hpp>
		void go_interval(const boost::system::error_code& ec = boost::system::error_code(),size_t len =0)
		{
			if (_dead || ec)
			{
				if (ec)
					std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << ec.message() << std::endl;
				stop();
				return;
			}
			_tick = 0;
			reenter(_cor)
			{
				start_time();
				std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << "start resolve\n";
				yield resolve();
				std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << "resolve ok\n";
				yield connect();
				std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << "connect ok\n";
				if(_is_ssl)
				{					
					_ctx.load_verify_file(_certificate);
					_socket_ssl.set_verify_mode(boost::asio::ssl::verify_peer);
					_socket_ssl.set_verify_callback(boost::asio::ssl::rfc2818_verification(_ip));
				yield _socket_ssl.async_handshake(boost::asio::ssl::stream_base::client, HL_STRAND_BIND(&net_connect::go_interval, shared_from_this(), std::placeholders::_1,0));
				}
				
				pack(); 
				
				yield write();
				
				_buf->resize(64 * 1024);
				std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << "start read\n";
				while (true)
				{
					if (_is_ssl)
						yield _socket_ssl.async_read_some(boost::asio::buffer(&_buf->front(), _buf->size() - _len), HL_STRAND_BIND(&net_connect::go_interval, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					else
						yield _socket.async_read_some(boost::asio::buffer(&_buf->front(), _buf->size() - _len), HL_STRAND_BIND(&net_connect::go_interval, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					boost::tribool ret = parse_header(len);
					if (ret == true)
						break;
					else if (ret == false)
					{
						std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << "the http message is not standard\n";
						std::cout.write(_buf->data(), _len);
						stop();
						_len = 0;
						return;
					}
					else
					{
						if (_len > 8 * 1024)
						{
							stop();
							_len = 0;
							return;
						}
						continue;
					}
				}

				yield;
				while (_len>0)
				{
					_buf = boost::make_shared<std::vector<char> >();
					_buf->resize(1024 * 64);

					if (_is_ssl)
					{
						yield _socket_ssl.async_read_some(boost::asio::buffer((*_buf)), HL_STRAND_BIND(&net_connect::go_interval, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					}					
					else
					{					
						yield _socket.async_read_some(boost::asio::buffer((*_buf)), HL_STRAND_BIND(&net_connect::go_interval, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					}
					
					_len -= len;

					if (_cb)
					{
						yield _cb(boost::indeterminate, _body_size, hl::shared_buffer(_buf->data(), len, _buf));
					}
				}
				stop(true);
			}
		}
#include <boost/asio/unyield.hpp>

	public:
		net_connect(const std::string& ip, const std::string& port, bool is_ssl, const std::string& url, const std::string& range, const std::string& certificate, const connect_callback_type& cb): _timer(get_strand()), _ctx(boost::asio::ssl::context::sslv23),
		_socket_ssl(get_strand(), _ctx), _socket(get_strand()), _resolver(get_strand())
		{
			_ip = ip;
			_port = port;
			_is_ssl = is_ssl;
			_url = url;
			_range = range;
			_certificate = certificate;
			_tick = 0;
			_dead = false;
			_len = 0;
			_cb = cb;
			_body_size = 0;

			_buf = boost::make_shared<std::vector<char> >();
		}

		void read()
		{
			HL_STRAND_ENSURE(&net_connect::read, shared_from_this());
			
			go_interval();
		}

		void stop(bool ret = false)
		{
			HL_STRAND_ENSURE(&net_connect::stop, shared_from_this(), ret);

			if (!_dead)
			{
				std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << "stop\n";
				_dead = true;
				_resolver.cancel();
				_timer.cancel();
				_socket.close();
				_socket_ssl.lowest_layer().close();
				if (_cb)
				{
					if (ret)
						_cb(true, _body_size, hl::shared_buffer());
					else
						_cb(false, _body_size, hl::shared_buffer());
					_cb = NULL;
				}	
			}
		}

		void go()
		{
			HL_STRAND_ENSURE(&net_connect::go, shared_from_this());

			std::cout << "[connect.h]" << "<" << __LINE__ << ">:" << "go\n";
			go_interval();
		} 
	};
}
