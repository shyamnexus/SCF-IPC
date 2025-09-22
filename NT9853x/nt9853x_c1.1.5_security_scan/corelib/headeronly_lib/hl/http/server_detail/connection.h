#pragma once

#include <boost/asio/ip/tcp.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/make_shared.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/system/error_code.hpp>
#include <boost/asio/write.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/container/vector.hpp>

#include <hl/strand.h>
#include <hl/socket.h>

#include "location.h"
#include "https_port.h"

#include "../common/common.h"
#include "../common/reply.h"
#include "../common/request.h"

#include "../server_detail/rtsp_over_http.h"

namespace hl
{
	namespace http
	{
		namespace server
		{
			namespace __detail
			{
				class connection : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<connection>
				{
					friend class server;

					bool _dead;
					hl::socket::ptr _sock;

					std::vector<char> _buf;
					char* _parse_pos;
					message_type _body;
					size_t _body_has_recv_len;
					size_t _recv_len;

					boost::tribool _parser_result;
					bool _is_writting;
					bool _is_done;

					route _route;
					bool _auth_result;

					data_callback_type _data_callback;
					close_notify_type _close_notify;

					boost::asio::steady_timer _timer;
					boost::shared_ptr<unsigned long long> _tick;
					unsigned long long _tick_out;

					std::string _remote_ip;
					std::string _local_ip;
					unsigned short _remote_port;
					unsigned short _local_port;
					bool _is_internal;
					bool _is_ssl;
					bool _chunked;

					bool _security_socket;
					bool _is_persistent_conn;
					bool _enable_http_to_https;
					bool _access_control_allow_origin;
					char _chunk_buf[64];

					std::string _server_name;

					enum
					{
						_max_recv_len = 4 * 1024
					};

				public:
					hl::http::request req;
					boost::shared_ptr<hl::http::reply> rep;

					connection(const hl::socket::ptr& sock, bool access_control_allow_origin = false, bool enable_http_to_https = false, const std::string& server_name = "normal")
						: _dead(false), _sock(sock), _is_writting(false), _is_done(false), _timer(get_strand()), _security_socket(false), 
						_is_persistent_conn(false), _enable_http_to_https(enable_http_to_https), _access_control_allow_origin(access_control_allow_origin), _server_name(server_name)
					{
						_buf.resize(_max_recv_len);
						_tick = boost::make_shared<unsigned long long>(0);
						rep = boost::make_shared<hl::http::reply>();

						_remote_ip = sock->remote_ip();
						_remote_port = sock->remote_port();
						_local_port = sock->local_port();
						_local_ip = sock->local_ip();
						_is_internal = sock->is_internal();
						_is_ssl = sock->is_ssl();
						_chunked = false;
					}

					void is_chunked(bool is_chunked)
					{
						_chunked = is_chunked;
					}

					void write(const char* data, size_t size, const write_callback_type& write_callback, bool is_close = false)
					{
						HL_STRAND_ENSURE(&connection::write, shared_from_this(), data, size, write_callback, is_close);
						std::vector<boost::asio::const_buffer> buffer;
						buffer.emplace_back(data, size);

						if (_chunked)
						{
							int n = sprintf(_chunk_buf, "%zx\r\n", boost::asio::buffer_size(buffer));
							buffer.insert(buffer.begin(), boost::asio::buffer(_chunk_buf, n));
							buffer.push_back(boost::asio::buffer("\r\n", 2));
						}

						write_internal(buffer, write_callback, is_close);
					}

					void write_reply(const write_callback_type& write_callback = NULL, bool is_close = false)
					{
						HL_STRAND_ENSURE(&connection::write_reply, shared_from_this(), write_callback, is_close);
						if (_dead)
							return;
						if (_access_control_allow_origin && req.path().find("onvif/") == std::string::npos)
						{
							rep->set_header("Access-Control-Allow-Origin", req.get_header_value("origin"));
							rep->set_header("Access-Control-Allow-Methods", "POST, GET");
							rep->set_header("Access-Control-Allow-Headers", "Content-Type, Authorization, Cache-Control, X-csrftoken, x-requested-with");
							rep->set_header("Access-Control-Allow-Credentials", "true");
							rep->set_header("Access-Control-Expose-Headers", "WWW-Authenticate, X-csrftoken, Set-Cookie");
						}

						write_internal(rep->to_buffers(_is_ssl, _is_persistent_conn), write_callback, is_close);
					}

					void read(size_t size = 64 * 1024)
					{
						HL_STRAND_ENSURE(&connection::read, shared_from_this(), size);
						read_internal(size);
					}

					void start()
					{
						HL_STRAND_ENSURE(&connection::start, shared_from_this());
						go();
					}

					void auth_result(bool is_success, bool is_persistent_conn = true)
					{
						HL_STRAND_ENSURE(&connection::auth_result, shared_from_this(), is_success, is_persistent_conn);

						if (_dead)
							return;

						_auth_result = is_success;
						_is_persistent_conn = is_persistent_conn;
						go();
					}

					void done(bool success, bool is_linger_close = false)
					{
						HL_STRAND_ENSURE(&connection::done, shared_from_this(), success, is_linger_close);

						if (_dead)
							return;

						if (!success)
						{
							close_internal(is_linger_close);
							return;
						}

						_is_done = true;
						_data_callback = NULL;
						_close_notify = NULL;

						if (!_is_writting)
							go();
					}

					void set_data_callback(const data_callback_type& data_callback)
					{
						HL_STRAND_ENSURE(&connection::set_data_callback, shared_from_this(), data_callback);

						if (_dead)
							return;

						_data_callback = data_callback;
					}

					void set_close_notify(const close_notify_type& close_notify)
					{
						HL_STRAND_ENSURE(&connection::set_close_notify, shared_from_this(), close_notify);

						if (_dead)
						{
							close_notify(shared_from_this());
							return;
						}

						_close_notify = close_notify;
					}

					// t * 5 second
					void set_timeout(size_t t)
					{
						HL_STRAND_ENSURE(&connection::set_timeout, shared_from_this(), t);
						if (_dead)
							return;

						_tick_out = t;
					}

					std::string remote_ip()
					{
						return _remote_ip;
					}

					std::string local_ip()
					{
						return _local_ip;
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

					void set_reply(const boost::shared_ptr<hl::http::reply>& reply)
					{
						HL_STRAND_ENSURE(&connection::set_reply, shared_from_this(), reply);
						if (_dead)
							return;

						rep = reply;
					}

					bool is_access_control_allow_origin()
					{
						return _access_control_allow_origin;
					}

				private:

					void start_timer()
					{
						_timer.expires_after(boost::asio::chrono::seconds(5));
						_timer.async_wait(HL_STRAND_BIND(&connection::on_timer, shared_from_this()));
					}

					void on_timer()
					{
						if (_dead)
							return;

						++* _tick;
						if (*_tick >= _tick_out)
						{
							close_internal();
							return;
						}

						start_timer();
					}

					void read_internal(size_t size)
					{
						if (_dead)
							return;

						_body = boost::make_shared<std::vector<char> >();

						if (req.content_length() - _body_has_recv_len >= size)
							_body->resize(size);
						else
							_body->resize(req.content_length() - _body_has_recv_len);

						_sock->async_read(boost::asio::buffer(_body->data(), _body->size()), hl::http::__detail::tick_transfer_all_t(_tick), HL_STRAND_BIND(&connection::on_read, shared_from_this(), std::placeholders::_1));
					}

					void on_read(const boost::system::error_code& ec)
					{
						if (_dead)
							return;

						if (ec)
						{
							close_internal();
							return;
						}

						_body_has_recv_len += _body->size();
						if (_data_callback)
							_data_callback(true, shared_from_this(), _body);
					}

#include <boost/asio/yield.hpp>
					void go(const boost::system::error_code& ec = boost::system::error_code(), size_t recv_len = 0)
					{
						if (_dead)
							return;

						if (ec)
						{
							close_internal();
							return;
						}

						reenter(this)
						{
							*_tick = 0;
							_tick_out = 12;
							start_timer();
							for (;;)
							{
								rep->reset();
								yield _sock->async_read_some(boost::asio::buffer(_buf.data(), _buf.size()), HL_STRAND_BIND(&connection::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
								*_tick = 0;
								_parse_pos = _buf.data();
								_recv_len = recv_len;

								for (;;)
								{
									_auth_result = true;
									rep->reset();
									boost::tie(_parser_result, _parse_pos) = req.parse(_parse_pos, _buf.data() + _recv_len);

									if (boost::indeterminate(_parser_result))
										break;

									_is_writting = false;
									_is_done = false;

									if (!_parser_result)
									{
										if (req.header_size() > req.e_hl_http_max_head_length)
										{
											hl::http::build_error_code::uri_too_long_414(rep);
										}
										else
										{
											hl::http::build_error_code::bad_request_400(rep, "http_format_err");
										}

										write_internal(rep->to_buffers(_is_ssl, false), NULL, true);
										return;
									}

									if (_sock->is_max_connection_count())
									{
										hl::http::build_error_code::service_unavailable_error_503(rep);
										write_internal(rep->to_buffers(_is_ssl, false), NULL, true);
										return;
									}

									req.set_is_ssl(_sock->is_ssl());
									if (!_sock->is_ssl() && _enable_http_to_https)
									{
										helper::ip_port ip_port;
										if (!helper::ip_port_parser(req.host(), ip_port))
										{
											hl::http::build_error_code::bad_request_400(rep, "http_format_err");
										}
										else
										{
											std::string location;
											if (!req.query().empty())
												location = "https://" + ip_port.ip + ":" + boost::lexical_cast<std::string>(get_https_port()) + req.path() + "?" + req.query();
											else
												location = "https://" + ip_port.ip + ":" + boost::lexical_cast<std::string>(get_https_port()) + req.path();

											hl::http::build_error_code::temporary_redirect_307(rep, "http_redirect_https", location);
										}
										
										write_internal(rep->to_buffers(_is_ssl, false), NULL, true);
										return;
									}

									if (_access_control_allow_origin && req.method() == "OPTIONS" && req.path().find("API/Web/Login") == std::string::npos && req.path().find("onvif/") == std::string::npos)
									{
										rep->set_header("Access-Control-Allow-Origin", req.get_header_value("origin"));
										rep->set_header("Access-Control-Allow-Methods", "POST, GET");
										rep->set_header("Access-Control-Allow-Headers", "Content-Type, Authorization, Cache-Control, X-csrftoken, x-requested-with");
										rep->set_header("Access-Control-Allow-Credentials", "true");
										rep->set_header("Access-Control-Expose-Headers", "WWW-Authenticate, X-csrftoken, Set-Cookie");
										rep->set_content_type("application/json");
										rep->set_content("{}", 2);
										write_internal(rep->to_buffers(_is_ssl, false), NULL, true);
										return;
									}

									//if (req.path().find("/API/Snapshot/") == std::string::npos)
									//	SOCKET_DBG("reomte port %1%, url: %2%", _sock->remote_port(), req.path());
#ifdef ONVIF_OVER_HTTP // disable old rtsp over http
									if (req.path().find("/ONVIF_RTSP/") == 0)
									{
										SOCKET_DBG("reomte port %1%, url: %2%", _sock->remote_port(), req.path());
										boost::shared_ptr<std::vector<char> > recv_head = boost::make_shared<std::vector<char> >();
										recv_head->reserve(1024);
										recv_head->insert(recv_head->end(), req.method().begin(), req.method().end());
										recv_head->push_back(' ');
										recv_head->insert(recv_head->end(), req.path().begin(), req.path().end());
										recv_head->push_back(' ');
										recv_head->insert(recv_head->end(), "HTTP/1.1", "HTTP/1.1" + sizeof("HTTP/1.1") - 1);
										recv_head->push_back('\r');
										recv_head->push_back('\n');

										for (const auto& it : req._fields)
										{
											if (it.first == "method" || it.first == "query" || it.first == "version_major" || it.first == "version_minor" || it.first == "path")
												continue;

											if (it.first == "content-length" && it.second == "")
												continue;

											recv_head->insert(recv_head->end(), it.first.begin(), it.first.end());
											recv_head->push_back(':');
											recv_head->push_back(' ');
											recv_head->insert(recv_head->end(), it.second.begin(), it.second.end());
											recv_head->push_back('\r');
											recv_head->push_back('\n');
										}

										recv_head->push_back('\r');
										recv_head->push_back('\n');

										_sock->stop_security_timer();
										boost::make_shared<hl::http::rtsp_over_http>(req.method() == "GET", _sock, recv_head, boost::make_shared<std::vector<char> >(_parse_pos, _buf.data() + _recv_len))->start();
										_sock.reset();
										return;
									}
#endif
									if (!process_request(req.path(), _route, _sock->is_internal()))
									{
										HTTP_SERVER("reomte port %1%, url: %2%", _sock->remote_port(), req.path());
										hl::http::build_error_code::not_found_404(rep);
										write_internal(rep->to_buffers(_is_ssl, false), NULL, true);
										return;
									}

									if (std::find(_route.server_name.begin(), _route.server_name.end(), _server_name) == std::end(_route.server_name))
									{
										HTTP_SERVER("_route.server_name: %1%", _server_name);
										hl::http::build_error_code::not_found_404(rep);
										write_internal(rep->to_buffers(_is_ssl, false), NULL, true);
										return;
									}

									if (_route.max_body_size >= 0 && req.content_length() > (size_t)_route.max_body_size)
									{
										hl::http::build_error_code::payload_too_large_413(rep);
										write_internal(rep->to_buffers(_is_ssl, false), NULL, true);
										return;
									}

									yield _route.handler(true, shared_from_this(), boost::make_shared<std::vector<char> >());
									if (!_auth_result)
									{
										for (;;)	{yield;}
									}


									if (!_security_socket && _is_persistent_conn)
									{
										_security_socket = true;
										_sock->stop_security_timer();
									}

									if (req.content_length() == 0)
									{
										if (_data_callback)
										{
											yield _data_callback(true, shared_from_this(), boost::make_shared<std::vector<char> >());
										}
										continue;
									}

									_body = boost::make_shared<std::vector<char> >();
									_body_has_recv_len = _buf.data() + _recv_len - _parse_pos;
									if (_body_has_recv_len >= req.content_length())
									{
										_body->insert(_body->end(), _parse_pos, _parse_pos + req.content_length());
										_parse_pos += req.content_length();
										if (_data_callback)
										{
											yield _data_callback(true, shared_from_this(), _body);
										}	
										continue;
									}

									if (_route.max_body_size >= 0)
									{
										_body->reserve(req.content_length());
										_body->insert(_body->end(), _parse_pos, _buf.data() + _recv_len);
										_body->resize(req.content_length());
										yield _sock->async_read(boost::asio::buffer(_body->data() + _body_has_recv_len, req.content_length() - _body_has_recv_len), hl::http::__detail::tick_transfer_all_t(_tick), HL_STRAND_BIND(&connection::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
										if (_data_callback)
										{
											yield _data_callback(true, shared_from_this(), _body);
										}
									}
									else
									{
										_body->insert(_body->end(), _parse_pos, _buf.data() + _recv_len);
										if (_data_callback)
											yield _data_callback(true, shared_from_this(), _body);
										else
											close_internal();
									}

									break;
								}
							}
						}
#include <boost/asio/unyield.hpp>
					}

					void close_internal(bool is_linger_close = false)
					{
						if (_dead)
							return;

						_dead = true;
						if (_close_notify)
						{
							_close_notify(shared_from_this());
							_close_notify = NULL;
						}

						_data_callback = NULL;

						if (_sock)
						{
							if(!is_linger_close)
								_sock->close();
							else
								_sock->linger_close();
						}
	
						//_sock.reset();
						_timer.cancel();
					}

					void on_write(const boost::system::error_code& ec, const write_callback_type& write_callback)
					{
						_is_writting = false;
						bool success = (!ec && !_dead);
						if (write_callback)
							write_callback(success, shared_from_this(), boost::make_shared<std::vector<char> >());

						if (_dead)
							return;

						if (ec)
						{
							close_internal();
							return;
						}

						if (_is_done || !write_callback)
							go();
					}

					void write_internal(const std::vector<boost::asio::const_buffer>& buffers, const write_callback_type& write_callback = NULL, bool is_close = false)
					{
						if (_dead)
							return;

						if (_is_writting || _is_done)
						{
							HTTP_SERVER("is_writting: %1%, is_done: %2%", _is_writting, _is_done);
							if (write_callback)
								write_callback(false, shared_from_this(), boost::make_shared<std::vector<char> >());

							return;
						}

						_is_writting = true;
						*_tick = 0;

						/*std::string s;
						for (size_t i = 0; i < buffers.size(); ++i)
						{
							s.append((char*)buffers[i].data(), buffers[i].size());
						}
						std::cout << s << std::endl;*/

						_sock->async_write(buffers, http::__detail::tick_transfer_all_t(_tick), HL_STRAND_BIND(&connection::on_write, shared_from_this(), std::placeholders::_1, write_callback), is_close);
						if (is_close)
							close_internal();
					}
				};
			}
			
			using __detail::connection;
			using __detail::register_request_handler;
			typedef boost::shared_ptr<connection> connection_ptr;
		}
	}
}