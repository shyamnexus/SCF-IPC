//
// Copyright (c) unkonwn
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//


#pragma once


#include <cstdlib>
#include <memory>
#include <string>
#include <hl/strand.h>
#include <hl/crypto/hex.h>
#include <hl/json.h>
#include <hl/socket.h>
#include <boost/lexical_cast.hpp>
#include <web/common/digest_client.h>
#include <thread>
#include <rs_http_client/client.hpp>
#include <rs_common/net_interface.h>

namespace rs_http_client
{
	int print_set_get(int leve)
	{
		static int gsleve = LEVE_RSHTTPC_ERR;

		if (leve > 0)
		{
			gsleve = leve;
		}
		return gsleve;
	}
}

namespace rs_http_client
{
// 	struct __http_cltag {};
// 	typedef hl::strand::basic<__http_cltag> cpu_chttp;
	struct backend
	{
		typedef std::pair<boost::asio::io_context*, std::string> thread_param_type;

		std::vector<std::shared_ptr<boost::asio::io_context> > _io_contexts;

		static
#ifdef _WIN32
			DWORD WINAPI thread_fun(void* p)
		{
			static_cast<boost::asio::io_context *>(p)->run();
			return 0;
		}
#else
			void* thread_fun(void* p)
		{

			thread_param_type *pp = (thread_param_type*)p;

			prctl(PR_SET_NAME, pp->second.c_str());

			__HL_CALL_STACK_THREAD(pp->second.c_str());
			pp->first->run();
			return 0;
		}
#endif

		backend()
		{
			size_t thread_num = std::thread::hardware_concurrency()*2;
			do
			{
				_io_contexts.emplace_back(std::make_shared<boost::asio::io_context>());
				boost::asio::io_context *_ioc = _io_contexts.back().get();

				_ioc->get_executor().on_work_started();

#ifdef _WIN32
				CreateThread(NULL, 0, &thread_fun, _ioc, 0, NULL);
#else
				char namebuf[16] = { 0 };
				sprintf(namebuf, "stmcli_%d", thread_num);

				thread_param_type *p = new thread_param_type(_ioc, std::string(namebuf));

				pthread_t h;
				pthread_create(&h, NULL, &thread_fun, p);
#endif
			} while (--thread_num);
		}

		~backend() {}

		static std::shared_ptr<boost::asio::io_context>  get_io_context(unsigned  ch)
		{
			static backend s_backend;
			return s_backend._io_contexts[ch % s_backend._io_contexts.size()];
		}

// 		static bool running_in_this_thread(unsigned ch)
// 		{
// 			return get_io_context(ch).get_executor().running_in_this_thread();
// 		}
	};

#define API_STREAM_ENSURE(...) \
if (!_ioc->get_executor().running_in_this_thread()) \
{ \
	boost::asio::post(*_ioc, std::bind(__VA_ARGS__)); \
	return; \
}
   			void http_client::session::start_stimer()
			{
				_stimer.expires_from_now(std::chrono::seconds(1));
				_stimer.async_wait(std::bind(&session::on_stimer, shared_from_this(), std::placeholders::_1));
			}
			void http_client::session::on_shutdown(beast::error_code ec)
			{
				if (ec == net::error::eof)
				{
					ec = {};
				}
				if (ec)
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", ec.message().c_str());
			}
			void http_client::session::on_stimer(const boost::system::error_code& error)
			{
				API_STREAM_ENSURE(&session::on_stimer, shared_from_this(), error);
				if (_dead)
					return;
				if (error)
					return;
				if (_tcount++ >= _timeout)
				{
					_tcount = 0;
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "session timeout---sessionflag=%d, localport=%d, this=%p, rip=%s\n", _session_flag, _local_port, this, _client_ptr->_host);

					if (_session_flag == e_login_flag)
					{
						_client_ptr->_login_st_cb(e_login_faile, "recv time out", "time out");
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "recv timeout---login failed host=%s\n", _client_ptr->_host);
					}

					if(_session_flag == e_main_flag)
					{
						push_mainsession_remainsbuf_fun();
						_client_ptr->_upperlevel_timeout_flag = true;
					}

					close_socket();
					_client_ptr->reset_session(_session_flag);
					return;
				}
				start_stimer();
			}

			// Objects are constructed with a strand to
			// ensure that handlers do not execute concurrently.
			//explicit session( const boost::asio::strand<boost::asio::io_context::executor_type>& ioc, client_sptr_t p, bool https) : resolver_(ioc), stream_(ioc),_stimer(ioc)
			http_client::session::session(client_sptr_t p, bool https, session_flag_e sess_flag) : resolver_(*backend::get_io_context(p->_chn)), stream_(*backend::get_io_context(p->_chn)), _stimer(*backend::get_io_context(p->_chn))
			{
				_session_flag = sess_flag;
				_is_https = https;
				_client_ptr = p;
				_ioc = backend::get_io_context(p->_chn);
				if (_is_https)
				{
					_ctx_sptr = std::make_shared<ssl::context>(ssl::context::tlsv12_client);
					_ssl_stream_ptr = std::make_shared<beast::ssl_stream<beast::tcp_stream>>(*_ioc, *_ctx_sptr);
					//load_root_certificates(*_ctx_sptr);
					_ctx_sptr->set_verify_mode(ssl::verify_none);
				}
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "start-sessionflag=%d, this=%p, host=%s\n", _session_flag, this, _client_ptr->_host);
			}
			http_client::session::~session()
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "byebye-sessionflag=%d, this=%p, host=%s\n", _session_flag, this, _client_ptr->_host);
                if(_session_flag == 1)
                {
                    _client_ptr->_resp_msgbody_cb("/API/Event/Check", "{\"result\":\"alarmfailed\"}", 0);
                    DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "alarm error sessionflag=%d, this=%p, host=%s\n", _session_flag, this, _client_ptr->_host);
                }
			}
			void http_client::session::close_socket()
			{
				API_STREAM_ENSURE(&session::close_socket, shared_from_this());
				if (_dead)
					return;

				_dead = true;

				if (_is_https)
				{
					_ssl_stream_ptr->async_shutdown(beast::bind_front_handler(&session::on_shutdown, shared_from_this()));
				}
				else
				{
					try
					{
						stream_.close();
					}
					catch (const std::exception& ec)
					{
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"ec=%s\n",ec.what() );
					}

				}

				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "close-session flag=%d, localport=%d, this=%p, rip=%s\n", _session_flag, _local_port, this, _client_ptr->_host);
				_slbuf.clear();
				_tcount = 0;
				_stimer.cancel();
			}
			void http_client::session::run(int timeout, bool bclose)
			{
				API_STREAM_ENSURE(&session::run, shared_from_this(), timeout, bclose);

				_need_close = bclose;
				_timeout = timeout;

				if (_is_https)
				{
					if (!SSL_set_tlsext_host_name(_ssl_stream_ptr->native_handle(), _client_ptr->_host))
					{
						beast::error_code ec{ static_cast<int>(::ERR_get_error()), net::error::get_ssl_category() };
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", ec.message().c_str());
						close_socket();
						_client_ptr->reset_session(_session_flag);
						return;
					}
				}

				start_stimer();
				resolver_.async_resolve(_client_ptr->_host, _client_ptr->_port,
					beast::bind_front_handler(&session::on_resolve, shared_from_this()));
			}

			void http_client::session::push_session_msg(send_buf_s sb)
			{
				API_STREAM_ENSURE(&session::push_session_msg, shared_from_this(), sb);

				if (_dead)
					return;

				_slbuf.push_back(sb);
				if(!_client_ptr->_mainsess_remain_sbuf.empty() && _session_flag == e_main_flag)
				{
					for(auto it = _client_ptr->_mainsess_remain_sbuf.begin(); it != _client_ptr->_mainsess_remain_sbuf.end(); it++)
						_slbuf.push_back(*it);
					
					_client_ptr->_mainsess_remain_sbuf.clear();
				}

				// BOOST_AUTO(it, _slbuf.begin());
				// for (; it != _slbuf.end(); ++it)
				// {
				// 	if (it->uri == sb.uri)
				// 		return;
				// }
			}

			void http_client::session::push_and_send_msg(send_buf_s sb)
			{
				API_STREAM_ENSURE(&session::push_and_send_msg, shared_from_this(), sb);

				if (_dead)
				{
					if(_session_flag == e_main_flag)
					{
						_client_ptr->_resp_msgbody_cb(sb.uri.data(), "failed", sb.id);
					}
					else
					{
						_client_ptr->_resp_msgbody_cb(sb.uri.data(), "failed", 0);
					}

					return;
				}

				_slbuf.push_back(sb);
				send_buf_s &sn = _slbuf.front();

				if (sn.get_data_cb && !sn.upgrade_token.empty())
					start_upgrade(sn);
				else
					write_msg();
			}

			void http_client::session::push_mainsession_remainsbuf_fun()
			{
				if(_dead)
					return;

				if(!_slbuf.empty())
				{
					_slbuf.pop_front();
					if(!_slbuf.empty())
					{
						for(auto it = _slbuf.begin(); it != _slbuf.end(); it++)
							_client_ptr->_mainsess_remain_sbuf.push_back(*it);
					}
				}

				return;
			}

			void http_client::session::fill_post_req(const char *uri, const char *body, int bodylen, bool auth)
			{
				if (_dead)
					return;

				req_.clear();

				struct tm *ltime;
				char tmp[64] = {0};
				std::string tmp_uri = uri;
				if (_client_ptr->_login)
				{
					time_t lt;
					time(&lt);
					ltime = localtime(&lt);
					strftime(tmp, 64, "%Y-%m-%d@%H:%M:%S", ltime);
					tmp_uri += "?";
					tmp_uri.append(tmp);
				}
				req_.version(11);
				req_.method(http::verb::post);
				req_.target(tmp_uri);
				req_.set(http::field::host, _client_ptr->_host);
				if (!_client_ptr->_sm["X-csrftoken"].empty())
					req_.set("X-csrftoken", _client_ptr->_sm["X-csrftoken"]);
				if (!_client_ptr->_sm["cookie"].empty())
				{
					req_.set("Cookie", _client_ptr->_sm["cookie"]);
				}
				req_.set(http::field::content_type, "application/json;charset=utf-8");
				req_.set(http::field::accept, "application/json;charset=utf-8");
				req_.set(http::field::user_agent, BOOST_BEAST_VERSION_STRING);

				req_.body().data = (void*)(body);
				req_.body().size = bodylen;
				req_.body().more = false;

				req_.content_length(bodylen);
				if (auth && !_client_ptr->_sm["response"].empty())
					req_.set(http::field::authorization, _client_ptr->_sm["response"].c_str());

				//_post_req.prepare_payload();
			}

			void http_client::session::on_write_header(beast::error_code ec, std::size_t bytes_transferred)
			{
				if (_dead)
					return;
				_tcount = 0;
				if (_real_send_len == 0)
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "-------cbcbcb\n");
				if (bytes_transferred > 0)
					_real_send_len += bytes_transferred;
				_client_ptr->_timeout_ct = 0;

				_client_ptr->_send_heart_count = 0;

				_client_ptr->_keep_login_count = 0;
				_client_ptr->_get_alarm_count = 0;
				if (ec)
				{
					if (ec == http::error::need_buffer)
					{
						send_buf_s &sn = _slbuf.front();
						int data_len;
						if (sn.get_data_cb)
						{
							sn.get_data_cb(_data_buf, data_len, e_login_ok);

							//DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "bytes_transferred=%u, data_len=%u\n", bytes_transferred, data_len);
							if (data_len > 0)
							{
								_send_total_len += data_len;
								req_.body().data = (void*)(_data_buf).data();
								req_.body().size = data_len;
								req_.body().more = true;
								if (_is_https)
									http::async_write(*_ssl_stream_ptr, _vsr[0], beast::bind_front_handler(&session::on_write_header, shared_from_this()));
								else
									http::async_write(stream_, _vsr[0], beast::bind_front_handler(&session::on_write_header, shared_from_this()));
							}
							else
							{
								DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "sendover buf-datalen=%d, tcount=%d, tlen=%u, rlen=%u, host=%s\n",
									data_len, _tcount, _send_total_len, _real_send_len, _client_ptr->_host);
								_send_total_len = 0;
								_real_send_len = 0;
								req_.body().more = false;
								_vsr.clear();
								if (_is_https)
									http::async_read(*_ssl_stream_ptr, buffer_, _resp, beast::bind_front_handler(&session::on_read, shared_from_this()));
								else
									http::async_read(stream_, buffer_, _resp, beast::bind_front_handler(&session::on_read, shared_from_this()));

							}
						}
						else
						{
							DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s, host=%s\n", ec.message().c_str(), _client_ptr->_host);
							close_socket();
							_client_ptr->reset_session(_session_flag);
						}
						return;
					}
					int data_len;
					send_buf_s &sn = _slbuf.front();
					sn.get_data_cb(_data_buf, data_len, e_connect_break);
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s, host=%s\n", ec.message().c_str(), _client_ptr->_host);
					close_socket();
					_client_ptr->reset_session(_session_flag);
					return;
				}
			}
			void http_client::session::start_upgrade(send_buf_s sn)
			{
				if (_dead)
					return;

				if (!_vsr.empty())
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "in upgrade,host=%s\n", _client_ptr->_host);
					return;
				}
				{
					hl::mutex::scoped_lock lock(_opt_mutex);

					if (_sess_in_sending)
						return;
					else
						_sess_in_sending = true;
				}
				_client_ptr->_timeout_ct = 0;
				_client_ptr->_send_heart_count = 0;
				_client_ptr->_keep_login_count = 0;
				_client_ptr->_get_alarm_count = 0;
				_seq = sn.seq;
				_timeout = 180;
				_tcount = 0;
				_stimer.cancel();
				start_stimer();
				test_fill_post_req(sn.uri.c_str(), sn.data_len, sn.upgrade_token, sn.get_data_cb);
				http::request_serializer<http::buffer_body>  sr{ req_ };
				_vsr.push_back(sr);
				if (_is_https)
					http::async_write(*_ssl_stream_ptr, _vsr[0], beast::bind_front_handler(&session::on_write_header, shared_from_this()));
				else
					http::async_write(stream_, _vsr[0], beast::bind_front_handler(&session::on_write_header, shared_from_this()));
			}
			void http_client::session::send_continue()
			{
				{
					hl::mutex::scoped_lock lock(_opt_mutex);
					_sess_in_sending = false;
				}
				if (!_slbuf.empty())
				{
					_slbuf.pop_front();
					if (!_slbuf.empty())
					{
						send_buf_s &sb = _slbuf.front();
						if (sb.get_data_cb && sb.data_len > 0)
						{
							start_upgrade(sb);
							return;
						}
						write_msg();
					}
				}
			}
			void http_client::session::test_fill_post_req(const char *uri, int bodylen, std::string &token, upgread_data_cb datacb)
			{
				req_.clear();

				struct tm *ltime;
				char tmp[64] = {0};
				std::string tmp_uri = uri;
				if (_client_ptr->_login)
				{
					time_t lt;
					time(&lt);
					ltime = localtime(&lt);
					strftime(tmp, 64, "%Y-%m-%d@%H:%M:%S", ltime);
					tmp_uri += "?";
					tmp_uri.append(tmp);
				}
				req_.version(11);
				req_.method(http::verb::post);
				req_.target(tmp_uri);
				req_.set(http::field::host, _client_ptr->_host);
				if (!_client_ptr->_sm["X-csrftoken"].empty())
					req_.set("X-csrftoken", _client_ptr->_sm["X-csrftoken"]);
				if (!_client_ptr->_sm["cookie"].empty())
				{
					req_.set("Cookie", _client_ptr->_sm["cookie"]);
				}
				req_.set("X-Upgrade-Token", token);
				req_.set(http::field::content_type, " application/x-www-form-urlencoded");
				req_.set(http::field::accept, "application/json;charset=utf-8");
				req_.set(http::field::user_agent, BOOST_BEAST_VERSION_STRING);
				req_.content_length(bodylen);
				int data_len;
				//_data_buf.allocate(10240);
				datacb(_data_buf, data_len, e_login_ok);
				if (data_len > 0)
				{
					req_.body().data = (void*)(_data_buf).data();
					req_.body().size = data_len;
					_send_total_len += data_len;
				}
				req_.body().more = true;
			}

			void http_client::session::fill_empty_body_req(const char *uri, bool auth)
			{
				_req_nobody.clear();

				struct tm *ltime;
				char tmp[64];
				std::string tmp_uri = uri;
				if (_client_ptr->_login)
				{
					time_t lt;
					time(&lt);
					ltime = localtime(&lt);
					strftime(tmp, 64, "%Y-%m-%d@%H:%M:%S", ltime);
					tmp_uri += "?";
					tmp_uri.append(tmp);
				}
				_req_nobody.version(11);
				_req_nobody.method(http::verb::post);
				_req_nobody.target(tmp_uri);
				_req_nobody.set(http::field::host, _client_ptr->_host);
				if (!_client_ptr->_sm["X-csrftoken"].empty())
					_req_nobody.set("X-csrftoken", _client_ptr->_sm["X-csrftoken"]);
				if (!_client_ptr->_sm["cookie"].empty())
				{
			_req_nobody.set("Cookie", _client_ptr->_sm["cookie"]);
				}
				_req_nobody.set(http::field::content_type, "application/json;charset=utf-8");
				_req_nobody.set(http::field::accept, "application/json;charset=utf-8");
				_req_nobody.set(http::field::user_agent, BOOST_BEAST_VERSION_STRING);

				if (auth && !_client_ptr->_sm["response"].empty())
					_req_nobody.set(http::field::authorization, _client_ptr->_sm["response"].c_str());

			}
			void http_client::session::on_resolve(beast::error_code ec, tcp::resolver::results_type results)
			{
				if (_dead)
					return;
				if (ec)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s, host=%s\n", ec.message().c_str(), _client_ptr->_host);
					close_socket();
					_client_ptr->reset_session(_session_flag);
					return;
				}

				//stream_.expires_after(std::chrono::seconds(_timeout));
				_tcount = 0;
				// Make the connection on the IP address we get from a lookup
				if (_is_https)
					beast::get_lowest_layer(*_ssl_stream_ptr).async_connect(results,
						beast::bind_front_handler(&session::on_connect, shared_from_this()));
				else
					stream_.async_connect(results,
						beast::bind_front_handler(&session::on_connect, shared_from_this()));
			}

			void http_client::session::on_connect(beast::error_code ec, tcp::resolver::results_type::endpoint_type)
			{
				if (_dead)
					return;
				if (ec)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s, sessionflag=%d, rip=%s\n", ec.message().c_str(), _session_flag, _client_ptr->_host);
					close_socket();
					if (_session_flag == e_login_flag)
					{
						_client_ptr->_login_st_cb(e_login_faile, "connect failed", "connect failed");
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "connect failed---login failed host=%s\n", _client_ptr->_host);
					}
					_client_ptr->reset_session(_session_flag);
					return;
				}
				boost::asio::socket_base::linger option(true, 0);
				boost::system::error_code erc, tec;
				if (_is_https)
				{
					_ssl_stream_ptr->next_layer().socket().set_option(option, erc);
					if (erc)
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", erc.message().c_str());
					_ssl_stream_ptr->async_handshake(ssl::stream_base::client, beast::bind_front_handler(&session::on_handshake, shared_from_this()));
					boost::asio::ip::tcp::endpoint tendpoint = _ssl_stream_ptr->next_layer().socket().local_endpoint(tec);
					if (!tec)
					{
						_local_port = tendpoint.port();
						if (_session_flag != e_login_flag)
							DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "session flag=%d, localport=%d, host=%s\n", _session_flag, _local_port,  _client_ptr->_host);
					}
					return;
				}
				stream_.socket().set_option(option, erc);
				if (erc)
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", erc.message().c_str());

				boost::asio::ip::tcp::endpoint tendpoint = stream_.socket().local_endpoint(tec);
				if (!tec)
				{
					_local_port = tendpoint.port();
					if (_session_flag != e_login_flag)
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "session flag=%d, localport=%d, this=%p, host=%s\n", _session_flag, tendpoint.port(), this, _client_ptr->_host);
				}

				_is_connected = true;
				write_msg();
			}

			void http_client::session::on_handshake(beast::error_code ec)
			{
				if (_dead)
					return;
				if (ec)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", ec.message().c_str());
					if (_session_flag == e_login_flag)
					{
						_client_ptr->_login_st_cb(e_login_faile, "connect failed", "connect failed");
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "connect failed---loginfailed host=%s\n", _client_ptr->_host);
					}
					close_socket();
					_client_ptr->reset_session(_session_flag);
					return;
				}
				_is_connected = true;
				write_msg();
			}

			void http_client::session::write_msg()
			{
				if (_dead)
					return;
				if (!_is_connected)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "noconnect--this=%p,sessflag=%d, host=%s\n",
						this, _session_flag, _client_ptr->_host);
					return;
				}
				if (_slbuf.empty())
					return;
				{
					hl::mutex::scoped_lock lock(_opt_mutex);

					if (_sess_in_sending)
						return;
					else
						_sess_in_sending = true;
				}
				send_buf_s &sn = _slbuf.front();
				_timeout = sn.timeout;
				_tcount = 0;
				_stimer.cancel();
				start_stimer();
				_seq = sn.seq;
				if (!sn.empty_body_req)
				{
					fill_post_req(sn.uri.c_str(), static_cast<const char*>(sn.msg_buf.data()), sn.msg_buf.size(), sn.auth);
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "_seq=%d--this=%p, sessflag=%d, uri=%s, host=%s\n",
						_seq,  this, _session_flag, req_.target().data(), _client_ptr->_host);
					if (_is_https)
						http::async_write(*_ssl_stream_ptr, req_, beast::bind_front_handler(&session::on_write, shared_from_this()));
					else
						http::async_write(stream_, req_, beast::bind_front_handler(&session::on_write, shared_from_this()));
				}
				else
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "_seq=%d, sessflag=%d, uri=%s, host=%s\n",
						_seq,  _session_flag, _req_nobody.target().data(), _client_ptr->_host);

					fill_empty_body_req(sn.uri.c_str(), sn.auth);
					if (_is_https)
						http::async_write(*_ssl_stream_ptr, _req_nobody, beast::bind_front_handler(&session::on_write, shared_from_this()));
					else
						http::async_write(stream_, _req_nobody, beast::bind_front_handler(&session::on_write, shared_from_this()));
				}
			}

			void http_client::session::on_write(beast::error_code ec, std::size_t bytes_transferred)
			{
				boost::ignore_unused(bytes_transferred);
				if (_dead)
					return;
				if (ec)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s,sessflag=%d,host=%s\n", ec.message().c_str(), _session_flag, _client_ptr->_host);
					close_socket();
					_client_ptr->reset_session(_session_flag);
					return;
				}

				if (_is_https)
					http::async_read(*_ssl_stream_ptr, buffer_, _resp, beast::bind_front_handler(&session::on_read, shared_from_this()));
				else
					http::async_read(stream_, buffer_, _resp, beast::bind_front_handler(&session::on_read, shared_from_this()));
			}

			void http_client::session::on_read(beast::error_code ec, std::size_t bytes_transferred)
			{
				boost::ignore_unused(bytes_transferred);
				if (_dead)
					return;
				if (ec)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "session read error:%s, host=%s\n", ec.message().c_str(), _client_ptr->_host);
					if (!_slbuf.empty())
					{
						send_buf_s &tmps = _slbuf.front();
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "session----this=%p, sessflag=%d, uri=%s\n",
							this, _session_flag,tmps.uri.c_str());
					}
					if (_session_flag == e_login_flag)
					{
						_client_ptr->_login_st_cb(e_login_faile, "connect failed", "connect failed");
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "connect failed---login failed host=%s\n", _client_ptr->_host);
					}
					close_socket();
					_client_ptr->reset_session(_session_flag);
					return;
				}

				_tcount = 0;
				_stimer.cancel();
				if (_session_flag == e_main_flag)
				{
					if (!_slbuf.empty())
					{
						send_buf_s &tmps = _slbuf.front();
						if (_seq != tmps.seq)
						{
							DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error-mainsession----this=%p, sessflag=%d, host=%s, uri=%s,_seq=%d, tseq=%d\n",
								this, _session_flag, _client_ptr->_host, tmps.uri.c_str(), _seq, tmps.seq);
						}

						_client_ptr->handle_main_session_resp(_resp, tmps);
					}
				}
				else if (_session_flag == e_alarm_flag)
				{
					if (!_slbuf.empty())
					{
						send_buf_s &tmps = _slbuf.front();
						if (_seq != tmps.seq)
						{
							DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error-alarmsession----this=%p, sessflag=%d, host=%s, uri=%s,_seq=%d, tseq=%d\n",
								this, _session_flag, _client_ptr->_host, tmps.uri.c_str(), _seq, tmps.seq);
						}
						_client_ptr->handle_alarm_resp(_resp, tmps);
					}
				}
				else if (_session_flag == e_login_flag)
				{
                    _client_ptr->handle_login_resp(_resp);
                }
                else if (_session_flag == e_temp_flag)
                {
                    if (!_slbuf.empty())
                    {
                        send_buf_s &tmps = _slbuf.front();
                        if (_seq != tmps.seq)
                        {
                            DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error-tempsession----this=%p, sessflag=%d, host=%s, uri=%s,_seq=%d, tseq=%d\n",
                                this, _session_flag, _client_ptr->_host, tmps.uri.c_str(), _seq, tmps.seq);
                        }
                        _client_ptr->handle_temp_resp(_resp, tmps);
                    }
                }
				else
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "----------error session flag=%d\n", _session_flag);
				}
				send_continue();

				if (_need_close)
				{
					close_socket();
				}
			}

		void http_client::start_timer()
		{
			_timer.expires_from_now(std::chrono::seconds(1));
			_timer.async_wait(std::bind(&http_client::on_timer, shared_from_this()));
		}

		void http_client::send_overtime_remain_msg()
		{
			if(!_mainsess_remain_sbuf.empty())
			{
				send_buf_s sb = _mainsess_remain_sbuf.front();
				_mainsess_remain_sbuf.pop_front();

				if (_main_session)  
				{
					_main_session->close_socket();
					_main_session.reset();
				}

				send_msg(sb.uri, sb.msg_buf, sb.timeout, sb.id, sb.internal_flag);
			}
			return;
		}

		void http_client::send_heart_msg()
		{
			hl::json::document doc;

			doc.AddMember("version", "1.0", doc.GetAllocator());
			hl::json::Value object_node_id(hl::json::kObjectType);
			object_node_id.AddMember("keep_alive", true, doc.GetAllocator());
			doc.AddMember("data", object_node_id, doc.GetAllocator());
			doc.AddMember("actionType", "create", doc.GetAllocator());
			hl::json::string bstr(doc);
			hl::shared_buffer sb(bstr.data(), bstr.size());
			send_buf_s sbb;
			sbb.uri = "/API/Login/Heartbeat";
			sbb.msg_buf = sb;
			sbb.internal_flag = true;
			sbb.timeout =20;
			sbb.seq = _seq++;
			if (sb.size() == 0)
				sbb.empty_body_req = true;
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "alarm heart this=%p, host=%s, localchn%d\n", this, _host, _chn);
			if (!_alarm_session)
			{
				_alarm_session = std::make_shared<session>(shared_from_this(), _is_https, e_alarm_flag);
				_alarm_session->push_session_msg(sbb);
				_alarm_session->run(120, false);
				return;
			}
			_alarm_session->push_and_send_msg(sbb);
		}
		void http_client::send_keep_login_msg()
		{
			if (_kalcb)
			{
				_kalcb();
			}
			int port = 0;
			if(_main_session)
				port = _main_session->_local_port;
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "keepalive-cb, this=%p, localport=%d\n",this, port);

			std::string tmp("{}");
			hl::shared_buffer sb(tmp);
			send_msg_own("/API/Login/Heartbeat", sb, 5);
		}
		void http_client::on_timer()
		{
			if (_dead)
				return;
			start_timer();
			if (_stop)
			{
				if (_stop_count++ > 5)
				{
					reset_session(e_main_flag);
					return;
				}
			}
			if (!_login)
			{
				if (_reconnect && _login_count++ > _login_timeout * 2)
				{
					_login_count = 0;
					login(false);
				}
			}
			else
			{
				if ( ++_timeout_ct >= _msg_timeout * 3 || _ip_port_changed || _expired)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "loginout-this=%p, host=%s, chn%d, ip-portchd=%d, timeout=%d,_timeout_ct=%d, ex=%d\n",
						this, _host, _chn, _ip_port_changed, _msg_timeout, _timeout_ct, _expired);
					_timeout_ct = 0;
					_ip_port_changed = false;
					_login = false;
					_keep_login_count = _keep_login_time;
					_mainsess_remain_sbuf.clear();
					_login_st_cb(e_login_out, "", "");

					if (_alarm_session)
					{
						_alarm_session->close_socket();
						_alarm_session.reset();
						_get_alarm_frist = true;
					}

					if (_main_session)
					{
						_main_session->close_socket();
						_main_session.reset();
					}

					{
						//hl::mutex::scoped_lock lock(_stream_mutex);
						for (auto it = _stream_info.begin(); it != _stream_info.end(); ++it)
						{
							DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "loginoutnotify this=%p, id=%d\n", this, it->first);

							if (it->second._nlogin_out_cb)
							{
								it->second._nlogin_out_cb();
							}
						}
					}
					return;
				}

				if (_stop)
				{
					return;
				}
				if(_upperlevel_timeout_flag)
				{
					_upperlevel_timeout_flag = false;
					send_overtime_remain_msg();
				}
				if (_send_heart_count++ > _heart_timeout)
				{
					_send_heart_count = 0;
					send_heart_msg();
				}
				if (_keep_login_count++ > _keep_login_time)
				{
					_keep_login_count = 0;
					send_keep_login_msg();
				}
			}
		}

        void http_client::send_alarm_req(const std::string &puri, hl::shared_buffer &jsonbdoy)
        {
            API_STREAM_ENSURE(&http_client::send_alarm_req, shared_from_this(), puri, jsonbdoy);
            if (_dead)
            {
                _resp_msgbody_cb(puri, "failed", 0);
                return;
            }
            if (!_login)
            {
                _resp_msgbody_cb(puri, "failed", 0);
                DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "----host=%s nologin,uri=%s\n", _host,puri.c_str());
                return;
            }
            send_buf_s sb;
            sb.uri = puri;
            sb.msg_buf = jsonbdoy;
            sb.internal_flag = true;
            sb.timeout = _get_alarm_time_interval * 100;
            sb.seq = _seq++;
            sb.empty_body_req = false;

            if (!_alarm_session)
            {
                _alarm_session = std::make_shared<session>(shared_from_this(), _is_https, e_alarm_flag);
                _alarm_session->push_session_msg(sb);
                _alarm_session->run(sb.timeout, false);
                return;
            }
            _alarm_session->push_and_send_msg(sb);
        }
		static int product_uid()
		{
			static int sppuid_ = 0;
			static hl::mutex suid_mutex_;
			hl::mutex::scoped_lock lock(suid_mutex_);
			sppuid_++;
			return sppuid_ ;
		}
		void http_client::login(bool auth)
		{
			if (_sm["response"].empty() && auth)
				return;
			_auth_flag = auth;
			std::shared_ptr<session> login_sc = std::make_shared<session>(shared_from_this(), _is_https, e_login_flag);

			net_interface::netinfo ninfo = {};
			net_interface::getnetwork(&ninfo);
            char mbuf[64];
            sprintf(mbuf, "%d%d%02X%02X%02X%02X%02X%02X", product_uid(), _chn, ninfo.macaddr[0], ninfo.macaddr[1], ninfo.macaddr[2], ninfo.macaddr[3],
				ninfo.macaddr[4], ninfo.macaddr[5]);
			std::string mac = mbuf;
			std::string dev = "NVR";

			hl::json::document doc;
			doc.AddMember("version", "1.0", doc.GetAllocator());
			hl::json::Value object_node_id(hl::json::kObjectType);
			object_node_id.AddMember("oem_type", _oem_type, doc.GetAllocator());
			if(_use_register_uid)
				object_node_id.AddMember("register_uid", mac, doc.GetAllocator());
			object_node_id.AddMember("remote_terminal_info", dev, doc.GetAllocator());
			doc.AddMember("data", object_node_id, doc.GetAllocator());

			hl::json::string bstr(doc);
			hl::shared_buffer sb(bstr.data(), bstr.size());

			send_buf_s ss;
			ss.uri = "/API/Web/Login";
			ss.internal_flag = true;
			ss.msg_buf = sb;
			ss.empty_body_req = false;
			ss.timeout = _login_timeout ;
			ss.auth = auth;
			ss.seq = _seq++;
			login_sc->push_session_msg(ss);
			login_sc->run(_login_timeout, true);
		}

        void http_client::send_temp_req(const std::string &puri, hl::shared_buffer &jsonbdoy, int timeout, unsigned int id, bool internal_flag)
        {
            API_STREAM_ENSURE(&http_client::send_temp_req, shared_from_this(), puri, jsonbdoy, timeout, id, internal_flag);
            if (_dead)
            {
                _resp_msgbody_cb(puri, "failed", id);
                return;
            }
            if (!_login)
            {
                _resp_msgbody_cb(puri, "failed", id);
                DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "----host=%s nologin,uri=%s\n", _host, puri.c_str());
                return;
            }

            std::shared_ptr<session> temp_sc = std::make_shared<session>(shared_from_this(), _is_https, e_temp_flag);

            send_buf_s sb;
            sb.uri = puri;
            sb.msg_buf = jsonbdoy;
            sb.internal_flag = internal_flag;
            sb.timeout = timeout > 0 ? timeout : 5;
            sb.seq = _seq++;
			sb.id = id;
			if(jsonbdoy.size() == 0)
            	sb.empty_body_req = true;
			
            temp_sc->push_session_msg(sb);
            temp_sc->run(sb.timeout, true);
        }

		bool http_client::parse_resp_reason(http::response<http::string_body> &resp, int rcode)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "respbody:%s\n", resp.body().data());
			hl::json::document hdoc;
			if (hdoc.Parse<rapidjson::kParseStopWhenDoneFlag>(static_cast<const char*>(resp.body().data()), resp.body().size()).HasParseError())
			{
				_login_st_cb(e_login_faile, "", "login_failed_or_block");
				return false;
			}
			if (!hdoc.IsObject())
			{
				_login_st_cb(e_login_faile, "", "login_failed_or_block");
				return false;
			}
			boost::string_view reason, ec, re;
			hl::json::get(hdoc, "error_code", ec);
			hl::json::get(hdoc, "reason", reason);
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "reason:%s, ec=%s,host=%s, login=%d\n", reason.to_string().c_str(), ec.to_string().c_str(), _host, _login);

			if (rcode == 200)
			{
				hl::json::get(hdoc, "result", re);
				if (reason != "failed")
				{
					if (ec == "first_login")
					{
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "loginfaile-this=%p,host=%s, nvrchn%d\n", this, _host, _chn);

						_login = false;
						_login_st_cb(e_login_faile, reason, ec);
						return false;
					}
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "loginok-this=%p,host=%s, nvrchn%d\n", this, _host, _chn);
                    _expired = false;
                    _timeout_ct = 0;
                    _login = true;
					_login_st_cb(e_login_ok, reason, ec);


				}
				else
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "loginfaile-this=%p,host=%s, nvrchn%d\n", this, _host, _chn);
					_login = false;
					_login_st_cb(e_login_faile, reason, ec);
				}
			}
			else
			{
				if (_login)
				{
					//_login_st_cb(e_connect_break, reason);
				}
				else
				{
					if (rcode != 401)
						_login_st_cb(e_login_faile, reason, ec);
				}
			}

			const hl::json::Value &sdata = hl::json::get(hdoc, "data");
			if (sdata != hl::json::null_value())
			{
// 				int block_time = 0;
// 				if (hl::json::get(sdata, "block_remain_time", block_time))
// 					if (block_time > _login_timeout)
// 						_login_timeout = block_time;
// 				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "time=%d\n", _login_timeout);
			}
			return true;
		}
		void http_client::parse_alarm_resp(http::response<http::string_body> &resp)
		{
			hl::json::document hdoc;
			if (hdoc.Parse<rapidjson::kParseStopWhenDoneFlag>(static_cast<const char*>(resp.body().data()), resp.body().size()).HasParseError())
			{
				return;
			}
			if (!hdoc.IsObject())
			{
				return;
			}
			const hl::json::Value &sdata = hl::json::get(hdoc, "data");
			if (sdata != hl::json::null_value())
			{
				unsigned  int tmp = 0;
				if (hl::json::get(sdata, "reader_id", tmp))
					_alarm_read_id = tmp;
				if (hl::json::get(sdata, "sequence", tmp))
					_alarm_seq = tmp;
				if (hl::json::get(sdata, "lap_number", tmp))
					_alarm_lap = tmp;
			}
		}

		http_client::http_client(http_client_param_s &hcs) :_timer(*backend::get_io_context(hcs.chn))
		{
			_is_https = hcs.https;
			_host = hcs.host;
			_port = hcs.port;
			_getcb = hcs.getfunc;
			_auto_reconnect = hcs.reconnect;
			_get_alarm_time_interval = hcs.get_alarm_time_interval;
			_login_st_cb = hcs.lcb;
			_resp_msgbody_cb = hcs.gcb;
			_chn = hcs.chn;
			_oem_type = hcs.oem_type;
			_kalcb = hcs.kal_cb;
			_ioc = backend::get_io_context(_chn);
			_use_register_uid = hcs.login_use_register_uid;
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "start-this=%p, host=%s, port=%s, localchn%d, id-use-flag=%d\n", this, _host, _port, _chn, _use_register_uid);
		}
		http_client::~http_client()
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "byebye-this=%p, host=%s, chn%d\n", this, _host, _chn);
		}
		void http_client::ip_changed_notify(const std::map<std::string, hl::extern_ips>& ipinfo)
		{
			API_STREAM_ENSURE(&http_client::ip_changed_notify, shared_from_this(), ipinfo);

			if (_dead)
				return;
			for (auto it = ipinfo.begin(); it != ipinfo.end(); ++it)
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "_bipfrist=%d,name=%s, ip=%s\n", _bipfrist, it->first.c_str(), it->second.ipv4.c_str());
			if (!_bipfrist)
			{
				_bipfrist = true;
				return;
			}
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "ipchanged,this=%p\n", this);

			//_ip_changed = true;
		}
		void http_client::start()
		{
			API_STREAM_ENSURE(&http_client::start, shared_from_this());
			if (_dead)
				return;

			//_ipchange_id = hl::ipchg_notify::register_server(HL_STRAND_BIND(&http_client::ip_changed_notify,shared_from_this(), std::placeholders::_1));
			login(false);
			start_timer();
		}
		void http_client::handle_alarm_resp(http::response<http::string_body> &resp , send_buf_s &sb)
		{
			if (_dead)
				return;
			//DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "alarm code :%d, reson:%s\n", resp.result(), resp.reason().data());
            if (sb.uri == "/API/Event/Check")
            {
                //parse_alarm_resp(resp);
                hl::shared_buffer kb(resp.body());
                std::string tmp((const char*)kb.data(), kb.size());
                _resp_msgbody_cb("/API/Event/Check", tmp, 0);
            }
            else {
                DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "heart respond\n");
            }

            if (static_cast<int>(resp.result()) == 200)
            {
                _timeout_ct = 0;
				
            }
            else
            {
                DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "ERRORthis=%p,host=%s, localchn%d,uri=%s\n", this, _host, _chn, sb.uri.c_str());
            }
			resp.clear();
			resp.body().clear();
		}
		void http_client::handle_login_resp(http::response<http::string_body> &resp)
		{
			if (_dead)
				return;

			switch (static_cast<int>(resp.result()))
			{
			case 401:
			{
				if (resp.find(http::field::www_authenticate) == resp.end())
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "not found authenticate\n");
					if(_auth_flag)
						_login_st_cb(e_login_faile, "", "login_failed_or_block");
					break;
				}
				std::string tmpstr(resp.at(http::field::www_authenticate).data(), resp.at(http::field::www_authenticate).size());

				if (parse_details::parse(tmpstr.c_str() + 6, _sm))
				{
					_sm["userhash"] = "false";

					boost::container::vector<unsigned char> ctmp(hl::crypto::aes_256_gcm::e_key_len / 2, 0);
					if (RAND_bytes(ctmp.data(), hl::crypto::aes_256_gcm::e_key_len / 2) != 1)
					{
						DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "get randbyte error\n");
						break;
					}
					//sm["algorithm"] = "SHA-256";
					_getcb(_sm["username"], _sm["pwd"]);
					_sm["uri"] = "/API/Web/Login";
					_sm["nc"] = "00000001";
					_sm["cnonce"] = hl::crypto::hex::encode(ctmp);
					digest_client::gen_response(_sm["response"], _sm, parse_details::rfc2617, _sm["uri"], "POST");

					if (_auth_flag)
						parse_resp_reason(resp, 401);
					else
						login(true);
				}
				else
				{
					_login_st_cb(e_login_faile, "", "login_failed_or_block");
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "parse failed sm- size=%d login-failed \n", _sm.size());
				}
			}
			break;
			case 200:
			{
				_sm.clear();
				if (resp.find(http::field::set_cookie) != resp.end())
				{
					// boost::string_view::size_type len = resp.at(http::field::set_cookie).find_first_of(';');
					// if (len == boost::string_view::npos)
					// 	len = resp.at(http::field::set_cookie).size();
					// std::string tmpstr(resp.at(http::field::set_cookie).data(), len);
					std::string tmpstr(resp.at(http::field::set_cookie).data(), resp.at(http::field::set_cookie).size());
					_sm["cookie"] = tmpstr;
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "setcookie -> %s\n", _sm["cookie"].c_str());
				}
				else
					break;
				if (resp.find("X-csrftoken") != resp.end())
				{
					std::string xtmpstr(resp["X-csrftoken"].data(), resp["X-csrftoken"].size());
					_sm["X-csrftoken"] = xtmpstr;

				}

				parse_resp_reason(resp, 200);
			}
			break;
			default:
			case 400:
			case 404:
				parse_resp_reason(resp, 400);
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "this=%p\n",  this);
				break;
			}
			resp.clear();
			resp.body().clear();
		}

        void http_client::handle_temp_resp(http::response<http::string_body> &resp, send_buf_s &sb)
        {
            if (_dead)
                return;

            int respcode = static_cast<int>(resp.result());
            if(respcode == 200)
                _timeout_ct = 0;
			else
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "temp code=%d, this=%p, host=%s, uri=%s\n", respcode, this, _host, sb.uri.c_str());
            
			hl::shared_buffer kb(resp.body());
			std::string tmp((const char*)kb.data(), kb.size());

			if(!sb.internal_flag)
				_resp_msgbody_cb(sb.uri, tmp, sb.id);

            DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "temp code=%d, this=%p, host=%s, localchn%d, uri=%s, json:%s\n", respcode, this, _host, _chn, sb.uri.c_str(), tmp.c_str());
            resp.clear();
            resp.body().clear();
        }

		void http_client::handle_main_session_resp(http::response<http::string_body> &resp, send_buf_s &sb)
		{
			if (_dead)
				return;

			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "code:%d, this=%p, uri=%s, inflag=%d\n", resp.result(), this, sb.uri.c_str(), sb.internal_flag);
			switch (static_cast<int>(resp.result()))
			{
			case 401:
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "code:%d, this=%p\n", resp.result(),  this);
			}
			break;
			case 200:
			{
				_timeout_ct = 0;

				hl::shared_buffer kb(resp.body());

				if (!sb.internal_flag)
				{
					std::string tmp((const char*)kb.data(), kb.size());
					_resp_msgbody_cb(sb.uri, tmp, sb.id);
				}
				if (sb.uri == "/API/Web/Logout")
				{
					reset_session(e_main_flag);
					return;
				}
				if (sb.uri == "/API/Web/Get_Private_Key")
				{
					int len;
					std::map<int, stream_info>::iterator it;
					//hl::mutex::scoped_lock lock(_stream_mutex);
					for (it = _stream_info.begin(); it != _stream_info.end(); ++it)
					{
						if (it->second.sendflag && it->second._kcb)
						{
							it->second.sendflag = false;
							std::string jstr((const char*)kb.data(), kb.size());
							it->second._kcb(jstr, len);
							break;
						}
					}
				}
			}
			break;
			default:
			case 400:
			case 404:
			{
				hl::shared_buffer kb(resp.body());

				if (!sb.internal_flag)
					_resp_msgbody_cb(sb.uri, kb, sb.id);
				std::string jstr((const char*)kb.data(), kb.size());
				if (parse_expired(jstr))
				{
					_expired = true;
				}

				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error respcode:%d, this=%p, uri=%s\n", resp.result(), this, sb.uri.c_str());
				
				_main_session->push_mainsession_remainsbuf_fun();

				_main_session->close_socket();
				_main_session.reset();

				resp.clear();
				resp.body().clear();

				if(!_mainsess_remain_sbuf.empty())
				{
					send_buf_s sb = _mainsess_remain_sbuf.front();
					_mainsess_remain_sbuf.pop_front();
					send_msg(sb.uri, sb.msg_buf, sb.timeout, sb.id, sb.internal_flag);
				}
			}
			break;
			}
			resp.clear();
			resp.body().clear();
		}

		bool http_client::parse_expired(std::string &body)
		{
			hl::json::document hdoc;
			if (hdoc.Parse<rapidjson::kParseStopWhenDoneFlag>(body.data(), body.size()).HasParseError())
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"parsejsonfaile\n");
				return false;
			}
			if (!hdoc.IsObject())
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "parsejsonfaile\n");
				return false;
			}
			std::string ed;
			if (!hl::json::get(hdoc, "error_code", ed))
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "get-ec failed msg=%s, this=%p\n", body.c_str(), this);
				return false;
			}
			if (ed == "expired" || ed == "user_expired")
			{
                DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "host=%s, this=%p expired\n", _host, this);
				return true;
			}
			return false;
		}

		void http_client::stop()
		{
			API_STREAM_ENSURE(&http_client::stop, shared_from_this());
			if (_dead)
				return;
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "httpclient-this=%p, host=%s\n", this, _host);
			if (_login)
			{
				hl::shared_buffer sb;
				send_msg_own("/API/Web/Logout", sb, 3);
			}

			auto it = _stream_info.begin();
			while (it != _stream_info.end())
			{
				auto tmp = it;
				tmp++;
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "stopstreamnotify this=%p, id=%d\n", this, it->first);
				if (it->second._nclose_cb)
				{
					it->second._nclose_cb();
				}

				it = tmp;
			}
			_stream_info.clear();
			_mainsess_remain_sbuf.clear();
			//hl::ipchg_notify::unregister_server(_ipchange_id);
			_stop = true;
		}

		void http_client::reset_session(session_flag_e sess_flag)
		{
			API_STREAM_ENSURE(&http_client::reset_session, shared_from_this(), sess_flag);
			if (_dead)
				return;

			if (sess_flag == e_alarm_flag)
			{
				if (_alarm_session)
				{
					_alarm_session->close_socket();
					_alarm_session.reset();
				}
				_get_alarm_frist = true;
				return;
			}
            if (sess_flag == e_temp_flag)
            {
                return;
            }
			if (!_auto_reconnect && _login)
				_dead = true;
			if (_stop)
				_dead = true;
			if (_main_session)
			{
				_main_session->close_socket();
				_main_session.reset();
			}

			if (!_stop)
			{
				if (_login && sess_flag == e_main_flag)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_INFO, "connect_break-this=%p, host=%s, ch=%d\n", this, _host, _chn);
					_login_st_cb(e_connect_break, "", "");
				}
			}
			else
			{
				if (_alarm_session)
				{
					_alarm_session->close_socket();
					_alarm_session.reset();
					_get_alarm_frist = true;
				}
				if (_login)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "loginout-this=%p, host=%s, ch=%d\n", this, _host, _chn);
					_login_st_cb(e_login_out, "", "");
					_login = false;
					_keep_login_count = _keep_login_time;
					{
						//hl::mutex::scoped_lock lock(_stream_mutex);
						for (auto it = _stream_info.begin(); it != _stream_info.end(); ++it)
						{
							DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "loginoutnofify this=%p, id=%d\n", this, it->first);

							if (it->second._nlogin_out_cb)
							{
								it->second._nlogin_out_cb();
							}
						}
					}
				}
			}
		}
		int http_client::create_stream_info(stream_info &kinfo)
		{
			if (_dead)
				return 0;
			unsigned int tmp;
			//hl::mutex::scoped_lock lock(_stream_mutex);
			_stream_id++;
			tmp = _stream_id;
			_stream_info.insert(std::pair<unsigned int, stream_info>(tmp, kinfo));
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, " this=%p, id=%d, size=%d\n", this, tmp, _stream_info.size());

			return tmp;
		}

		void http_client::modify_stream_info(unsigned int id, bool isdel)
		{
			API_STREAM_ENSURE(&http_client::modify_stream_info, shared_from_this(), id, isdel);
			if (_dead)
				return;

			//hl::mutex::scoped_lock lock(_stream_mutex);
			if (_stream_info.find(id) != _stream_info.end())
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "modifystreamid this=%p, id=%d, del=%d\n", this, id, isdel);

				if (isdel)
					_stream_info.erase(id);
				else
					_stream_info[id].sendflag = true;
			}
		}
		void http_client::send_msg(const std::string &puri, hl::shared_buffer &jsonbdoy, int timeout, unsigned int id, bool internal_flag)
		{
			API_STREAM_ENSURE(&http_client::send_msg, shared_from_this(), puri, jsonbdoy, timeout, id, internal_flag);
			if (_dead)
			{
				_resp_msgbody_cb(puri, "failed", id);
				return;
			}
			if (!_login)
			{
				_resp_msgbody_cb(puri, "failed", id);
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "----host=%s nologin, uri=%s\n", _host, puri.c_str());
				return;
			}

			send_buf_s sb;
			sb.uri = puri;
			sb.msg_buf = jsonbdoy;
			sb.internal_flag = internal_flag;
			sb.timeout = timeout > 0 ? timeout : 5;
			sb.seq = _seq++;
			sb.id = id;
			if (jsonbdoy.size() == 0)
				sb.empty_body_req = true;
			_msg_timeout = timeout > 10 ? timeout : 10;

			if (!_main_session)
			{
				_main_session = std::make_shared<session>(shared_from_this(), _is_https, e_main_flag);
				_main_session->push_session_msg(sb);
				_main_session->run(sb.timeout, false);
				return;
			}
			_main_session->push_and_send_msg(sb);
		}
		//hl::shared_buffer _data_buf;

		void http_client::send_msg_own(const std::string& puri, hl::shared_buffer& jsonbdoy, int timeout)
		{
			API_STREAM_ENSURE(&http_client::send_msg_own, shared_from_this(), puri, jsonbdoy, timeout);
			if (_dead)
			{
				_resp_msgbody_cb(puri, "failed", 0);
				return;
			}
			if (!_login)
			{
				_resp_msgbody_cb(puri, "failed", 0);
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "----host=%s nologin,uri=%s\n", _host, puri.c_str());
				return;
			}

			send_buf_s sb;
			sb.uri = puri;
			sb.msg_buf = jsonbdoy;
			sb.internal_flag = true;
			sb.timeout = timeout > 0 ? timeout : 5;
			sb.seq = _seq++;
			if (jsonbdoy.size() == 0)
				sb.empty_body_req = true;
			_msg_timeout = timeout > 10 ? timeout : 10;

			if (!_main_session)
			{
				_main_session = std::make_shared<session>(shared_from_this(), _is_https, e_main_flag);
				_main_session->push_session_msg(sb);
				_main_session->run(sb.timeout, false);
				return;
			}
			_main_session->push_and_send_msg(sb);
		}

		void http_client::send_upgrade_data(const std::string &puri, upgread_data_cb funcb, int datalen, std::string &upgrade_token)
		{
			API_STREAM_ENSURE(&http_client::send_upgrade_data, shared_from_this(), puri, funcb, datalen, upgrade_token);
			if (_dead)
			{
				_resp_msgbody_cb(puri, "failed", 0);
				return;
			}
			if (!_login)
			{
				_resp_msgbody_cb(puri, "failed", 0);
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "----host=%s nologin\n", _host);
				return;
			}
			send_buf_s sb;
			sb.uri = puri;
			sb.data_len = datalen;
			sb.internal_flag = false;
			sb.timeout = 180;

			sb.empty_body_req = true;
			sb.upgrade_token = upgrade_token;
			sb.get_data_cb = funcb;
			sb.seq = _seq++;
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "uri=%s, upgradefilelen=%d\n", puri.c_str(), datalen);
			_timeout_ct = 0;
			if (_main_session)
			{
				_main_session->push_and_send_msg(sb);
			}
			else
			{
				_main_session = std::make_shared<session>(shared_from_this(), _is_https, e_main_flag);
				_main_session->push_session_msg(sb);
				_main_session->run(180, false);
			}
		}

        void http_client::set_reconnect(bool reconn)
        {
            API_STREAM_ENSURE(&http_client::set_reconnect, shared_from_this(), reconn);
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "set=%d,this=%p,host=%s\n",reconn,this,_host);
            _reconnect = reconn;
        }

		
		void http_client::update_login_info(bool ishttps, const char* port, const char* host)
		{
			API_STREAM_ENSURE(&http_client::update_login_info, shared_from_this(), ishttps, port, host);
			if (_dead)
				return;
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "ishttp=%d,this=%p,host=%s\n", ishttps, this, host);
			if(_login)
				_ip_port_changed = true;
			_is_https = ishttps;
			_port = port;
			_host = host;
		}

	bool enc_msg_body(const hl::shared_buffer &hstr, const hl::shared_buffer &bstr, hl::shared_buffer &outbuf, boost::container::vector<unsigned char> &vkid)
	{
		if (vkid.empty())
			return true;
		hl::buffer_view thdd(hstr.data(), hstr.size());

		boost::container::vector<hl::buffer_view> vaad;

		vaad.push_back(thdd);
		std::size_t enc_len = hl::crypto::aes_256_gcm::encrypt_out_len(bstr.size());

		unsigned char *pout = static_cast<unsigned char*>(outbuf.allocate(enc_len));
		if (!pout)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "enc failed\n");
			return false;
		}

		std::size_t enc_ret = hl::crypto::aes_256_gcm::encrypt(
			vkid.data(), vkid.size(),
			bstr.data(), bstr.size(),
			pout, enc_len, vaad
			);
		if (!enc_ret)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "enc failed, keylen=%d ?= 32, bsize=%d\n", vkid.size(), bstr.size());
			return false;
		}

		return true;
	}

		bool msg_buf::allocate_buf(unsigned int len, hl::shared_buffer& sb, boost::asio::mutable_buffer& mb)
		{

			if (sb.size() >= len)
			{
				mb = boost::asio::buffer((void*)(sb.data()), len);
			}
			else
			{
				void *p = NULL;
				p = sb.allocate(len);
				if (!p)
					return false;
				mb = boost::asio::buffer(p, len);
			}
			return true;
		}


		void msg_buf::reset()
		{
			_prefix.header_len = 0;
			_prefix.json_body_len = 0;
			_prefix.total_len = 0;
			_header.reset();
			_json_body.reset();
			_enc_data.reset();
			_data.reset();
			_parsed_offset = 0;
			_recv_len = 0;
		}
		boost::asio::mutable_buffer msg_buf::get_prefix_buf()
		{
			return boost::asio::buffer(&_prefix, sizeof(_prefix));
		}

		bool msg_buf::prepare_for_recv_msg(boost::container::vector<boost::asio::mutable_buffer>& buffers)
		{
			if (!_prefix.is_valid_req())
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "invalid,totalen=%d, jsonbody=%d\n", _prefix.total_len, _prefix.json_body_len);
				return false;
			}
			if (_prefix.total_len > _prefix.header_len + _prefix.json_body_len)
			{
				buffers.resize(3);
				return (allocate_buf(_prefix.header_len, _header, buffers[0]) && allocate_buf(_prefix.json_body_len, _json_body, buffers[1])
					&& allocate_buf(_prefix.total_len - (_prefix.header_len + _prefix.json_body_len), _enc_data, buffers[2]));
			}
			else
			{
				buffers.resize(2);
				return (allocate_buf(_prefix.header_len, _header, buffers[0]) && allocate_buf(_prefix.json_body_len, _json_body, buffers[1]));
			}
		}

		bool msg_buf::set_hl_shared_buf(const char *data)
		{
			if (!_prefix.is_valid_req())
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "invalid,totalen=%d, jsonbody=%d\n", _prefix.total_len, _prefix.json_body_len);
				return false;
			}
			if (_prefix.total_len > _prefix.header_len + _prefix.json_body_len)
			{
				_header.set(data, _prefix.header_len, _recv_len);
				_json_body.set(data + _prefix.header_len, _prefix.json_body_len, _recv_len);
				_enc_data.set(data + _prefix.header_len + _prefix.json_body_len,  _prefix.total_len - (_prefix.header_len + _prefix.json_body_len), _recv_len);
			}
			else
			{
				_header.set(data, _prefix.header_len, _recv_len);
				_json_body.set(data + _prefix.header_len, _prefix.json_body_len, _recv_len);
			}
			return true;
		}

		bool msg_buf::set_msg(const hl::shared_buffer& header, const hl::shared_buffer& body, boost::container::vector<unsigned char> &enc_dec_key)
		{
			_prefix.header_len = static_cast<unsigned int>(header.size());
			_header = header;
			if (!enc_dec_key.empty())
			{
				hl::shared_buffer outbuf;
				if (!enc_msg_body(header, body, outbuf, enc_dec_key))
					return false;
				_prefix.json_body_len = static_cast<unsigned int>(outbuf.size());
				_json_body = outbuf;
			}
			else
			{
				_prefix.json_body_len = static_cast<unsigned int>(body.size());
				_json_body = body;
			}
			_prefix.total_len = _prefix.json_body_len + _prefix.header_len;
			return true;
		}

		bool msg_buf::set_msg(const hl::shared_buffer& header, const hl::shared_buffer& json_body, const hl::shared_buffer& need_enc_data, const hl::shared_buffer& data, boost::container::vector<unsigned char> &enc_dec_key)
		{
			_prefix.header_len = static_cast<unsigned int>(header.size());
			_header = header;
			if (!enc_dec_key.empty())
			{
				hl::shared_buffer outbuf, outbuf2;
				if (!enc_msg_body(header, json_body, outbuf, enc_dec_key))
					return false;
				_prefix.json_body_len = static_cast<unsigned int>(outbuf.size());
				_json_body = outbuf;

				if (need_enc_data.size() > 0)
				{
					if (!enc_msg_body(header, need_enc_data, outbuf2, enc_dec_key))
						return false;
				}
				_prefix.total_len = static_cast<unsigned int>(outbuf2.size()) + _prefix.json_body_len + static_cast<unsigned int>(data.size()) + _prefix.header_len;
				_enc_data = outbuf2;
				_data = data;
			}
			else
			{
				_prefix.json_body_len = json_body.size();
				_json_body = json_body;
				_prefix.total_len = _prefix.json_body_len + static_cast<unsigned int>(data.size()) + _prefix.header_len;
				_data = data;

			}
			return true;
		}

		boost::container::vector<boost::asio::const_buffer> msg_buf::prepare_for_send_msg() const
		{

			boost::container::vector<boost::asio::const_buffer> mb;

			mb.reserve(5);
			boost::asio::const_buffer b1(&_prefix, sizeof(_prefix));
			mb.push_back(b1);
			boost::asio::const_buffer b2(_header.data(), _header.size());
			mb.push_back(b2);
			boost::asio::const_buffer b3(_json_body.data(), _json_body.size());
			mb.push_back(b3);
			if (_enc_data.size() > 0)
			{

				boost::asio::const_buffer b4(_enc_data.data(), _enc_data.size());
				mb.push_back(b4);
			}
			if (_data.size() > 0)
			{
				boost::asio::const_buffer b5(_data.data(), _data.size());
				mb.push_back(b5);
			}

			return mb;
		}


	bool dec_msg_body(msg_buf &mbuf, boost::container::vector<unsigned char> &kid)
	{
		if (kid.empty())
			return true;

		hl::buffer_view thdd(mbuf.get_header().data(), mbuf.get_real_json_header_len());

		boost::container::vector<hl::buffer_view> vaad;

		vaad.push_back(thdd);

		std::size_t dec_ret = hl::crypto::aes_256_gcm::decrypt(
			kid.data(), kid.size(),
			mbuf.get_body().data(), mbuf.get_real_json_body_len(),
			const_cast<void*>(mbuf.get_body().data()), mbuf.get_real_json_body_len(),
			vaad);
		if (!dec_ret)
		{
			//DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "dec failed\n");
			return false;
		}
		mbuf.get_body() = hl::shared_buffer(mbuf.get_body().data(), dec_ret, mbuf.get_body());

		return true;
	}

	bool dec_data_body(const msg_buf &mbuf, boost::container::vector<unsigned char> &kid, unsigned int enc_len, hl::shared_buffer &out)
	{
		if (kid.empty() || enc_len == 0)
		{
			//DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, " enc=%d or key empty\n", enc_len);
			out = hl::shared_buffer(mbuf.get_enc_data().data(), mbuf.get_real_stream_data_len(), mbuf.get_enc_data());
			return true;
		}

		hl::buffer_view thdd(mbuf.get_header().data(), mbuf.get_real_json_header_len());
		boost::container::vector<hl::buffer_view> vaad;
		vaad.push_back(thdd);
		//if(enc_len < mbuf.get_enc_data().size())
		//mbuf.get_data() = hl::shared_buffer(static_cast<const char*>(mbuf.get_enc_data().data())+ enc_len, mbuf.get_enc_data().size(), mbuf.get_enc_data());
		int len = mbuf.get_real_stream_data_len();
		int dec_len = hl::crypto::aes_256_gcm::decrypt_out_len(enc_len);
		hl::shared_buffer tmpbuf;
		void *tmp_buf = tmpbuf.allocate(dec_len);
		if (!tmp_buf)
			return false;
		void *t_buf = const_cast<void*>(mbuf.get_enc_data().data());
		char *out_buf = static_cast<char*>(t_buf) + enc_len - dec_len;

		//PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " len = %d, dec_len=%d, enc_len=%d\n", len, dec_len, enc_len);

		std::size_t dec_ret = hl::crypto::aes_256_gcm::decrypt(
			kid.data(), kid.size(),
			mbuf.get_enc_data().data(), enc_len,
			tmp_buf, dec_len,
			vaad);
		if (!dec_ret)
		{
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "dec failed\n");
			return false;
		}
		memcpy(out_buf, tmp_buf, dec_len);
		//PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "dec len =%d\n", dec_ret);
		out = hl::shared_buffer(out_buf, len - enc_len + dec_len, mbuf.get_enc_data());

		return true;
	}

	ssocket::ssocket(std::shared_ptr<boost::asio::io_context> ioc) : _ioc(ioc),_resolver(*ioc)
	{
		_sock = std::make_shared<boost::asio::ip::tcp::socket>(*_ioc);
	}

	ssocket::~ssocket()
	{
	}
	boost::asio::ip::tcp::socket& ssocket::get_sock()
	{
		return *_sock;
	}
	void ssocket::close()
	{
		if (_dead)
			return;
		_dead = true;
		boost::system::error_code ec;
		_sock->close(ec);
		if (ec)
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "error=%s\n", ec.message().c_str());
	}
	unsigned short ssocket::get_local_port()
	{
		boost::system::error_code ec;
		boost::asio::ip::tcp::endpoint tendpoint = _sock->local_endpoint(ec);
		if (!ec)
			_local_port = tendpoint.port();
		return _local_port;
	}

	stream::stream(std::shared_ptr<http_client> ptr, api_stream_param_t& parm,stream_break_cb sbc) : _http_ptr(ptr), _sdc_funcb(parm.cb), _stream_break_cb(sbc),_timer(*backend::get_io_context(ptr->_chn))
	{
		_enc_json_body = parm.enc_json_body;
		_stream_type = parm.st;
		_channel = parm.ch;
		_business_type = parm.tp;
		_local_ch = _http_ptr->_chn;
		_ioc = backend::get_io_context(_local_ch);
		_str_host = _http_ptr->_host;
		DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "start remote-ch=%d, streamtype=%d, b_type=%d, json_enc=%d, this=%p, rip=%s\n",
			_channel, _stream_type, _business_type, _enc_json_body, this, _http_ptr->_host);
	}
	stream::~stream()
	{
		DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "byebye remote-ch=%d, streamtype=%d, b_type=%d, json_enc=%d, this=%p, rip=%s\n",
			_channel, _stream_type, _business_type, _enc_json_body, this, _str_host.c_str());		
		if(_pcort)
			delete _pcort;
		_pcort = NULL;	
	}
		void stream::start()
		{
			API_STREAM_ENSURE( &stream::start, shared_from_this());
			if (_dead)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "already stopped streamtype=%d, _business_type=%d,this=%p\n",
					_stream_type, _business_type, this);
				return;
			}
			if (!_start_flag)
			{
				_start_flag = true;
			}
			else
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "already started, streamtype=%d, _business_type=%d,this=%p,rip=%s\n", 
					_stream_type, _business_type, this, _str_host.c_str());
				return;
			}
			_sock_ptr = std::make_shared<ssocket>(_ioc);

			stream_info info;
			info.sendflag = true;
			info._kcb = std::bind(&stream::get_key_id_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2);
			info._nclose_cb = std::bind(&stream::stop, shared_from_this());
			info._nlogin_out_cb = std::bind(&stream::main_session_login_out, shared_from_this());
			_my_id = _http_ptr->create_stream_info(info);

			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "start-stream ch=%d, streamtype=%d, b_type=%d, json_enc=%d, localchn=%d, rip=%s, this=%p, _myid=%d\n",
				_channel, _stream_type, _business_type, _enc_json_body, _local_ch, _str_host.c_str(), this, _my_id);
			if(_business_type == E_PREVIEW)
				_recv_buf._stream_buf.resize(_recv_buf._stream_buf_len, 0);

			get_id_key();
			start_stream_timer();
		}

		void stream::add_net_break_record_req(net_break_record_info_s &rinfo)
		{
			API_STREAM_ENSURE( &stream::add_net_break_record_req, shared_from_this(), rinfo);
			if (_dead)
				return;
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "add reqlocalchn=%d, remoteip=%s, this=%p\n", _local_ch, _str_host.c_str(), this);

			_record_info.push(rinfo);
		}

		void stream::continue_recv_data()
		{
			API_STREAM_ENSURE( &stream::continue_recv_data, shared_from_this());
			if (_dead)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "object-dead,rip=%p\n", this);
				return;
			}
			if (!_handsharke_ok)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "noconnect this=%p,rip=%s\n", this, _str_host.c_str());
				return;
			}
			if (_recv_or_sendreq == 0)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "req=0 this=%p,rip=%s\n", this, _str_host.c_str());
				return;
			}
			if (_read_flag)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "_recv_or_sendreq=%d,this=%p, ch=%d,rip=%s\n", _recv_or_sendreq, this, _local_ch, _str_host.c_str());
				return;
			}
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "sendcontinue _recv_or_sendreq=%d,this=%p,rip=%s\n", _recv_or_sendreq, this, _str_host.c_str());
			if (_recv_or_sendreq == 1)
				need_data_req(true);
			else if (_recv_or_sendreq == 2)
				send_net_break_record_req();
			_recv_or_sendreq = 0;
		}
		void stream::send_stream_data(const hl::shared_buffer bf)
		{
			API_STREAM_ENSURE( &stream::send_stream_data, shared_from_this(), bf);
			if (_dead)
				return;
			if (!_handsharke_ok || !_can_send_data)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "handle sharke or send uncomplete t=%p, rip=%s, sendok=%d\n",this , _str_host.c_str(),_can_send_data);
				return;
			}
			int enclen = 0;
			RSFrameHead tmphead;
			if(bf.size() > sizeof(tmphead))
				memcpy(&tmphead, bf.data(), sizeof(tmphead));

			if (tmphead.FrameType == RSAFrame && _enc_data_len)
			{
				enclen = bf.size();
			}

			hl::json::document jhead;
			jhead.AddMember("msg_type", MsgNetFrameData, jhead.GetAllocator());
			jhead.AddMember("session_id", _session_id, jhead.GetAllocator());

			hl::json::string hstr(jhead);
			hl::json::document jbody;
			jbody.AddMember("seq", ++_seq, jbody.GetAllocator());

			if (enclen > 0)
				jbody.AddMember("encrypt_length", hl::crypto::aes_256_gcm::encrypt_out_len(enclen), jbody.GetAllocator());
			else
				jbody.AddMember("encrypt_length", 0, jbody.GetAllocator());

			hl::json::string bstr(jbody);
			msg_buf mb;
			hl::shared_buffer frame_data;

			if (enclen > 0)
			{
				if (!mb.set_msg(hstr, bstr, bf, frame_data, _key))
				{
					return;
				}
			}
			else
			{
				if (!mb.set_msg(hstr, bstr, frame_data, bf, _key))
				{
					return;
				}

			}
			start_send(mb);
		}

		void stream::stop()
		{
			API_STREAM_ENSURE( &stream::stop, shared_from_this());
			if (_dead)
				return;
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "httpstream-this=%p, remoteip=%s\n", this, _str_host.c_str());
			_dead = true;
			if (_sock_ptr)
			{
				_sock_ptr->close();
				_stream_break_cb(e_stream_initiative_close);
			}
			if(_http_ptr)
				_http_ptr->modify_stream_info(_my_id, true);

			_sock_ptr = NULL;
			_http_ptr = NULL;
		}
		void stream::main_session_login_out()
		{
			API_STREAM_ENSURE( &stream::main_session_login_out, shared_from_this());
			if (_dead)
				return;
			_id.clear();
			_key.clear();
			_handsharke_ok = false;
			if(_sock_ptr)
				_sock_ptr->close();
			_sock_ptr = NULL;
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "clearid,httpstream-this=%p, h=%s\n", this, _str_host.c_str());
		}

		void stream::send_heart_beat()
		{
			hl::json::document jhead;
			jhead.AddMember("msg_type", MsgNetHeartBeat, jhead.GetAllocator());
			jhead.AddMember("session_id", _session_id, jhead.GetAllocator());

			hl::json::string hstr(jhead);

			hl::json::document jbody;
			jbody.AddMember("seq", ++_seq, jbody.GetAllocator());
			jbody.AddMember("check_id", _check_id, jbody.GetAllocator());
			hl::json::string bstr(jbody);
			msg_buf mb;

			if (!mb.set_msg(hstr, bstr, _key))
				return;
			if (_business_type == E_NET_BREAK_RECORD)
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "breakrecord send------heart this=%p, f=%d\n", this, _recv_or_sendreq);
			start_send(mb);
		}
		void stream::stream_on_timer()
		{
			if (_dead)
				return;
			start_stream_timer();
			if (!_handsharke_ok)
			{
				if (++_stream_recv_count > _reconnect_timeout )
				{
					_stream_recv_count = 0;
					if (_sock_ptr)
 						_sock_ptr->close();

					_sock_ptr = std::make_shared<ssocket>(backend::get_io_context(_local_ch));

					if (_business_type == E_NET_BREAK_RECORD && _connected )
					{
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "break_record, sttype=%d, this=%p, host=%s\n", _stream_type, this, _str_host.c_str());

						while(!_record_info.empty())
							_record_info.pop();

						if (_sdc_funcb)
						{
							hl::shared_buffer out;
							_sdc_funcb(out, MsgNetBreakRecord);
							_recv_or_sendreq = 2;
							_breakrecordreconnect = true;
						}
					}
					_connected = false;
					_read_flag = false;
					_can_send_data = false;
					if (_id.empty())
						get_id_key();
					else
						send_hello();
				}
				return;
			}
			if (_heart_count++ > _reconnect_timeout)
			{
				_heart_count = 0;
				send_heart_beat();
			}
			if (_stream_recv_count++ > _recv_data_timeout_sec)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "start reconnect sttype=%d, this=%p,host=%s\n", _stream_type, this, _str_host.c_str());
				_handsharke_ok = false;
				_stream_break_cb(e_stream_recv_overtime);
			}

		}
		void stream::start_stream_timer()
		{
			_timer.expires_from_now(std::chrono::seconds(1));
			_timer.async_wait(std::bind(&stream::stream_on_timer, shared_from_this()));
		}

		bool stream::parse_id_key(const char *data, int len)
		{
			hl::json::document hdoc;
			if (hdoc.Parse<rapidjson::kParseStopWhenDoneFlag>(data, len).HasParseError())
			{
				return false;
			}
			if (!hdoc.IsObject())
			{
				return false;
			}

			const hl::json::Value &arr = hl::json::get(hdoc, "id_keys");
			if (!arr.IsArray())
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "parse json =%s, this=%p,rip=%s\n", data,this, _str_host.c_str());
				return false;
			}
			if (arr.Size() <= 0)
				return false;
			if (!arr[0]["id"].IsString())
				return false;
			_id = arr[0]["id"].GetString();
			if (_enc_json_body)
			{
				if (!arr[0]["key"].IsString())
					return false;
				std::string key = arr[0]["key"].GetString();

				int k = hl::crypto::hex::decode_out_size<char, std::string>(key);
				_key.resize(k);
				if (!hl::crypto::hex::decode<std::string>(key, _key.begin()))
				{
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "key decerror k=%d, this=%p,rip=%s\n", k, this, _str_host.c_str());
				}
			}
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "getid=%s, this=%p,rip=%s\n", _id.c_str(), this, _str_host.c_str());
			return true;
		}
		void stream::get_key_id_cb(std::string sb, int &len)
		{
			API_STREAM_ENSURE( &stream::get_key_id_cb, shared_from_this(), sb, len);
			if (_dead)
				return;
			if (!_id.empty())
				return;
			if (!parse_id_key(static_cast<const char*>(sb.data()), sb.size()))
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "recv=%s, error, this=%p, localch=%d, h=%s\n", sb.data(), this, _local_ch, _str_host.c_str());
				return;
			}

			send_hello();
		}
		void stream::get_id_key()
		{
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "start getkeyid this=%p, localch=%d,rip=%s\n",  this, _local_ch, _str_host.c_str());

			std::string sd("{\"number\":1}");
			hl::shared_buffer sb(sd);
			_http_ptr->modify_stream_info(_my_id, false);
			_http_ptr->send_msg("/API/Web/Get_Private_Key", sb, 3, 0, true);
		}

		bool stream::parse_json(int &msg_type, int &res_code)
		{
			{

				std::string ts(static_cast<const char*>(_recv_buf.get_header().data()), _recv_buf.get_real_json_header_len());
				if (!get_jsonbody_value(ts, "msg_type", msg_type))
				{
					//DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "json ffformat error,msg%s, this=%p\n",ts.c_str(), this);
					return false;
				}
			}
			int jbody_len = 0;
			if (_enc_json_body)
			{
				if (_business_type == E_PREVIEW && _handsharke_ok)
				{
					bool data_enc_flag = true;
					if(msg_type == MsgNetFrameData && _recv_buf.get_real_stream_data_len() > 4)
					{
						const char *t_buf = (const char*)(_recv_buf.get_enc_data().data());
						if (t_buf[0] == 'R' && t_buf[1] == 'S' && t_buf[2] == 'F')
						{
							data_enc_flag = false;
						}
					}
					if (data_enc_flag)
					{
						if (!dec_msg_body(_recv_buf, _key))
						{
							//				return false;
						}
						jbody_len = _recv_buf.get_body().size();
					}
					else
					{
						if (_dec_count++ % _dec_interval == 0)
						{

							if (!dec_msg_body(_recv_buf, _key))
							{
								//				return false;
							}
							jbody_len = _recv_buf.get_body().size();
						}
						else
						{
							res_code = re_ok;
							_enc_data_len = 0;
							return true;
						}
					}

				}
				else
				{
					if (!dec_msg_body(_recv_buf, _key))
					{
						//				return false;
					}
					jbody_len = _recv_buf.get_body().size();
				}

			}
			else
			{
				jbody_len = _recv_buf.get_real_json_body_len();
			}
			if (!_handsharke_ok)
			{
				hl::json::document hdoc;
				if (hdoc.Parse<rapidjson::kParseStopWhenDoneFlag>(static_cast<const char*>(_recv_buf.get_body().data()), jbody_len).HasParseError())
				{
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "dddjson format error=%d, this=%p, localch=%d,rip=%s\n",
						hdoc.GetParseError(), this, _local_ch, _str_host.c_str());
					return false;
				}
				if (!hdoc.IsObject())
				{
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "json ffformat error,msg this=%p,rip=%s\n",this, _str_host.c_str());
					return false;
				}

				hl::json::get(hdoc, "session_id", _session_id);
				hl::json::get(hdoc, "check_id", _check_id);
				hl::json::get(hdoc, "result", res_code);
			}
			else
			{
				std::string ts(static_cast<const char*>(_recv_buf.get_body().data()), jbody_len);
				get_jsonbody_value(ts, "result", res_code);
				get_jsonbody_value(ts, "encrypt_length", _enc_data_len);
				get_jsonbody_value(ts, "index_time", _index_time);
			}
			return true;
		}
		template<typename T>
		bool stream::get_jsonbody_value(std::string &ts, const char *fstr,  T &v)
		{
			std::string::size_type pos1 = ts.find(fstr);
			if (pos1 == std::string::npos)
			{
				return false;
			}
			pos1 += strlen(fstr) + 1;
			std::string::size_type pos2 = ts.find(',', pos1);
			if (pos2 == std::string::npos)
			{
				pos2 = ts.find('}', pos1);
				if (pos2 == std::string::npos)
				{
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "json format error,msg=%s, this=%p\n", ts.c_str(), this);
					return false;
				}
			}
			char m[16] = { 0 };
			if (pos2 - pos1 > 16)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "json format error,msg=%s, this=%p\n", ts.c_str(), this);
				return false;
			}
			unsigned int j = 0;
			for (unsigned int i = 0; i < pos2 - pos1; i++)
			{
				if (ts[pos1 + i] != ' ' && ts[pos1 + i] != ':')
				{
					m[j++] = ts[pos1 + i];
				}
			}
			try
			{
				v = boost::lexical_cast<T>(m);
			}
			catch (const boost::bad_lexical_cast &e)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "lexical_cast error,msg=%s, this=%p, m=%s\n", ts.c_str(), this, m);
				return false;
			}
			return true;
		}


		void stream::send_preview_req()
		{
			hl::json::document jhead;
			jhead.AddMember("msg_type", MsgNetPreview, jhead.GetAllocator());
			jhead.AddMember("session_id", _session_id, jhead.GetAllocator());

			hl::json::string hstr(jhead);

			hl::json::document jbody;
			jbody.AddMember("seq", ++_seq, jbody.GetAllocator());
			jbody.AddMember("channel", _channel, jbody.GetAllocator());
			jbody.AddMember("check_id", _check_id, jbody.GetAllocator());
			if(_index_time != 0)
				jbody.AddMember("index_time", _index_time, jbody.GetAllocator());
			if (_stream_type == STREAM_TYPE_MAIN)
				jbody.AddMember("stream_mode", "Mainstream", jbody.GetAllocator());
			else if (_stream_type == STREAM_TYPE_SUB)
				jbody.AddMember("stream_mode", "Substream", jbody.GetAllocator());
			else if (_stream_type == STREAM_TYPE_MOBILE)
				jbody.AddMember("stream_mode", "Mobilestream", jbody.GetAllocator());
			else if (_stream_type == STREAM_TYPE_ZEROCH)
				jbody.AddMember("stream_mode", "Zerostream", jbody.GetAllocator());
			else if (_stream_type == STREAM_TYPE_REPORT)
				jbody.AddMember("stream_mode", "Reportstream", jbody.GetAllocator());
			hl::json::string bstr(jbody);
			msg_buf sb;

			if (!sb.set_msg(hstr, bstr, _key))
				return;
			start_send(sb);
		}

		void stream::send_dualtalk_req()
		{
			hl::json::document jhead;
			jhead.AddMember("msg_type", MsgNetDualtalk, jhead.GetAllocator());
			jhead.AddMember("session_id", _session_id, jhead.GetAllocator());

			hl::json::string hstr(jhead);

			hl::json::document jbody;
			jbody.AddMember("seq", ++_seq, jbody.GetAllocator());
			if (_business_type == E_DUALTALK_CHANNEL)
				jbody.AddMember("channel", _channel, jbody.GetAllocator());
			jbody.AddMember("check_id", _check_id, jbody.GetAllocator());


			hl::json::string bstr(jbody);
			msg_buf sb;

			if (!sb.set_msg(hstr, bstr, _key))
				return;
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "------------send dualktalk req seq=%u,this=%p,rip=%s\n", _seq, this, _str_host.c_str());
			start_send(sb);
		}

		void stream::send_net_break_record_req()
		{
			using namespace rapidjson;
			if (_record_info.empty())
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "req null, this=%p,rip=%s\n",this, _str_host.c_str());
				return;
			}
			net_break_record_info_s &reqinfo = _record_info.front();
			hl::json::document jhead;
			jhead.AddMember("msg_type", MsgNetBreakRecord, jhead.GetAllocator());
			jhead.AddMember("session_id", _session_id, jhead.GetAllocator());

			hl::json::string hstr(jhead);

			hl::json::document jbody;
			jbody.AddMember("seq", ++_seq, jbody.GetAllocator());
			jbody.AddMember("channel", _channel, jbody.GetAllocator());
			jbody.AddMember("check_id", _check_id, jbody.GetAllocator());
			boost::format fstr("%1%/%2%/%3%");
			boost::format tstr("%1%:%2%:%3%");
			fstr % (int)reqinfo.Begin.Month % (int)reqinfo.Begin.Day % (int)reqinfo.Begin.Year;
			GenericValue<UTF8<> > dtmp(fstr.str().c_str(), fstr.size(), jbody.GetAllocator());
			jbody.AddMember("start_date", dtmp, jbody.GetAllocator());
			tstr % (int)reqinfo.Begin.Hour % (int)reqinfo.Begin.Minute % (int)reqinfo.Begin.Second;
			GenericValue<UTF8<> > ttmp(tstr.str().c_str(), tstr.size(), jbody.GetAllocator());
			jbody.AddMember("start_time", ttmp, jbody.GetAllocator());
			fstr.clear();
			tstr.clear();
			fstr % (int)reqinfo.End.Month % (int)reqinfo.End.Day % (int)reqinfo.End.Year;
			GenericValue<UTF8<> > edtmp(fstr.str().c_str(), fstr.size(), jbody.GetAllocator());
			jbody.AddMember("end_date", edtmp, jbody.GetAllocator());
			tstr % (int)reqinfo.End.Hour % (int)reqinfo.End.Minute % (int)reqinfo.End.Second;
			GenericValue<UTF8<> > ettmp(tstr.str().c_str(), tstr.size(), jbody.GetAllocator());
			jbody.AddMember("end_time", ettmp, jbody.GetAllocator());

			jbody.AddMember("stream_type", reqinfo.stream_type, jbody.GetAllocator());
			jbody.AddMember("record_type", reqinfo.recordType, jbody.GetAllocator());

			hl::json::string bstr(jbody);
			msg_buf sb;

			if (!sb.set_msg(hstr, bstr, _key))
				return;
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "------------send reqjbody=%s, this=%p,rip=%s\n", bstr.data(),this, _str_host.c_str());
			start_send(sb);
			_record_info.pop();
			read_prefix();
		}

		void stream::need_data_req(bool bneed)
		{
			hl::json::document jhead;
			jhead.AddMember("msg_type", MsgNetNeedMoreFrame, jhead.GetAllocator());
			jhead.AddMember("session_id", _session_id, jhead.GetAllocator());

			hl::json::string hstr(jhead);

			hl::json::document jbody;
			jbody.AddMember("seq", ++_seq, jbody.GetAllocator());
			jbody.AddMember("need_data", bneed, jbody.GetAllocator());
			jbody.AddMember("check_id", _check_id, jbody.GetAllocator());

			hl::json::string bstr(jbody);
			msg_buf sb;

			if (!sb.set_msg(hstr, bstr, _key))
				return;
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "seq=%u, this=%p, bneed=%d, _recv_or_sendreq=%d,rip=%s\n", _seq, this, bneed, _recv_or_sendreq, _str_host.c_str());
			start_send(sb);
			if(bneed)
				read_prefix();
		}
		void stream::handle_prev_data(const boost::system::error_code& ec, size_t bytes_transferred)
		{
			if (_dead)
				return;
			if (ec)
			{
				_handsharke_ok = false;
				_id.clear();
				_key.clear();
				if (_sock_ptr)
				{
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "error=%s, this=%p,p=%d,rip=%s\n", ec.message().c_str(), this, _sock_ptr->get_local_port(), _str_host.c_str());
					_sock_ptr->close();
					_sock_ptr = NULL;
				}
				_stream_break_cb(e_net_read_error);
			}
			else
			{
				_stream_recv_count = 0;
				_recv_buf._recv_len += bytes_transferred;
				parse_prev_msg();
			}
		}
		void stream::recv_msg_and_data()
		{
			boost::asio::mutable_buffer rbuf = boost::asio::buffer(_recv_buf._stream_buf.data() + _recv_buf._recv_len, _recv_buf._stream_buf_len - _recv_buf._recv_len);
			if(_sock_ptr)
			_sock_ptr->async_read_some( rbuf, std::bind(&stream::handle_prev_data ,shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

#include <boost/asio/yield.hpp>
		void stream::parse_prev_msg()
		{
			if (!_pcort)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "this=%p,sbuf=%p,size=%d,rlen=%d,poffset=%d,tot=%d, hl=%d, bl=%d\n",
					this, _recv_buf._stream_buf.data(), _recv_buf._stream_buf.size(),
					_recv_buf._recv_len, _recv_buf._parsed_offset, _recv_buf._prefix.total_len,
					_recv_buf.get_real_json_header_len(), _recv_buf.get_real_json_body_len());
				return;
			}
			reenter(*_pcort)
			{
				while (true)
				{
					while (_recv_buf._recv_len - _recv_buf._parsed_offset < _recv_buf.get_prefix_size())
					{
						if (_recv_buf._recv_len == _recv_buf._stream_buf_len)
						{
							_recv_buf._recv_len -= _recv_buf._parsed_offset;
							memmove(_recv_buf._stream_buf.data(), _recv_buf._stream_buf.data() + _recv_buf._parsed_offset, _recv_buf._recv_len);
							_recv_buf._parsed_offset = 0;
						}

						yield recv_msg_and_data();
					}
					_px = (msg_buf::msg_prefix*)(_recv_buf._stream_buf.data() + _recv_buf._parsed_offset);
					_recv_buf._prefix.header_len = _px->header_len;
					_recv_buf._prefix.json_body_len = _px->json_body_len;
					_recv_buf._prefix.tag = _px->tag;
					_recv_buf._prefix.total_len = _px->total_len;
//					memcpy(&_recv_buf._prefix, _recv_buf._stream_buf.data() + _recv_buf._parsed_offset, _recv_buf.get_prefix_size());
					if (!_recv_buf._prefix.is_valid_req())
					{
						_handsharke_ok = false;
						if (_sock_ptr)
						{
							_sock_ptr->close();
							_sock_ptr = NULL;
						}
						return;
					}
					if (_recv_buf._stream_buf_len < _recv_buf._prefix.total_len + _recv_buf.get_prefix_size())
					{
						if (_recv_buf._prefix.total_len > 1024 * 1024 * 15)
						{
							DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, " reclen=%d this=%p, buflen=%d,_recv_buf._parsed_offset=%d ,_recv_buf._prefix.total_len=%d \n",
								_recv_buf._recv_len, this, _recv_buf._stream_buf_len, _recv_buf._parsed_offset, _recv_buf._prefix.total_len);

							_handsharke_ok = false;
							if (_sock_ptr)
							{
								_sock_ptr->close();
								_sock_ptr = NULL;
							}
							return;
						}
						_recv_buf._stream_buf_len = _recv_buf._prefix.total_len  + _recv_buf.get_prefix_size() + 1024 ;
						_recv_buf._stream_buf.resize(_recv_buf._stream_buf_len);
					}
					if (_recv_buf._stream_buf_len - _recv_buf._parsed_offset < _recv_buf._prefix.total_len + _recv_buf.get_prefix_size())
					{
						_recv_buf._recv_len -= _recv_buf._parsed_offset;
						memmove(_recv_buf._stream_buf.data(), _recv_buf._stream_buf.data() + _recv_buf._parsed_offset, _recv_buf._recv_len);
						_recv_buf._parsed_offset = 0;
					}
					while (_recv_buf._recv_len - _recv_buf._parsed_offset < _recv_buf._prefix.total_len + _recv_buf.get_prefix_size())
					{
						yield recv_msg_and_data();
					}
					if (!_recv_buf.set_hl_shared_buf(_recv_buf._stream_buf.data() + _recv_buf._parsed_offset + _recv_buf.get_prefix_size()))
					{
						_handsharke_ok = false;
						if (_sock_ptr)
						{
							_sock_ptr->close();
							_sock_ptr = NULL;
						}
						DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "pre:this=%p,sbuf=%p,size=%d,rlen=%d,poffset=%d,tot=%d, hl=%d, bl=%d\n",
							this, _recv_buf._stream_buf.data(), _recv_buf._stream_buf.size(),
							_recv_buf._recv_len, _recv_buf._parsed_offset, _recv_buf._prefix.total_len,
							_recv_buf.get_real_json_header_len(), _recv_buf.get_real_json_body_len());
						return;
					}
					_recv_buf._parsed_offset += _recv_buf._prefix.total_len + _recv_buf.get_prefix_size();
					if (_recv_buf._parsed_offset == _recv_buf._recv_len)
					{
						_recv_buf._parsed_offset = 0;
						_recv_buf._recv_len = 0;
					}
					yield consume_data();
				}
			}
		}
#include <boost/asio/unyield.hpp>
		void stream::consume_data()
		{
			int msg_type = 0, res_code = 0;
			if (!parse_json(msg_type, res_code))
			{

				_handsharke_ok = false;
				if (_sock_ptr)
				{
					_sock_ptr->close();
					_sock_ptr = NULL;
				}
				return;
			}

			switch (msg_type)
			{
			case MsgNetSayHello:
			{
				handle_hello_resp(msg_type, res_code);
				parse_prev_msg();
				break;
			}
			case MsgNetPreview:
			case MsgNetPlayback:
			case MsgNetDownload:
			case MsgNetDualtalk:
			case MsgNetBreakRecord:
			{
				if (res_code == re_ok)
				{
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "succmsg_type=%d, this=%p, _business_type=%d, rip=%s\n", msg_type, this, _business_type, _str_host.c_str());
					_enc_data_len = 0;
					parse_prev_msg();
				}
				else
				{
					_handsharke_ok = false;
					_stream_break_cb((stream_break_status_e)res_code);
					if (_sock_ptr)
					{
						DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "error msg_type=%d, res_code=%d, this=%p, port=%d, rip=%s\n", msg_type, res_code, this, _sock_ptr->get_local_port(), _str_host.c_str());
						_sock_ptr->close();
						_sock_ptr = NULL;
					}
				}
				break;
			}
			default:
			{
				if ( _id.empty())
				{
					_handsharke_ok = false;
					if (_sock_ptr)
					{
						DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "reconnect msgtype =%d, error_code=%d, port=%d,rip=%s\n", msg_type, res_code, _sock_ptr->get_local_port(), _str_host.c_str());
						_sock_ptr->close();
						_sock_ptr = NULL;
					}
					return;
				}
				_stream_recv_count = 0;
				get_stream_data(msg_type, res_code);
			}
			}
		}

		void stream::get_stream_data(int msg_type, int res_code)
		{
			if (_recv_buf.get_real_json_header_len() == 0)
				return;
			hl::shared_buffer out;
			boost::system::error_code error_code;
			switch (msg_type)
			{
			case MsgNetFrameData:
				if (_print_frist)
				{
					_print_frist = false;
					if(_key.empty())
						DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "ccmsg_type=%d,this=%p, _business_type=%d, _enc_data_len=%d\n", msg_type, this, _business_type, _enc_data_len);
					else
						DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "ccmsg_type=%d,this=%p, _business_type=%d, _enc_data_len=%d\n", msg_type, this, _business_type, _enc_data_len);
				}
				if (!dec_data_body(_recv_buf, _key, _enc_data_len, out))
				{
					_handsharke_ok = false;
					if (_sock_ptr)
					{
						_sock_ptr->close();
						_sock_ptr = NULL;
					}
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "dec failed msg_type=%d,this=%p, _business_type=%d, _enc_data_len=%d\n", msg_type, this, _business_type, _enc_data_len);
					_stream_break_cb(e_dec_failed);
				}
				else
				{
					if (_sdc_funcb)
					{
						char ret = _sdc_funcb(out, MsgNetFrameData);
						_stream_break_cb(e_stream_success);

						if (_business_type == E_NET_BREAK_RECORD)
						{
							//RSFrameHead *testhead = (RSFrameHead*)out.data();
							//DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "this=%p,outlen=%d, ret=%d, ftype=%d, fno=%u, fsize=%u\n",
								//this,out.size(), ret, testhead->FrameType,testhead->FrameNo, testhead->FrameSize);

							if (ret != 0 )
							{
								DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "this=%p,ret=%d,rip=%s\n",this, ret, _str_host.c_str());
								_recv_or_sendreq = 1;
								need_data_req(false);
								return;
							}
						}
					}
					if(_business_type == E_PREVIEW)
						parse_prev_msg();
					else
					{
						if (_sock_ptr)
							read_prefix();
					}
				}

				break;
			case MsgNetHeartBeat:
				if (_business_type == E_PREVIEW)
					parse_prev_msg();
				else
				{
					read_prefix();
				}
				break;
			case MsgNetFileEnd:
				if (_sdc_funcb)
				{
					char ret = _sdc_funcb(out, MsgNetFileEnd);
					if (_business_type == E_NET_BREAK_RECORD)
					{
						DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "this=%p,ret=%d,rip=%s\n", this, ret, _str_host.c_str());
						if (ret == 0)
						{
							if (_record_info.empty())
							{
								_recv_or_sendreq = 2;
								DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "req null, this=%p\n", this);
								return;
							}
							_recv_or_sendreq = 0;
							if (_sock_ptr)
							  send_net_break_record_req();
						}
						else
							_recv_or_sendreq = 2;
					}
				}

				break;
			case MsgNetNoFrameData:
				if (_sdc_funcb)
				{
					char ret = _sdc_funcb(out, MsgNetNoFrameData);
					if (_business_type == E_NET_BREAK_RECORD)
					{
						DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "this=%p,ret=%d,rip=%s\n", this, ret, _str_host.c_str());
						if (ret == 0)
						{
							if (_record_info.empty())
							{
								_recv_or_sendreq = 2;
								DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "req null, this=%p\n", this);
								return;
							}
							_recv_or_sendreq = 0;
							if (_sock_ptr)
								send_net_break_record_req();
						}
						else
							_recv_or_sendreq = 2;
					}
				}

				break;
			case MsgNetNeedMoreFrame:
				read_prefix();
				break;
			default:
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "recv msg error=%d,this=%p, result=%d,h=%s\n", msg_type,this,res_code,_str_host.c_str());
				_handsharke_ok = false;
				if (_sock_ptr)
				{
					_sock_ptr->close();
					_sock_ptr = NULL;
				}
				break;
			}
		}

		void stream::handle_hello_resp(int msg_type, int res_code)
		{
			if (_session_id.empty() || _check_id.empty())
			{
				_key.clear();
				_id.clear();
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "kmsgtype =%d, error_code=%d,this=%p, h=%s\n", msg_type, res_code,this, _str_host.c_str());
				_handsharke_ok = false;
				if (_sock_ptr)
				{
					_sock_ptr->close();
					_sock_ptr = NULL;
				}
				return;
			}
			if (res_code == re_key_id_not_found || res_code == re_close_direct)
			{
				_key.clear();
				_id.clear();
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "kmsgtype =%d, error_code=%d, this=%p, h=%s\n", msg_type, res_code,this, _str_host.c_str());
				_handsharke_ok = false;
				if (_sock_ptr)
				{
					_sock_ptr->close();
					_sock_ptr = NULL;
				}
				return;
			}

			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "handsharkok succmsg_type=%d, this=%p, _business_type=%d, rip=%s\n",
				msg_type, this, _business_type, _str_host.c_str());
			_handsharke_ok = true;
			if(_business_type == E_NET_BREAK_RECORD && _breakrecordreconnect)
			{
				hl::shared_buffer out;
				_sdc_funcb(out, MsgNetBreakRecordConnected);
			}

			switch (_business_type)
			{
			case E_PREVIEW:
				send_preview_req();
				break;
			case E_DUALTALK_DEV:
			case E_DUALTALK_CHANNEL:
				send_dualtalk_req();
				read_prefix();
				break;
			case E_NET_BREAK_RECORD:
			{	
				if(!_breakrecordreconnect)
				{
				send_net_break_record_req();
				_recv_data_timeout_sec = 600;
				}
				break;
			}
			default:
				break;
			}
			return;
		}

		void stream::read_prefix()
		{
			if (!_read_flag)
			{
				_read_flag = true;
				if (_sock_ptr)
				_sock_ptr->async_read(_recv_buf.get_prefix_buf(), std::bind(&stream::handle_prefix, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}
		}

		void stream::handle_msg(const boost::system::error_code& error, size_t bytes_transferred)
		{
			//HL_STRAND_ENSURE(&stream::handle_msg, shared_from_this(), error, bytes_transferred);

			if (_dead)
				return;
			_read_flag = false;
			if (error)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "error=%s,h=%s\n", error.message().c_str(),_str_host.c_str());
				_handsharke_ok = false;
				if (_sock_ptr)
				{
					_sock_ptr->close();
					_sock_ptr = NULL;
				}
				_stream_break_cb(e_net_read_error);
				return;
			}

			int msg_type, res_code = 0;
			if (!parse_json(msg_type, res_code))
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "error=%s,h=%s\n", error.message().c_str(),_str_host.c_str());
				_handsharke_ok = false;
				if (_sock_ptr)
				{
					_sock_ptr->close();
					_sock_ptr = NULL;
				}
				return;
			}

			switch (msg_type)
			{
			case MsgNetSayHello:
				handle_hello_resp(msg_type, res_code);
				break;
			case MsgNetPreview:
			case MsgNetPlayback:
			case MsgNetDownload:
			case MsgNetDualtalk:
			case MsgNetBreakRecord:
			{
				if (res_code == re_ok)
				{
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "succmsgtype=%d, this=%p, _business_type=%d, rip=%s\n",
						msg_type, this, _business_type, _str_host.c_str());
					_can_send_data = true;
					read_prefix();
			}
			else
				{
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "reconnect msgtype =%d, error_code=%d, this=%p, bt=%d rip=%s\n",
						msg_type, res_code, this, _business_type,_str_host.c_str());
					_handsharke_ok = false;
					_stream_break_cb((stream_break_status_e)res_code);
					if (_sock_ptr)
					{
						_sock_ptr->close();
						_sock_ptr = NULL;
					}
				}
				break;
			}
			default:
			{
				if ( _id.empty())
				{
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "reconnect msgtype =%d, error_code=%d, this=%p, bt=%d rip=%s\n",
						msg_type, res_code,this, _business_type,_str_host.c_str());
					_handsharke_ok = false;
					if (_sock_ptr)
					{
						_sock_ptr->close();
						_sock_ptr = NULL;
					}
					return;
				}
				get_stream_data(msg_type, res_code);
			}
			}
		}
		void stream::handle_prefix(const boost::system::error_code& error, size_t bytes_transferred)
		{
			//HL_STRAND_ENSURE(&stream::handle_prefix, shared_from_this(), error, bytes_transferred);
			if (_dead)
				return;
			if (error)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "error=%s, this=%p,h=%s\n", error.message().c_str(), this, _str_host.c_str());
				_handsharke_ok = false;
				_read_flag = false;
				if (_sock_ptr)
				{
					_sock_ptr->close();
					_sock_ptr = NULL;
				}
				_stream_break_cb(e_net_read_error);
				return;
			}
			_stream_recv_count = 0;
			boost::container::vector<boost::asio::mutable_buffer> mbuf;

			if (!_recv_buf.prepare_for_recv_msg(mbuf))
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "this=%p,h=%s\n", this,_str_host.c_str());
				_handsharke_ok = false;
				_read_flag = false;
				if (_sock_ptr)
				{
					_sock_ptr->close();
					_sock_ptr = NULL;
				}
				return;
			}
			if (_sock_ptr)
			_sock_ptr->async_read(mbuf, std::bind(&stream::handle_msg, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}
		void stream::over_send(const boost::system::error_code& error, std::size_t bytes_transferred)
		{
			if (_dead)
				return;
			_in_sending = false;

			if (error)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "error=%s, this=%p,h=%s\n", error.message().c_str(), this,_str_host.c_str());
				if (!_send_queue.empty())
				{
					msg_buf &buf = _send_queue.front();
					DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "error-this=%p, msghead=%s\n", this, (const char*)buf.get_header().data());
				}
				_handsharke_ok = false;
				if (_sock_ptr)
				{
					_sock_ptr->close();
					_sock_ptr = NULL;
				}
				return;
			}

			if (!_send_queue.empty())
				_send_queue.pop();

			if (!_send_queue.empty())
			{
				msg_buf &buf = _send_queue.front();
				_in_sending = true;
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "this=%p, msghead=%s\n", this, (const char*)buf.get_header().data());
				if(_sock_ptr)
				_sock_ptr->async_write(buf.prepare_for_send_msg(), std::bind(&stream::over_send, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}
		}
		void stream::start_send(msg_buf &bf)
		{
			_send_queue.push(bf);
			msg_buf &buf = _send_queue.front();
			if (!_in_sending)
			{
				//DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_DGB, "this =%p ,msghead=%s\n",this, (const char*)buf.get_header().data());

				_in_sending = true;
				if (_sock_ptr)
				_sock_ptr->async_write(buf.prepare_for_send_msg(), std::bind(&stream::over_send, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}
		}
		void stream::over_connect(const boost::system::error_code& error)
		{
			if (_dead)
				return;
			if (error)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "error=%s, this=%p\n", error.message().c_str(), this);
				_handsharke_ok = false;
				_stream_break_cb(e_net_connect_error);
				return;
			}
			while (!_send_queue.empty())
			{
				_send_queue.pop();
			}
			_connected = true;
			if (_sock_ptr)
			DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_INFO, "sttype=%d,localport=%d, bussines=%d,this=%p,rip=%s, _read_flag=%d\n", 
				_stream_type, _sock_ptr->get_local_port(), _business_type, this, _str_host.c_str(), _read_flag);
			hl::json::document jhead;
			jhead.AddMember("msg_type", MsgNetSayHello, jhead.GetAllocator());
			jhead.AddMember("key_id", _id, jhead.GetAllocator());

			hl::json::string hstr(jhead);

			hl::json::document jbody;
			jbody.AddMember("seq", ++_seq, jbody.GetAllocator());
			hl::json::string bstr(jbody);
			msg_buf mb;

			if (!mb.set_msg(hstr, bstr, _key))
				return;
			start_send(mb);

			_recv_buf.reset();

			if (_business_type == E_PREVIEW)
			{
				if (_pcort)
					delete _pcort;
				_pcort = new boost::asio::coroutine;
				recv_msg_and_data();
			}
			else
				read_prefix();
		}

		void stream::on_resolve(const boost::system::error_code& error, tcp::resolver::results_type results)
		{
			if (_dead)
				return;
			if (error)
			{
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "dns parse error:%s,this=%p,host=%s\n", error.message().c_str(), this,_str_host.c_str());
				_handsharke_ok = false;
				_stream_break_cb(e_net_connect_error);
				return;
			}
			if (_sock_ptr)
			_sock_ptr->async_connect(results, std::bind(&stream::over_connect, shared_from_this(), std::placeholders::_1));
		}
		void stream::send_hello()
		{
			if (_connected)
				return;
			if (_sock_ptr)
						_sock_ptr->async_resolve(_str_host.c_str(), _http_ptr->_port,
				std::bind(&stream::on_resolve, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			else
				DBG_RSSTREAMC_PRINT(LEVE_RSHTTPC_ERR, "fata error cccccccccc,rip=%s\n", _str_host.c_str());
		}

}
//------------------------------------------------------------------------------

