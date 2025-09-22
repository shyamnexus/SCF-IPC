#pragma once

#include <web/upgrade/upgrade.h>

namespace web
{
	namespace __detail
	{
			multipart_request::multipart_request()
			{
				_one_line.reserve(128);
				_cur_head_size = 0;
				_content_length = 0;
			}

			size_t multipart_request::header_size()
			{
				return _cur_head_size;
			}

			size_t multipart_request::content_length()
			{
				return _content_length;
			}

			std::string multipart_request::get_header_value(const char* name)
			{
				if (_fields.find(name) == _fields.end())
					return "";

				return _fields[name];
			}

			boost::tuple<boost::tribool, char*> multipart_request::parse(char* buf, char* end)
			{
				while (buf != end)
				{
					++_cur_head_size;
					if (_cur_head_size >= e_hl_http_max_head_length)
						return boost::make_tuple(false, buf);

					boost::tribool result = consume(*buf++);
					if (result || !result)
						return boost::make_tuple(result, buf);
				}

				boost::tribool result = boost::indeterminate;
				return boost::make_tuple(result, buf);
			}

			bool multipart_request::format_header_fields(const std::string& l)
			{
				helper::header_fields header_fields;
				if (helper::header_field_parser(l, header_fields))
				{
					boost::algorithm::to_lower(header_fields.name);
					_fields[header_fields.name] = header_fields.value;
					return true;
				}

				return false;
			}

#include <boost/asio/yield.hpp>
			boost::tribool multipart_request::consume(char c)
			{
				reenter(_coro) for (;;)
				{
					_one_line.clear();
					_fields.clear();
					_querys.clear();
					_content_length = 0;

					while (c != '\r')
					{
						_boundary.push_back(c);
						yield return boost::indeterminate;
					}

					if (c != '\r') return false;
					yield return boost::indeterminate;
					if (c != '\n') return false;
					yield return boost::indeterminate;

					while (c != '\r')
					{
						_one_line.clear();
						while (c != '\r')
						{
							_one_line.push_back(c);
							yield return boost::indeterminate;
						}

						if (!format_header_fields(_one_line))
							return false;

						if (c != '\r') return false;
						yield return boost::indeterminate;
						if (c != '\n') return false;
						yield return boost::indeterminate;
					}

					if (c != '\r') return false;
					yield return boost::indeterminate;
					if (c != '\n') return false;

					yield return true;
				}

				return true;
			}
#include <boost/asio/unyield.hpp>
	

		

				upgrade::impl::impl() : _dead(false), _p(NULL), _src_p(NULL), _parse_pos(NULL), _file_size(0), _has_recv_len(0), _terminator_len(0)
				{
					UPGRADE_DBG("create");
				}

				upgrade::impl::~impl()
				{
					UPGRADE_DBG("~create");
				}

				bool upgrade::impl::auth(const hl::http::server::connection_ptr& conn)
				{
					auto port = pares_host_for_port(conn->req.host(), conn->is_ssl());
					std::string sesseion_id = pares_session(conn->req.get_header_value("cookie"), port);
					std::string token = conn->req.get_header_value("x-csrftoken");

					if (conn->req.get_header_value("cookie").empty())
					{
						hl::http::build_error_code::bad_request_400(conn->rep, "no_login");
						return false;
					}

					if (!session_token_auth(conn->req.get_header_value("cookie"), token, _user_id, conn->remote_ip(), true, port))
					{
						boost::shared_ptr<void> last_uinfo = web::__detail::session_auth(conn->req.get_header_value("cookie"), conn->remote_ip(), port);

						if (last_uinfo)
						{
							hl::http::build_error_code::bad_request_400(conn->rep, "one_IE");
							return false;
						}
					}

					login::fail_sessions_info fail_sid_info;
					if (login::is_fail_session(sesseion_id, fail_sid_info))
					{
						hl::http::build_error_code::bad_request_400(conn->rep, fail_sid_info.reason);
						return false;
					}

					if (!session_token_auth(conn->req.get_header_value("cookie"), token, _user_id, conn->remote_ip(), true, port))
					{
						hl::http::build_error_code::bad_request_400(conn->rep, "expired");
						return false;
					}

					return true;	
				}

				bool upgrade::impl::find_boundary(const server::connection_ptr& conn)
				{
					std::string content_type = conn->req.get_header_value("content-type");
					if (content_type.empty())
						return false;

					 size_t pos = content_type.find("boundary=");
					 if (pos == std::string::npos)
						 return false;

					 _boundary.assign(content_type.c_str() + pos + sizeof("boundary=") - 1, content_type.c_str() + content_type.size());
					 if (_boundary.empty())
						 return false;

					 return true;
				}

#include <boost/asio/yield.hpp>
				void upgrade::impl::on_data_callback(bool ok, const server::connection_ptr& conn, const server::message_type& body)
				{
					if (_dead)
						return;

					if (!ok)
					{
						UPGRADE_DBG("resule : %1%, body->size() %2%", ok, body->size());
						conn->done(false);
						stop();
						return;
					}

					reenter(this) 
					{
						if (!find_boundary(conn))
						{
							hl::http::build_error_code::bad_request_400(conn->rep, "http_format_err");
							conn->write_reply(NULL, true);
							UPGRADE_DBG("find_boundary err");
							return;
						}

						_terminator_len = strlen("\r\n") + strlen("--") + _boundary.size() + strlen("--") + strlen("\r\n");

						for (;;)
						{
							_parse_pos = body->data();
							boost::tie(_parser_result, _parse_pos) = _mpreq.parse(_parse_pos, body->data() + body->size());
							if (boost::indeterminate(_parser_result))
							{
								conn->read();
								yield;
								continue;
							}

							if (!_parser_result)
							{
								if (_mpreq.header_size() > _mpreq.e_hl_http_max_head_length)
									hl::http::build_error_code::uri_too_long_414(conn->rep);
								else
									hl::http::build_error_code::bad_request_400(conn->rep, "http_format_err");

								conn->write_reply(NULL, true);
								UPGRADE_DBG("http parse fail");
								return;
							}

							break;
						}

						if (conn->req.content_length() < _mpreq.header_size() + _terminator_len)
							_file_size = 0;
						else
							_file_size = conn->req.content_length() - (_mpreq.header_size() + _terminator_len);

						UPGRADE_DBG("upgrade begin");
						_src_p = (char*)app_interface::upgrade::begin(conn->req.get_header_value("x-upgrade-token"), _file_size, _user_id, conn->remote_ip(), _error_code);
						if (!_src_p)
						{
							UPGRADE_DBG("upgrade fail: %1%", _error_code);
							_conn->rep->set_content(_error_code.data(), _error_code.size());
							_conn->rep->set_code(_conn->rep->bad_request);
							_conn->rep->set_content_type("application/json");
							_conn->write_reply(NULL, true);
							return;
						}

						_p = _src_p;
						UPGRADE_DBG("upgrade begin ok");

						_has_recv_len = body->data() + body->size() - _parse_pos;
						if (_has_recv_len > 0)
						{
							if (_file_size >= _has_recv_len)
							{
								memcpy_s(_p, _file_size, _parse_pos, _has_recv_len);
								_p += _has_recv_len;
								_file_size -= _has_recv_len;
							}
							else
							{
								memcpy_s(_p, _file_size, _parse_pos, _file_size);
								_p += _file_size;
								_file_size = 0;
							}
						}

						if (_file_size)
						{
							yield conn->read();
							while (_file_size >= body->size())
							{
								memcpy_s(_p, _file_size, body->data(), body->size());
								_p += body->size();
								_file_size -= body->size();
								yield conn->read();
							}

							memcpy_s(_p, _file_size, body->data(), _file_size);
							_p += _file_size;
							_file_size = 0;
							UPGRADE_DBG("upgrade file recv end, recv terminator");
						}

						if (_terminator_len <= body->size() - _file_size)
						{
							UPGRADE_DBG("terminator recv end");
							stop(true);
							return;
						}
									
						_terminator_len -= (body->size() - _file_size);
						while (_terminator_len)
						{
							yield conn->read();
							if (_terminator_len >= body->size())
							{
								_terminator_len -= body->size();
								continue;
							}
							
							break;
						}

						UPGRADE_DBG("terminator recv end");
						stop(true);
						return;
					}
				}
#include <boost/asio/unyield.hpp>

				void upgrade::impl::start(bool ok, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					HL_STRAND_ENSURE(&impl::start, shared_from_this(), ok, conn, body);

					if (!ok)
					{
						conn->done(false);
						return;
					}

					
					if (!auth(conn))
					{
						UPGRADE_DBG("auth fail");
						conn->write_reply(NULL, true);
						return;
					}

					UPGRADE_DBG("auth ok");

					_conn = conn;
					conn->set_timeout(60);
					conn->set_close_notify(HL_STRAND_BIND(&impl::close_notify, shared_from_this(), std::placeholders::_1));
					conn->set_data_callback(HL_STRAND_BIND(&impl::on_data_callback, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					conn->auth_result(true, true);
				}

				void upgrade::impl::close_notify(const hl::http::server::connection_ptr& conn)
				{
					if (_dead)
						return;

					UPGRADE_DBG("link close");

					stop();
				}

				void upgrade::impl::stop(bool ok)
				{
					if (_dead)
						return;

					_dead = true;
					std::string error_code;
					UPGRADE_DBG("upgrade end");
					app_interface::upgrade::end(_src_p, _user_id, _conn->remote_ip(), error_code);
					if (error_code.size())
					{
						UPGRADE_DBG("upgrade fail, %1%", error_code);
						_conn->rep->set_content(error_code.data(), error_code.size());
						_conn->rep->set_code(_conn->rep->bad_request);
						_conn->rep->set_content_type("application/json");
					}

					UPGRADE_DBG("upgrade ok");
					_conn->write_reply(NULL, true);
				}

			void upgrade::on_upgrade(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				if (!result)
				{
					conn->done(false);
					return;
				}

				UPGRADE_DBG("accept a request");

				boost::make_shared<impl>()->start(result, conn, body);
			}
	}
}
