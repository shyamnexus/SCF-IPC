#pragma once
#include <boost/asio.hpp>
#include <boost/bind/bind.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/function.hpp>
#include <boost/format.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/utility/string_view.hpp>

#include <iostream>
#include <chrono>
#include <algorithm>

#include <hl/context.h>
#include <hl/timing.h>
#include <ddns/detail/base64.h>

using namespace std;
using namespace placeholders;

namespace ddns_cortexharbor
{
	enum ddns_result
	{
		e_ok = 1, 
		e_user_pass_err,
		e_no_domain,
		e_server_problem
	};

	struct ddns_param
	{
		std::string domain;
		std::string username;
		std::string password;
	};

	namespace __detail
	{
		typedef boost::function<void(ddns_result)> ddns_callback_type;

		struct ip_manager
		{
			std::pair<std::string, ddns_param> _param;

			void set(const std::string& ip, const ddns_param& dp)
			{
				_param.first = ip;
				_param.second = dp;
			}

			std::pair<const std::string&, const ddns_param&> get()
			{
				return _param;
			}

			static ip_manager& instance()
			{
				static ip_manager s_ip_manager;
				return s_ip_manager;
			}
		};

		void start_timing_check();

		class check : public hl::context::object_impl<check>
		{
			boost::asio::coroutine _cor;
			boost::asio::io_context& _ios;
			boost::asio::steady_timer _timer;
			boost::asio::ip::tcp::socket _socket;
			boost::asio::ip::tcp::resolver _resolver;
			boost::asio::ip::tcp::resolver::iterator _ep;

			bool _dead;
			unsigned int _tick;
			unsigned int _len_pos;

			std::string _ip;
			std::string _port;
			std::string _wanip;

			boost::shared_ptr<std::vector<char> > _buf;
			std::pair<unsigned int, unsigned int> _pos_size;

			ddns_param _dp;
			boost::function<void(const std::string&)> _cb;

			void start_time()
			{
				_timer.expires_after(std::chrono::seconds(10));
				_timer.async_wait(boost::bind(&check::on_time, shared_from_this()));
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
				_resolver.async_resolve(_ip, _port, boost::bind(&check::resolve_handle, shared_from_this(), _1, _2));
			}

			void resolve_handle(const boost::system::error_code& ec, const boost::asio::ip::tcp::resolver::results_type& ep)
			{
				if (ec || ep.empty() || _dead)
				{
					if (ec)
						std::cout << "[ddns.h]" << "<" << __LINE__ << ">:" << ec.message() << std::endl;
					if (ep.empty())
						std::cout << "[ddns.h]" << "<" << __LINE__ << ">:" << "results are empty\n";

					stop();
					return;
				}

				_ep = ep;
				go_internal(ec, boost::make_shared<std::string>());
			}

			void connect()
			{
				_socket.async_connect(*_ep, boost::bind(&check::go_internal, shared_from_this(), _1, boost::make_shared<std::string>()));
			}

			unsigned int parse_len(size_t pos)
			{
				boost::string_view sv(&_buf->front(), pos);
				size_t http_pos = sv.find("HTTP/1.1 200 OK");
				if (http_pos == boost::string_view::npos)
				{
					return 0;
				}
				size_t len_pos = sv.find("Content-Length");
				if (len_pos == boost::string_view::npos)
				{
					return 0;
				}

				len_pos = len_pos + 14;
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
				char tmp[16] = {};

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
				unsigned int msg_size = atoi(tmp);
				return msg_size;
			}

			std::pair<unsigned int, unsigned int> ip_sep()
			{
				boost::string_view sv(&_buf->front(), _buf->size());

				size_t len_pos = sv.find("\r\n\r\n");
				if (len_pos == boost::string_view::npos)
					return _pos_size;

				unsigned int msg_size = parse_len(len_pos);
				if (msg_size == 0)
					return _pos_size;

				len_pos += 4;

				_pos_size.first = len_pos;
				_pos_size.second = msg_size;
				return _pos_size;
			}

			void write()
			{
				boost::shared_ptr<std::string> ss = boost::make_shared<std::string>((boost::format("GET /ipcheck.aspx HTTP/1.1\r\nHost: cortexharbor.com\r\n\r\n"
				)).str());

				boost::asio::async_write(_socket, boost::asio::buffer(*ss), boost::bind(&check::go_internal, shared_from_this(), _1, ss));
			}

			void stop(bool ret = false)
			{
				if (!_dead)
				{
					_dead = true;
					_timer.cancel();
					_socket.close();
					_resolver.cancel();
					if (_cb)
						_cb = NULL;
				}
			}

#include <boost/asio/yield.hpp>
			void go_internal(const boost::system::error_code& ec, const boost::shared_ptr<std::string>&)
			{
				if (_dead || ec)
				{
					if (ec)
						std::cout << "[ddns.h]" << "<" << __LINE__ << ">:" << ec.message() << std::endl;
					stop();
					return;
				}

				_tick = 0;
				reenter(_cor)
				{
					start_time();

					yield resolve();

					yield connect();

					yield write();

					_buf->resize(64 * 1024);

					for (;;)
					{
						yield _socket.async_read_some(boost::asio::buffer((*_buf)), boost::bind(&check::go_internal, shared_from_this(), _1, boost::make_shared<std::string>()));
						std::cout << _buf->data() << std::endl;

						std::pair<unsigned int, unsigned int> body = ip_sep();

						if (body.first == 0)
						{
							stop();
							return;
						}

						_wanip.assign(_buf->data() + body.first, body.second);

						_cb(_wanip);
						stop();
						return;
					}
				}

			}
#include <boost/asio/unyield.hpp>
		public:
			check(const ddns_param& dp, const  boost::function<void(const std::string&)>& cb) :_ios(get_io_context()), _timer(_ios), _socket(_ios),
				_resolver(_ios), _ip("cortexharbor.com"), _port("80"), _dp(dp), _cb(cb)
			{
				_dead = false;
				_tick = 0;
				_len_pos = 0;
				_wanip = "";
				_buf = boost::make_shared<std::vector<char> >();
				_pos_size.first = 0;
				_pos_size.second = 0;
			}

			void go()
			{
				hl::context::main::post(boost::bind(&check::go_internal, shared_from_this(), boost::system::error_code(), boost::make_shared<std::string>()));
			}
		};


		class update : public hl::context::object_impl<update>
		{
			boost::asio::coroutine _cor;
			boost::asio::io_context& _ios;
			boost::asio::steady_timer _timer;
			boost::asio::ip::tcp::socket _socket;
			boost::asio::ip::tcp::resolver _resolver;
			boost::asio::ip::tcp::resolver::iterator _ep;

			bool _dead;
			unsigned int _tick;
			unsigned int _len_pos;

			std::string _ip;
			std::string _port;
			std::string _wanip;
			std::string _result;

			boost::shared_ptr<std::vector<char> > _buf;
			std::pair<unsigned int, unsigned int> _pos_size;

			ddns_param _dp;
			ddns_callback_type _cb;

			void start_time()
			{
				_timer.expires_after(std::chrono::seconds(10));
				_timer.async_wait(boost::bind(&update::on_time, shared_from_this()));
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
				_resolver.async_resolve(_ip, _port, boost::bind(&update::resolve_handle, shared_from_this(), _1, _2));
			}

			void resolve_handle(const boost::system::error_code& ec, const boost::asio::ip::tcp::resolver::results_type& ep)
			{
				if (ec || ep.empty() || _dead)
				{
					if (ec)
						std::cout << "[ddns.h]" << "<" << __LINE__ << ">:" << ec.message() << std::endl;
					if (ep.empty())
						std::cout << "[ddns.h]" << "<" << __LINE__ << ">:" << "results are empty\n";

					stop();
					return;
				}

				_ep = ep;
				go_internal(ec, boost::make_shared<std::string>());
			}

			void connect()
			{
				_socket.async_connect(*_ep, boost::bind(&update::go_internal, shared_from_this(), _1, boost::make_shared<std::string>()));
			}

			unsigned int parse_len(size_t pos)
			{
				boost::string_view sv(&_buf->front(), pos);
				size_t http_pos = sv.find("HTTP/1.1 200 OK");
				if (http_pos == boost::string_view::npos)
				{
					return 0;
				}
				size_t len_pos = sv.find("Content-Length");
				if (len_pos == boost::string_view::npos)
				{
					return 0;
				}

				len_pos = len_pos + 14;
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
				char tmp[16] = {};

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
				unsigned int msg_size = atoi(tmp);
				return msg_size;
			}

			std::pair<unsigned int, unsigned int> ip_sep()
			{
				boost::string_view sv(&_buf->front(), _buf->size());

				size_t len_pos = sv.find("\r\n\r\n");
				if (len_pos == boost::string_view::npos)
					return _pos_size;
			

				unsigned int msg_size = parse_len(len_pos);
				if (msg_size == 0)
					return _pos_size;
		
				len_pos += 4;

				_pos_size.first = len_pos;
				_pos_size.second = msg_size;
				return _pos_size;
			}

			std::string UrlEncode(const std::string& szToEncode)
			{
				std::string src = szToEncode;
				char hex[] = "0123456789ABCDEF";
				std::string dst;

				for (size_t i = 0; i < src.size(); ++i)
				{
					unsigned char cc = src[i];
					if (isascii(cc))
					{
						if (cc == ' ')
						{
							dst += "%20";
						}
						else
							dst += cc;
					}
					else
					{
						unsigned char c = static_cast<unsigned char>(src[i]);
						dst += '%';
						dst += hex[c / 16];
						dst += hex[c % 16];
					}
				}
				return dst;
			}

			void update_ip_send()
			{
				boost::shared_ptr<std::string> ss = boost::make_shared<std::string>((boost::format("GET /nic/update/default.aspx?hostname=%1%&myip=%2% HTTP/1.1\r\nUser-Agent: Raysharp\r\nHost: cortexharbor.com\r\nAuthorization: Basic %3%\r\n\r\n"
				) % UrlEncode(_dp.domain) % _wanip % ddns::base64_encode((boost::format("%1%:%2%") % _dp.username % _dp.password).str())).str());

				boost::asio::async_write(_socket, boost::asio::buffer(*ss), boost::bind(&update::go_internal, shared_from_this(), _1, ss));
			}

			void stop(bool ret = false)
			{
				if (!_dead)
				{
					_dead = true;
					_timer.cancel();
					_socket.close();
					_resolver.cancel();
					if (_cb)
						_cb = NULL;
				}
			}

			void get_ip_cb(const std::string& ip)
			{
				if (_dead)
				{
					stop();
					return;
				}

				_wanip = ip;
				go_internal(boost::system::error_code(), boost::make_shared<std::string>());
			}

#include <boost/asio/yield.hpp>
			void go_internal(const boost::system::error_code& ec, const boost::shared_ptr<std::string>&)
			{
				if (_dead || ec)
				{
					if (ec)
						std::cout << "[ddns.h]" << "<" << __LINE__ << ">:" << ec.message() << std::endl;
					stop();
					return;
				}

				_tick = 0;
				reenter(_cor)
				{
                    if (_wanip.empty()){
                        yield boost::make_shared<check>(_dp, boost::bind(&update::get_ip_cb, shared_from_this(), _1))->go();
                    }

					start_time();

					yield resolve();

					yield connect();

					yield update_ip_send();

					_buf->resize(64 * 1024);
					for (;;)
					{
						yield _socket.async_read_some(boost::asio::buffer((*_buf)), boost::bind(&update::go_internal, shared_from_this(), _1, boost::make_shared<std::string>()));
						std::cout.write(_buf->data(), _buf->size());

						std::pair<unsigned int, unsigned int> body = ip_sep();
						if (body.first == 0)
						{
							stop();
							return;
						}
						_result.assign(_buf->data() + body.first, body.second);

						if (_result == "badauth")
						{
							std::cout << "[ddns.h]" << "<" << __LINE__ << ">:" << "Wrong username and passpassword" << std::endl;
							_cb(e_user_pass_err);
						}

						if (_result == "nohost")
						{
							std::cout << "[ddns.h]" << "<" << __LINE__ << ">:" << "There is no domain name" << std::endl;
							_cb(e_no_domain);
						}

						if (_result == "badsys" || _result == "911")
						{
							std::cout << "[ddns.h]" << "<" << __LINE__ << ">:" << "Server problem : badsys" << std::endl;
							_cb(e_server_problem);

						}

						if (_result == "good" || _result == "nochg")
						{
							ip_manager::instance().set(_wanip, _dp);
							std::cout << "[ddns.h]" << "<" << __LINE__ << ">:" << "update success" << std::endl;
							_cb(e_ok);
							start_timing_check();
						}
						stop();
						return;
					}
				}
			}
#include <boost/asio/unyield.hpp>
		public:
			update(const ddns_param& dp, const ddns_callback_type& cb) :_ios(get_io_context()), _timer(_ios), _socket(_ios),
				_resolver(_ios), _ip("cortexharbor.com"), _port("80"), _dp(dp), _cb(cb)
			{
				_dead = false;
				_tick = 0;
				_len_pos = 0;
				_wanip = "";
				_result = "";
				_buf = boost::make_shared<std::vector<char> >();
				_pos_size.first = 0;
				_pos_size.second = 0;
			}

			void go()
			{
				hl::context::main::post(boost::bind(&update::go_internal, shared_from_this(), boost::system::error_code(), boost::make_shared<std::string>()));
			}
		};

		class timing_check :public hl::context::object_impl<timing_check>
		{
			hl::timing::timer _timer;
			boost::asio::coroutine _cor;

			std::string _new_ip;

			void update_ddns_callback(ddns_result result)
			{
				go_internal();
			}

			void check_ddns_callback(const std::string& ip)
			{

				_new_ip = ip;
				go_internal();
			}

			void stop_internal()
			{			
				_timer.stop();
			}

#include <boost/asio/yield.hpp>
			void go_internal()
			{
				reenter(_cor)
				{
					for (;;)
					{
						yield _timer.once(60 * 1000 * 3, boost::bind(&timing_check::go_internal, shared_from_this()));

						yield boost::make_shared<check>(ip_manager::instance().get().second, boost::bind(&timing_check::check_ddns_callback, shared_from_this(), _1))->go();

						if (_new_ip != ip_manager::instance().get().first)
						{
							yield boost::make_shared<update>(ip_manager::instance().get().second, boost::bind(&timing_check::update_ddns_callback, shared_from_this(), _1))->go();
						}
					}
				}
			}
#include <boost/asio/unyield.hpp>
		public:

			timing_check()
			{
				_new_ip = "";	
			}

			void go()
			{
				hl::context::main::post(boost::bind(&timing_check::go_internal, shared_from_this()));
			}

			void stop()
			{
				hl::context::main::post(boost::bind(&timing_check::stop_internal, shared_from_this()));
			}

		};

		inline boost::shared_ptr<timing_check>& s_timing_check()
		{
			static boost::shared_ptr<timing_check> _timing_check;
			return _timing_check;
		}

		inline void start_timing_check()
		{	
			if (s_timing_check())
				return;

			s_timing_check() = boost::make_shared<timing_check>();
			s_timing_check()->go();
		}

		inline void close_internal()
		{
			if (s_timing_check())
			{
				s_timing_check()->stop();
				s_timing_check().reset();
			}
		}

		inline void close()
		{
			hl::context::main::post(close_internal);
			
		}
	}

	inline void up(const ddns_param& dp, const __detail::ddns_callback_type& cb)
	{
		boost::make_shared<__detail::update>(dp, cb)->go();
	}

	inline void close()
	{
		__detail::close();
	}
}
