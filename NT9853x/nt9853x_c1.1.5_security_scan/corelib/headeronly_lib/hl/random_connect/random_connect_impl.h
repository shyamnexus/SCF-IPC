#pragma once
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/write.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/ssl/host_name_verification.hpp>
#include <boost/format.hpp>
#include <random>
#include "random_connect.h"

#define DEBUG
namespace random_connect
{
	static void _random_connect_debug(const std::string& func, int line, const std::string& msg = "")
	{
		std::cerr << (boost::format("<RANDOM_CONNECT> [%1%]:[%2%]:%3%") % func % line % msg).str() << std::endl;
	}

	class random_connect_impl : public std::enable_shared_from_this<random_connect_impl>, public boost::asio::coroutine
	{
		enum
		{
			recv_len = 4*1024
		};

		bool _dead{ false };
		boost::asio::ssl::context _ctx{ boost::asio::ssl::context::sslv23 };
		boost::asio::ip::tcp::resolver _resolver;
		boost::asio::ip::tcp::socket _socket;
		boost::asio::ssl::stream<boost::asio::ip::tcp::socket> _ssl_socket;
		boost::asio::steady_timer _timer;
		boost::asio::ip::basic_resolver_iterator<boost::asio::ip::tcp> _it;
		boost::asio::ip::tcp::resolver::results_type _random_eps;
		std::shared_ptr<std::vector<char>> _buff;
		resolver_param _param;
		void on_resolve(const boost::system::error_code& ec,const boost::asio::ip::tcp::resolver::results_type& eps)
		{
			if (_dead)
				return;
			if (ec)
			{
#ifdef DEBUG
				_random_connect_debug(__FUNCTION__, __LINE__, ec.message());
#endif // DEBUG
				if (_param.data_cb)
					_param.data_cb(shared_from_this(), std::make_shared<std::vector<char>>());
				return;
			}

			std::vector<boost::asio::ip::tcp::endpoint> tmpeps;
			if (!eps.empty())
			{
				for (auto it : eps)
				{
					tmpeps.emplace_back(it.endpoint());
				}

				_random_eps = boost::asio::ip::tcp::resolver::results_type::create(tmpeps.begin(), tmpeps.end(), _param.host, _param.port);
			}
			if (_param.is_ssl)
			{
				if (!SSL_set_tlsext_host_name(_ssl_socket.native_handle(), _param.host.c_str()))
					_random_connect_debug(__FUNCTION__, __LINE__, "SSL_set_tlsext_host_name error!");
				try
				{
					_ctx.load_verify_file(_param.verify_file);
					_ssl_socket.set_verify_mode(boost::asio::ssl::context::verify_peer);
					_ssl_socket.set_verify_callback(boost::asio::ssl::host_name_verification(_param.host));
				}
				catch (const boost::system::error_code& ec)
				{
#ifdef DEBUG
					_random_connect_debug(__FUNCTION__, __LINE__, ec.message());
#endif // DEBUG
					if (_param.data_cb)
						_param.data_cb(shared_from_this(), std::make_shared<std::vector<char>>());
					return;
				}
			}
			go();
		}

		void on_connect(const boost::system::error_code& ec, const boost::asio::ip::tcp::resolver::iterator& endpoint)
		{
			if (_dead)
				return;
			if (ec && _it == _random_eps.end())
			{
				if (_param.data_cb)
					_param.data_cb(shared_from_this(), std::make_shared<std::vector<char>>());
				return;
			}
			if (ec)
			{
				go();
				return;
			}
			if (_param.is_ssl)
			{
				_ssl_socket.async_handshake(boost::asio::ssl::stream_base::client, std::bind(&random_connect_impl::on_handshake, shared_from_this(), std::placeholders::_1));
				return;
			}
			write_request();
		}

		void on_handshake(const boost::system::error_code& ec)
		{
			if (_dead)
				return;
			if (ec && _it == _random_eps.end())
			{
				if (_param.data_cb)
					_param.data_cb(shared_from_this(), std::make_shared<std::vector<char>>());
				return;
			}
			if (ec)
			{
#ifdef DEBUG
				_random_connect_debug(__FUNCTION__, __LINE__, ec.message());
#endif // DEBUG

				go();
				return;
			}
			write_request();
		}

		void write_request()
		{
			if (_param.is_ssl)
				boost::asio::async_write(_ssl_socket, boost::asio::buffer(_param.send_content.data(), _param.send_content.size()), std::bind(&random_connect_impl::on_write, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			else
				boost::asio::async_write(_socket, boost::asio::buffer(_param.send_content.data(), _param.send_content.size()), std::bind(&random_connect_impl::on_write, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void on_write(const boost::system::error_code& ec, size_t bytes)
		{
			if (_dead)
				return;
			if (ec && _it == _random_eps.end())
			{
				if (_param.data_cb)
					_param.data_cb(shared_from_this(), std::make_shared<std::vector<char>>());
				return;
			}
			if (ec)
			{
#ifdef DEBUG
				_random_connect_debug(__FUNCTION__, __LINE__, ec.message());
#endif // DEBUG
				go();
				return;
			}
			read_respond();
		}

		void read_respond()
		{
			if (_param.is_ssl)
				_ssl_socket.async_read_some(boost::asio::buffer(_buff->data(), _buff->size()), std::bind(&random_connect_impl::on_read, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			else
				_socket.async_read_some(boost::asio::buffer(_buff->data(), _buff->size()), std::bind(&random_connect_impl::on_read, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void on_read(const boost::system::error_code& ec, size_t bytes)
		{
			if (_dead)
				return;
			if (ec && _it == _random_eps.end())
			{
				if (_param.data_cb)
					_param.data_cb(shared_from_this(), std::make_shared<std::vector<char>>());
				return;
			}
			if (ec)
			{
				go();
				return;
			}
			if (_param.data_cb)
				_param.data_cb(shared_from_this(), _buff);
			return;

		}

		void on_timeout()
		{
			if (_dead)
				return;
			if (_it != _random_eps.end())
			{
				_timer.expires_after(std::chrono::seconds(_param.time_out));
				_timer.async_wait(std::bind(&random_connect_impl::on_timeout, shared_from_this()));
				go();
			}
			else
			{
				if (_param.data_cb)
					_param.data_cb(shared_from_this(), std::make_shared<std::vector<char>>());
				return;
			}
		}

		void resolve()
		{
			_resolver.async_resolve(_param.host, _param.port, std::bind(&random_connect_impl::on_resolve, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

#include <boost/asio/yield.hpp>
		void go()
		{
			if (_dead)
				return;
			reenter(this)
			{
				_timer.expires_after(std::chrono::seconds(_param.time_out));
				_timer.async_wait(std::bind(&random_connect_impl::on_timeout, shared_from_this()));
				yield resolve();
				for (_it = _random_eps.begin(); _it !=_random_eps.end(); _it++)
				{
					if (_param.is_ssl)
						yield boost::asio::async_connect(_ssl_socket.lowest_layer(), _it, std::bind(&random_connect_impl::on_connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					else
						yield boost::asio::async_connect(_socket, _it, std::bind(&random_connect_impl::on_connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				}
			}
		}
#include <boost/asio/unyield.hpp>

		void close()
		{
			if (!_dead)
			{
				_dead = true;
				_resolver.cancel();
				_socket.close();
				_ssl_socket.lowest_layer().close();
				_timer.cancel();
				if (_buff)
				{
					_buff->clear();
					_buff->shrink_to_fit();
					_buff.reset();
				}
				if (_param.data_cb)
					_param.data_cb = NULL;
			}
		}

	public:
		random_connect_impl(boost::asio::io_context& ioc,const resolver_param& param):_resolver(ioc),_socket(ioc),_ssl_socket(ioc,_ctx),_timer(ioc),_param(param)
		{
			_buff = std::make_shared<std::vector<char>>();
			_buff->resize(recv_len);
		}

		~random_connect_impl()
		{
			std::cout << "~random_connect_impl" << std::endl;
		}
		void start()
		{
			go();
		}

		void keep_reading()
		{
			if (_dead)
				return;
			read_respond();
		}

		void done()
		{
			if (_dead)
				return;
			close();
		}
	};

	void start(boost::asio::io_context& ioc,const resolver_param& param)
	{
		std::make_shared<random_connect_impl>(ioc, param)->start();
	}

	void read(const std::shared_ptr<void>& ptr)
	{
		auto _ = std::static_pointer_cast<random_connect_impl>(ptr);
		_->keep_reading();
	}

	void close(const std::shared_ptr<void>& ptr)
	{
		auto _ = std::static_pointer_cast<random_connect_impl>(ptr);
		_->done();
	}
}