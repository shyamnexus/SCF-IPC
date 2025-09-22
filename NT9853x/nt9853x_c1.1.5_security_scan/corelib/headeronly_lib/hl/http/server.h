#pragma once

#include <boost/smart_ptr/shared_ptr.hpp>
#include <boost/smart_ptr/make_shared.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/container/map.hpp>
#include <boost/container/vector.hpp>
#include <boost/core/noncopyable.hpp>

#include <string>
#include <queue>

#include <hl/protocol_adapter.h>
#include <hl/certificate_manager.h>
#include <hl/smart_buffer.h>
#include <hl/strand.h>

#include "common/common.h"
#include "server_detail/location.h"
#include "server_detail/connection.h"
#include "server_detail/https_port.h"

#ifndef BOOST_PP_LOCAL_LIMITS
#define BOOST_PP_LOCAL_LIMITS (0, 19)
#define BOOST_PP_LOCAL_MACRO(n) \
    HL_PP_ENUM_TEMPLATE(n, typename Arg) \
    inline void __SERVER_DBG_I(const std::string& module, int line,  BOOST_PP_IF(n, const std::string &f, const std::string &f = "")  BOOST_PP_COMMA_IF(n) BOOST_PP_ENUM_BINARY_PARAMS(n, Arg, const& arg)) \
        { \
			std::cout << (boost::format("<%1%> [%2%] : ") % module % line).str() + (boost::format(f) HL_PP_ENUM_PARAMS(n, % arg)).str() + "\n"; \
        }

#include BOOST_PP_LOCAL_ITERATE()

#endif

#define SERVER_DBG(...)  __SERVER_DBG_I("HL::ACCEPTOR", __LINE__, ##__VA_ARGS__)

namespace hl
{
	namespace http
	{
		struct ssl_server_opt
		{
			hl::mutex _mutex;

			bool no_sslv2;
			bool no_sslv3;
			bool no_tlsv1;
			bool no_tlsv1_1;
			bool no_tlsv1_2;
			bool no_tlsv1_3;

			bool need_cbc;
			
			ssl_server_opt() : no_sslv2(true), no_sslv3(true), no_tlsv1(true), no_tlsv1_1(true), no_tlsv1_2(false), no_tlsv1_3(false), need_cbc(false), _tick(0)
			{

			}

			static unsigned int is_new()
			{
				hl::mutex::scoped_lock lock(instance()._mutex);
				return instance()._tick;
			}

			static std::string get_algorithm_suite()
			{
				//static std::string s_algorithm_suite = "ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:DHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-RSA-CHACHA20-POLY1305:DHE-RSA-CHACHA20-POLY1305";
				static std::string s_algorithm_suite = "ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-RSA-CHACHA20-POLY1305";
				static std::string s_cbc_algor_suite = "ECDHE-ECDSA-AES256-SHA384:ECDHE-RSA-AES256-SHA384:DHE-RSA-AES256-SHA256:ECDHE-ECDSA-AES256-SHA:ECDHE-RSA-AES256-SHA:ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:DHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-RSA-CHACHA20-POLY1305:DHE-RSA-CHACHA20-POLY1305";

				hl::mutex::scoped_lock lock(instance()._mutex);
				if (instance().need_cbc)
					return s_cbc_algor_suite;

				return s_algorithm_suite;
			}

			static long get_ssl_method()
			{
				hl::mutex::scoped_lock lock(instance()._mutex);
				long server_ssl_options = 0;
				const ssl_server_opt& opt = instance();
				
				if (opt.no_sslv2)
					server_ssl_options |= boost::asio::ssl::context::no_sslv2;
				if (opt.no_sslv3)
					server_ssl_options |= boost::asio::ssl::context::no_sslv3;
				if (opt.no_tlsv1)
					server_ssl_options |= boost::asio::ssl::context::no_tlsv1;
				if (opt.no_tlsv1_1)
					server_ssl_options |= boost::asio::ssl::context::no_tlsv1_1;
				if (opt.no_tlsv1_2)
					server_ssl_options |= boost::asio::ssl::context::no_tlsv1_2;
				if (opt.no_tlsv1_3)
					server_ssl_options |= boost::asio::ssl::context::no_tlsv1_3;

				server_ssl_options |= SSL_OP_NO_RENEGOTIATION;

				return server_ssl_options;
			}

			void operator=(const ssl_server_opt& opt)
			{
				no_sslv2 = opt.no_sslv2;
				no_sslv3 = opt.no_sslv3;
				no_tlsv1 = opt.no_tlsv1;
				no_tlsv1_1 = opt.no_tlsv1_1;
				no_tlsv1_2 = opt.no_tlsv1_2;
				no_tlsv1_3 = opt.no_tlsv1_3;
				need_cbc = opt.need_cbc;
			}

			static void set(const ssl_server_opt& opt)
			{
				hl::mutex::scoped_lock lock(instance()._mutex);

				SERVER_DBG("sv2: %d, sv3: %d, tv1: %d, tv11: %d, tv12: %d, tv13: %d, cbc: %d\n", opt.no_sslv2, opt.no_sslv3, opt.no_tlsv1, opt.no_tlsv1_1, opt.no_tlsv1_2, opt.no_tlsv1_3, opt.need_cbc);

				unsigned int tick = instance()._tick;
				instance() = opt;
				instance()._tick = ++tick;
			}

			static ssl_server_opt& instance()
			{
				static ssl_server_opt s_ssl_server_opt;
				return s_ssl_server_opt;
			}

		private:
			unsigned int _tick;
		};

		namespace server
		{
			struct config_opt
			{
				bool enable_http_to_https;
				bool http_switch;
				unsigned short http_port;
				bool https_switch;
				unsigned short https_port;

				bool is_serial_tls_handshake{false};
				unsigned int serial_time_ms{ 150 };
				bool access_control_allow_origin{ false };

				config_opt(bool enable_http_to_https, bool http_switch, unsigned short http_port, bool https_switch, unsigned short https_port)
					: enable_http_to_https(enable_http_to_https), http_switch(http_switch), http_port(http_port), https_switch(https_switch), https_port(https_port)
				{

				}

				config_opt() : enable_http_to_https(false), http_switch(false), https_switch(false)
				{
					
				}
			};

			using ams_certificate_cb = hl::strand::callback<void(const std::string& cert, const std::string& key)>;
			using register_certificate = hl::strand::callback<void(const ams_certificate_cb&)>;
			class manager : public hl::strand::cpu
			{
				certificate::certificate_info _certificate_info;
				boost::shared_ptr<boost::asio::ssl::context> _context;
				boost::shared_ptr<boost::asio::ssl::context> _context2;
				config_opt _opt;
				unsigned int _ssl_tick;

				std::string _ams_cert;
				std::string _ams_key;
				unsigned short _ams_port{0};
				unsigned short _normal_port{0};	
				enum regist_stat
				{
					no_regist,
					in_the_regist,
					regist_ok
				};

				regist_stat _certificate_stat{regist_stat::no_regist}; 
				regist_stat _ams_certificate_stat{regist_stat::no_regist};
				
				std::queue<hl::socket::ptr> _handshake_que;
				boost::asio::steady_timer _timer;

				static bool is_ams_sni(const SSL* ssl_conn)
				{
					return false;
				}

				void serial_handshake()
				{
					_handshake_que.front()->async_handshake(HL_STRAND_BIND(&manager::on_async_handshake, this, std::placeholders::_1, _handshake_que.front(), true));
				}

				void start_handshake_timer()
				{
					_timer.expires_after(boost::asio::chrono::milliseconds(_opt.serial_time_ms));
					_timer.async_wait(HL_STRAND_BIND(&manager::serial_handshake, this));
				}

				void on_async_handshake(const boost::system::error_code& ec, const socket::ptr& socket, bool serial)
				{
					if (serial)
					{
						_handshake_que.pop();

						if (_handshake_que.size())
						{
							start_handshake_timer();
							//boost::asio::post(get_strand(), HL_STRAND_BIND(&manager::serial_handshake, this));
						}
					}

					if (ec)
					{
						SERVER_DBG("%1%, reomte port %2%, https async_handshake fail: %3%", boost::asio::chrono::duration_cast<boost::asio::chrono::milliseconds>(boost::asio::chrono::steady_clock::now().time_since_epoch()).count(), socket->remote_port(), ec.message());
						socket->close();
						return;
					}

					if (is_ams_sni(socket->native_handle()))
					{
						if (socket->local_port() == _ams_port)
						{
							boost::make_shared<connection>(socket, _opt.access_control_allow_origin, false, "ams_hls")->start();
						}
						else
						{
							socket->close();
							return;
						}
					}
					else
					{
						//SERVER_DBG("--- is_ams_sni, local_port %1%, _normal_port %2%", socket->local_port(), _normal_port);


						if (socket->local_port() == _normal_port)
							boost::make_shared<connection>(socket, _opt.access_control_allow_origin)->start();
						else
						{
							socket->close();
							return;
						}
					}
				}

				void acceptor_handle(const hl::socket::ptr& sock)
				{
					if (_certificate_stat == regist_stat::in_the_regist || _ams_certificate_stat == regist_stat::in_the_regist)
					{
						sock->close();
						return;
					}

					if (_certificate_info.cert.empty() || !_context)
					{
						sock->close();
						return;
					}

					if (_certificate_info.ips.ips.find(sock->local_ip()) == _certificate_info.ips.ips.end())
					{
						sock->close();
						return;
					}

					if (_ssl_tick != ssl_server_opt::is_new())
					{
						on_ams_certificate(_ams_cert, _ams_key);
						notify_certificate_cb(_certificate_info);
					}

					sock->change_to_ssl(_context);

					if (_opt.is_serial_tls_handshake)
					{

						_handshake_que.push(sock);
						if (_handshake_que.size() > 1)
						{
							return;
						}
					}
					sock->async_handshake(HL_STRAND_BIND(&manager::on_async_handshake, this, std::placeholders::_1, sock, _opt.is_serial_tls_handshake));
				}

				std::string get_cert_password() const
				{
					return _certificate_info.pwd;
				}

				static int servername_cb(SSL* ssl_conn, int* ad, void* arg)
				{
					if (!ssl_conn || !arg)
					{
						SERVER_DBG("ssl_conn or arg is NULL");
						return SSL_TLSEXT_ERR_ALERT_FATAL;
					}

					manager* mng = (manager*)arg;
					if (is_ams_sni(ssl_conn))
					{
						if (mng->_context2 == NULL)
						{
							SERVER_DBG("_context2 is NULL");
							return SSL_TLSEXT_ERR_ALERT_FATAL;
						}

						SSL_set_SSL_CTX(ssl_conn, mng->_context2->native_handle());
					}

					return SSL_TLSEXT_ERR_OK;
				}

				void notify_certificate_cb(const certificate::certificate_info& certificate_info)
				{
					_certificate_info = certificate_info;

					HL_CALL_STACK_FRAME_LINE();
					_context = boost::make_shared<boost::asio::ssl::context>(boost::asio::ssl::context::sslv23);
					_ssl_tick = ssl_server_opt::is_new();
					SSL_CTX_set_cipher_list(_context->native_handle(), ssl_server_opt::get_algorithm_suite().c_str());
					_context->set_options(ssl_server_opt::get_ssl_method());

					SSL_CTX_set_tlsext_servername_arg(_context->native_handle(), this);
					SSL_CTX_set_tlsext_servername_callback(_context->native_handle(), manager::servername_cb);

					HL_CALL_STACK_FRAME_LINE();
					boost::system::error_code ec;
					_context->use_tmp_dh_file("/mnt/dhparm.pem", ec);
					if (ec)
					{
						SERVER_DBG("use_tmp_dh_file /mnt/dhparm.pem fail");
					}

					HL_CALL_STACK_FRAME_LINE();
					_context->set_password_callback(std::bind(&manager::get_cert_password, this), ec);
					if (ec)
					{
						SERVER_DBG("set_password_callback fail, start https fail");
						_context.reset();
						return;
					}

					HL_CALL_STACK_FRAME_LINE();
					_context->use_certificate_chain(boost::asio::const_buffer(_certificate_info.cert.data(), _certificate_info.cert.size()), ec);
					if (ec)
					{
						SERVER_DBG("ca.pem err(%1%), start https fail", ec.message());
						_context.reset();
						return;
					}
					HL_CALL_STACK_FRAME_LINE();
					_context->use_private_key(boost::asio::const_buffer(_certificate_info.key.data(), _certificate_info.key.size()), boost::asio::ssl::context::pem, ec);
					if (ec)
					{
						SERVER_DBG("key.pem err(%1%), start https fail", ec.message());
						SERVER_DBG("key\n%1%", _certificate_info.key);
						SERVER_DBG("cert\n%1%", _certificate_info.cert);

						_context.reset();
						return;
					}

					_certificate_stat = regist_stat::regist_ok;
					SERVER_DBG("start ok");
				}

				void on_http_acceptor(const hl::socket::ptr& sock, bool enable_http_to_https)
				{
					boost::make_shared<connection>(sock, _opt.access_control_allow_origin, enable_http_to_https)->start();
				}

				void on_ams_certificate(const std::string& cert, const std::string& key)
				{
					if (_ams_cert == cert && _ams_key == key)
						return;

					_ams_cert = cert;
					_ams_key = key;

					HL_CALL_STACK_FRAME_LINE();
					_context2 = boost::make_shared<boost::asio::ssl::context>(boost::asio::ssl::context::sslv23);

					SSL_CTX_set_cipher_list(_context2->native_handle(), ssl_server_opt::get_algorithm_suite().c_str());
					_context2->set_options(ssl_server_opt::get_ssl_method());

					HL_CALL_STACK_FRAME_LINE();
					boost::system::error_code ec;
					_context2->use_tmp_dh_file("/mnt/dhparm.pem", ec);
					if (ec)
					{
						SERVER_DBG("use_tmp_dh_file /mnt/dhparm.pem fail");
					}

					HL_CALL_STACK_FRAME_LINE();
					_context2->use_certificate_chain(boost::asio::const_buffer(_ams_cert.data(), _ams_cert.size()), ec);
					if (ec)
					{
						SERVER_DBG("ca.pem err(%1%), start https fail", ec.message());
						_context2.reset();
						return;
					}

					HL_CALL_STACK_FRAME_LINE();
					_context2->use_private_key(boost::asio::const_buffer(_ams_key.data(), _ams_key.size()), boost::asio::ssl::context::pem, ec);
					if (ec)
					{
						SERVER_DBG("key.pem err(%1%), start https fail", ec.message());
						SERVER_DBG("key\n%1%", _certificate_info.key);
						SERVER_DBG("cert\n%1%", _certificate_info.cert);

						_context.reset();
						return;
					}

					_ams_certificate_stat = regist_stat::regist_ok;
					SERVER_DBG("start ams ok");
				}

				void register_https(unsigned short port, bool enable)
				{
					static std::map<unsigned short, unsigned int> s_port;
					static std::string s_https_character_match(1, 0x16);

					auto it = s_port.find(port);
					if (it == s_port.end())
					{
						if (enable)
						{
							++s_port[port];
							SERVER_DBG("--- register_handle, port %1%", port);
							hl::protocol_adapter::instance().register_handle(s_https_character_match, HL_STRAND_BIND(&manager::acceptor_handle, this, std::placeholders::_1), port);
						}
					}
					else
					{
						if (enable)
						{
							++it->second;
						}
						else
						{
							--it->second;
							if (it->second == 0)
							{
								SERVER_DBG("--- unregister_handle, port %1%", port);
								hl::protocol_adapter::instance().unregister_handle(s_https_character_match, port);
								s_port.erase(port);
							}
						}
					}
				}

			public:
				manager() : _timer(get_strand())
				{
					
				}

				void config_ams(unsigned short port, const register_certificate& reg, bool enable)
				{
					HL_STRAND_ENSURE(&manager::config_ams, this, port, reg, enable);

					SERVER_DBG("--- start_ams_server, port %1%, enable = %2%", port, enable);

					static bool s_enable = false;
					if (s_enable == enable)
						return;

					if (enable)
						_ams_port = port;
					else
						_ams_port = 0;
					if(_ams_certificate_stat != regist_stat::regist_ok)
						_ams_certificate_stat = regist_stat::in_the_regist;
					s_enable = enable;
					reg(HL_STRAND_BIND(&manager::on_ams_certificate, this, std::placeholders::_1, std::placeholders::_2));
					register_https(port, enable);
				}

				void config(const config_opt& opt)
				{
					HL_STRAND_ENSURE(&manager::config, this, opt);

					if (opt.https_switch)
					{
						static auto _ = [this]() ->int{
							certificate::manager::registering("https", HL_STRAND_BIND(&manager::notify_certificate_cb, this, std::placeholders::_1));
							return 0;
						}();

						(void)_;
					}
					SERVER_DBG("--- config, new https_switch %1%, https_port = %2%", opt.https_switch, opt.https_port);
					SERVER_DBG("--- config, old https_switch %1%, https_port = %2%", _opt.https_switch, _opt.https_port);
					SERVER_DBG("--- config, is_serial_tls_handshake, old: %d, new :%d", _opt.is_serial_tls_handshake, opt.is_serial_tls_handshake);

					if(_certificate_stat != regist_stat::regist_ok)
						_certificate_stat = regist_stat::in_the_regist;
					static std::vector<std::string> s_http_character_match = { "GET", "HEAD", "POST", "PUT", "DELETE", "CONNECT", "OPTIONS", "TRACE" };

					if (_opt.https_switch != opt.https_switch || _opt.https_port != opt.https_port)
					{
						if (_opt.https_switch)
						{
							register_https(_opt.https_port, false);
						}

						if (opt.https_switch)
						{
							if (_opt.https_port != opt.https_port)
								hl::http::server::__detail::set_https_port(opt.https_port);

							register_https(opt.https_port, true);
						}
					}
					
					if (_opt.http_switch != opt.http_switch || _opt.http_port != opt.http_port || _opt.enable_http_to_https != opt.enable_http_to_https)
					{
						if (_opt.http_switch)
							for (auto& character_match : s_http_character_match)
								hl::protocol_adapter::instance().unregister_handle(character_match, _opt.http_port);

						if (opt.http_switch)
							for (auto& character_match : s_http_character_match)
								hl::protocol_adapter::instance().register_handle(character_match, HL_STRAND_BIND(&manager::on_http_acceptor, this, std::placeholders::_1, opt.enable_http_to_https), opt.http_port);
					}

					_opt = opt;

					if (_opt.https_switch)
						_normal_port = _opt.https_port;
					else
						_normal_port = 0;
				}
			};

			inline manager& instance()
			{
				static manager s_manager;
				return s_manager;
			}

			inline void config(const config_opt& opt)
			{
				instance().config(opt);
			}

			inline void start_ams_server(const register_certificate& reg, bool enable = true)
			{
				instance().config_ams(443, reg, enable);
			}
		}
	}
}
