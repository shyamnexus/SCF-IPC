#pragma once

#include <boost/asio/ssl.hpp>
#include <boost/asio.hpp>
#include <boost/smart_ptr.hpp>
#include <boost/ref.hpp>
#include <boost/format.hpp>

#include <hl/pp.h>
#include <hl/strand.h>
#include <hl/mutex.h>

#include <algorithm>
#include <iostream>

#ifndef BOOST_PP_LOCAL_LIMITS
#define BOOST_PP_LOCAL_LIMITS (0, 10)
#define BOOST_PP_LOCAL_MACRO(n) \
    HL_PP_ENUM_TEMPLATE(n, typename Arg) \
    inline void __SOCKET_DBG_I(const std::string& module, int line,  BOOST_PP_IF(n, const std::string &f, const std::string &f = "")  BOOST_PP_COMMA_IF(n) BOOST_PP_ENUM_BINARY_PARAMS(n, Arg, const& arg)) \
        { \
			std::cout << (boost::format("<%1%> [%2%] : ") % module % line).str() + (boost::format(f) HL_PP_ENUM_PARAMS(n, % arg)).str() + "\n"; \
        }

#include BOOST_PP_LOCAL_ITERATE()

#endif

#define SOCKET_DBG(...)  __SOCKET_DBG_I("HL::SOCKET", __LINE__, ##__VA_ARGS__)

namespace hl
{
	class socket : public hl::strand::cpu, public boost::enable_shared_from_this<socket>
	{
	public:
		class server_limit
		{
			hl::mutex mutex;
			unsigned int connection_count;
			unsigned int max_connection_count;

		public:
			server_limit() : connection_count(0), max_connection_count(2000)
			{

			}

			void set_max_connection_count(unsigned int count)
			{
				hl::mutex::scoped_lock lock(mutex);
				max_connection_count = count;
			}

			void add_connection_count()
			{
				hl::mutex::scoped_lock lock(mutex);
				++connection_count;

				if (connection_count % 100 == 0)
					SOCKET_DBG("connection_count : %1%", connection_count);
			}

			void reduce_connection_count()
			{
				hl::mutex::scoped_lock lock(mutex);
				--connection_count;
			}

			unsigned int get_connection_count()
			{
				hl::mutex::scoped_lock lock(mutex);
				return connection_count;
			}

			bool is_max_connection_count()
			{
				hl::mutex::scoped_lock lock(mutex);
				return connection_count > max_connection_count;
			}

			static server_limit& instance()
			{
				static server_limit s_server_limit;
				return s_server_limit;
			}
		};

		bool _dead;
		bool _is_ssl;
		bool _is_internal;
		bool _is_linger_closing;

		std::string _remote_ip;
		unsigned short _remote_port;
		unsigned short _local_port;
		std::string _local_ip;

		boost::shared_ptr<boost::asio::ip::tcp::socket> _sock;
		boost::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket&> > _ssl_sock;
		boost::shared_ptr<boost::asio::ssl::context> _context;
		
		std::vector<char> _buf;
		boost::shared_ptr<boost::asio::steady_timer> _timer_shutdown;
		boost::asio::steady_timer _security_timer;
		bool _security_timer_cancel;

		std::string ip_handle(const std::string& from_vector)
		{
			std::string dst;

			bool end = false;

			std::copy_if(from_vector.begin(), from_vector.end(),
				std::back_inserter(dst),
				[&end](char x)
			{
				if (end)
					return false;

				if (x == '%')
				{
					end = true;
					return false;
				}

				return true;
			}

			);

			return dst;
		}

		void recv_end_of_file(const boost::system::error_code& ec, size_t recv_len)
		{
			if (!_is_linger_closing)
				return;
		
			_is_linger_closing = false;

			if (ec)
			{
				_timer_shutdown->cancel();
				close_socket();
			}

			_sock->async_read_some(boost::asio::buffer(_buf.data(), _buf.size()), HL_STRAND_BIND(&socket::recv_end_of_file, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void shutdown_recv()
		{
			if (!_is_linger_closing)
				return;

			_is_linger_closing = false;

			boost::system::error_code ec;
			_sock->shutdown(boost::asio::socket_base::shutdown_receive, ec);
			if (ec)
				SOCKET_DBG("set_option linger : %1%", ec.message());

			close_socket();
		}

		void close_socket()
		{
			_security_timer_cancel = true;
			_security_timer.cancel();
			if (_timer_shutdown)
			{
				_is_linger_closing = false;
				_timer_shutdown->cancel();
			}

			try
			{
				if (_sock && _sock->is_open())
				{
					boost::system::error_code ec;
					boost::asio::socket_base::linger option(true, 0);
					_sock->set_option(option, ec);

					if (ec)
						SOCKET_DBG("set_option linger : %1%", ec.message());

					_sock->close();
				}
			}
			catch (const std::exception& err)
			{
#ifdef DEBUG_HL
				SOCKET_DBG("close socket fail: %1%; remote ip is %2%", err.what(), _remote_ip);
#else
				SOCKET_DBG("close socket fail: %1%", err.what());
#endif
			}
		}

		void linger_close_socket()
		{
			_is_linger_closing = true;

			boost::system::error_code ec;
			_sock->shutdown(boost::asio::socket_base::shutdown_send, ec);
			if (ec)
			{
				SOCKET_DBG("shutdown send: %1%", ec.message());
			}

			_timer_shutdown = boost::make_shared<boost::asio::steady_timer>(get_strand());
			_timer_shutdown->expires_after(boost::asio::chrono::seconds(3));
			_timer_shutdown->async_wait(HL_STRAND_BIND(&socket::shutdown_recv, shared_from_this()));

			_buf.resize(1024);
			_sock->async_read_some(boost::asio::buffer(_buf.data(), _buf.size()), HL_STRAND_BIND(&socket::recv_end_of_file, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		template <typename WriteHandler>
		void on_async_write(const boost::system::error_code& ec, const WriteHandler&)
		{
			if (ec)
				close();
			else
				linger_close_socket();
		}

	public:
		socket(bool is_internal = false) : _dead(false), _is_ssl(false), _is_internal(is_internal), _is_linger_closing(false), _security_timer(get_strand()), _security_timer_cancel(false)
		{
			server_limit::instance().add_connection_count();
			_sock = boost::make_shared<boost::asio::ip::tcp::socket>(get_strand());
		}

		~socket()
		{
			server_limit::instance().reduce_connection_count();
		}

		bool is_max_connection_count()
		{
			return server_limit::instance().is_max_connection_count();
		}

		void change_to_ssl(const boost::shared_ptr<boost::asio::ssl::context>& context)
		{
			HL_STRAND_INVOKE_SOCKET_OP(&socket::change_to_ssl, shared_from_this(), context);

			_is_ssl = true;
			_context = context;
			_ssl_sock = boost::make_shared<boost::asio::ssl::stream<boost::asio::ip::tcp::socket&> >(boost::ref(*_sock), boost::ref(*_context));
		}

		SSL* native_handle()
		{
			return _ssl_sock->native_handle();
		}

		bool get_base_info()
		{
			try
			{
				BOOST_AUTO(endpoint, _sock->remote_endpoint());
				_remote_ip = endpoint.address().to_string();
				_remote_port = endpoint.port();

				_local_ip = _sock->local_endpoint().address().to_string();
				_local_port = _sock->local_endpoint().port();

				_remote_ip = ip_handle(_remote_ip);
				_local_ip = ip_handle(_local_ip);

				return true;
			}
			catch (const std::exception& err)
			{
				SOCKET_DBG("get socket info fail: %1%", err.what());
			}

			return false;
		}

		void on_security_timer()
		{
			if (_dead || _security_timer_cancel)
				return;

			close();
		}

		void start_security_timer()
		{
			HL_STRAND_INVOKE_SOCKET_OP(&socket::start_security_timer, shared_from_this());

			if (_dead)
				return;

			_security_timer_cancel = false;
			_security_timer.expires_after(boost::asio::chrono::seconds(10));
			_security_timer.async_wait(HL_STRAND_BIND(&socket::on_security_timer, shared_from_this()));
		}

		void stop_security_timer()
		{
			HL_STRAND_INVOKE_SOCKET_OP(&socket::stop_security_timer, shared_from_this());

			if (_dead)
				return;

			_security_timer_cancel = true;
			_security_timer.cancel();
		}

		boost::asio::ip::tcp::socket& get_sock()
		{
			return *_sock;
		}

		void linger_close()
		{
			HL_STRAND_INVOKE_SOCKET_OP(&socket::linger_close, shared_from_this());
			if (_dead)
				return;

			_dead = true;
			linger_close_socket();
		}

		void close()
		{
			HL_STRAND_INVOKE_SOCKET_OP(&socket::close, shared_from_this());
			if (_dead)
				return;

			_dead = true;
			close_socket();
		}

		std::string local_ip()
		{
			return _local_ip;
		}

		std::string remote_ip()
		{
			return _remote_ip;
		}

		unsigned short remote_port()
		{
			return _remote_port;
		}

		unsigned short local_port()
		{
			return _local_port;
		}

		bool is_internal()
		{
			return _is_internal;
		}

		bool is_ssl()
		{
			return _is_ssl;
		}

		template <class F>
		void async_handshake(const F& f)
		{
			HL_STRAND_INVOKE_SOCKET_OP(&socket::async_handshake<F>, shared_from_this(), f);
			if (_dead)
			{
				f(boost::system::errc::make_error_code(boost::system::errc::owner_dead));
				return;
			}

			_ssl_sock->async_handshake(boost::asio::ssl::stream_base::server, f);
		}

		template <typename MutableBufferSequence, typename ReadHandler>
		void async_read_some(const MutableBufferSequence& buffers, const ReadHandler& handler)
		{
			HL_STRAND_INVOKE_SOCKET_OP((&socket::async_read_some<MutableBufferSequence, ReadHandler>), shared_from_this(), buffers, handler);

			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}

			if (_is_ssl)
				_ssl_sock->async_read_some(buffers, handler);
			else
				_sock->async_read_some(buffers, handler);
		}

		template <typename Buffers, typename WriteHandler>
		void async_read(const Buffers& buffers, const WriteHandler& handler)
		{
			HL_STRAND_INVOKE_SOCKET_OP((&socket::async_read<Buffers, WriteHandler>), shared_from_this(), buffers, handler);

			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}

			if (_is_ssl)
				boost::asio::async_read(*_ssl_sock, buffers, handler);
			else
				boost::asio::async_read(*_sock, buffers, handler);
		}

		template <typename Buffers, typename CompletionCondition, typename WriteHandler>
		void async_read(const Buffers& buffers, const CompletionCondition& completion_condition, const WriteHandler& handler)
		{
			HL_STRAND_INVOKE_SOCKET_OP((&socket::async_read<Buffers, CompletionCondition, WriteHandler>), shared_from_this(), buffers, completion_condition, handler);

			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}

			if (_is_ssl)
				boost::asio::async_read(*_ssl_sock, buffers, completion_condition, handler);
			else
				boost::asio::async_read(*_sock, buffers, completion_condition, handler);
		}

		template <typename Buffers, typename WriteHandler>
		void async_write(const Buffers& buffers, const WriteHandler& handler, bool is_close = false)
		{
			HL_STRAND_INVOKE_SOCKET_OP((&socket::async_write<Buffers, WriteHandler>), shared_from_this(), buffers, handler, is_close);

			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}

			if (is_close)
			{
				_dead = true;

				if (_is_ssl)
					boost::asio::async_write(*_ssl_sock, buffers, HL_STRAND_BIND(&socket::on_async_write<WriteHandler>, shared_from_this(), std::placeholders::_1, handler));
				else
					boost::asio::async_write(*_sock, buffers, HL_STRAND_BIND(&socket::on_async_write<WriteHandler>, shared_from_this(), std::placeholders::_1, handler));

				return;
			}

			if (_is_ssl)
				boost::asio::async_write(*_ssl_sock, buffers, handler);
			else
				boost::asio::async_write(*_sock, buffers, handler);
		}

		template <typename Buffers, typename CompletionCondition, typename WriteHandler>
		void async_write(const Buffers& buffers, const CompletionCondition& completion_condition, const WriteHandler& handler, bool is_close = false)
		{
			HL_STRAND_INVOKE_SOCKET_OP((&socket::async_write<Buffers, CompletionCondition, WriteHandler>), shared_from_this(), buffers, completion_condition, handler, is_close);

			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}

			if (is_close)
			{
				_dead = true;

				if (_is_ssl)
					boost::asio::async_write(*_ssl_sock, buffers, HL_STRAND_BIND(&socket::on_async_write<WriteHandler>, shared_from_this(), std::placeholders::_1, handler));
				else
					boost::asio::async_write(*_sock, buffers, HL_STRAND_BIND(&socket::on_async_write<WriteHandler>, shared_from_this(), std::placeholders::_1, handler));

				return;
			}

			if (_is_ssl)
				boost::asio::async_write(*_ssl_sock, buffers, completion_condition, handler);
			else
				boost::asio::async_write(*_sock, buffers, completion_condition, handler);
		}

		template <typename MutableBufferSequence, typename ReadHandler>
		void async_peek_receive(const MutableBufferSequence& buffers, const ReadHandler& handler)
		{
			HL_STRAND_INVOKE_SOCKET_OP((&socket::async_peek_receive<MutableBufferSequence, ReadHandler>), shared_from_this(), buffers, handler);

			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}

			_sock->async_receive(buffers, boost::asio::ip::tcp::socket::message_peek, handler);
		}

		typedef boost::shared_ptr<socket> ptr;

		static ptr create()
		{
			return boost::make_shared<socket>();
		}
	};
}

