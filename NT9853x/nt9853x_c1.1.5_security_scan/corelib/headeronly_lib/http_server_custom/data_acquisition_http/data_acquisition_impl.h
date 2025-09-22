#pragma once

#include <boost/function.hpp>
#include <boost/make_shared.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <httpapi_intf.h>
#include <map>
#include <hl/uuid_generator.h>
#include <hl/mutex.h>
#include <http_server_custom/data_acquisition_http/data_acquisition.h>

namespace hl
{
	namespace Download_data
	{

            void data_transmission::impl_callback(bool isok, const hl::shared_buffer& data_content)
			{
				if(isok && data_content.size() != 0)
				{
					_data_number = data_content;
					api_service_sender( true, _conn, _body);
				}
				else if (isok && data_content.size() == 0)
				{
					close();
					return;
				}
				else
				{
					_is_get_data = false;
					_data_number = data_content;
					api_service_sender(true, _conn, _body);
				}
			}

			bool data_transmission::start()
			{
				return mini_http::is_start(_conn, _body, _ret_data, _rfs_interface, _farmeNo, _isSequel, _endtime, _api_name);
			}

			void data_transmission::get_data()
			{
				mini_http::get_data(std::bind(&data_transmission::impl_callback, shared_from_this(), std::placeholders::_1, std::placeholders::_2), _rfs_interface, _farmeNo, _isSequel, _endtime, _api_name);
			}

			void data_transmission::close()
			{
				if (!_dead)
				{
					_dead = true;
					_conn->done(false);
					mini_http::stop();
				}
			}

			void data_transmission::verify_return(bool result, const web::__detail::session_certification& _impl, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				if (!result)
					return;
				if (_impl != NULL)
				{
					_cb = _impl;
				}
				api_service_sender(result, conn, body);
			}

			data_transmission::data_transmission(const web::register_api_param& param)
			{
				_dead = false;
				_is_get_data = true;
				_isSequel = true;
				_param = param;
			}

			data_transmission::~data_transmission()
			{
				
			}

#include <boost/asio/yield.hpp>

			void data_transmission::api_service_sender(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				if (!result || _dead)
				{
					return;
				}

				reenter(this)
				{
					_conn = conn;

					yield web::certification_api(conn, _param, boost::bind(&data_transmission::verify_return, shared_from_this(), std::placeholders::_1, std::placeholders::_2,conn, body));

					conn->set_data_callback(HL_STRAND_BIND(&data_transmission::api_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					yield conn->auth_result(true, true);
					_body = body;
					conn->set_close_notify(HL_STRAND_BIND(&data_transmission::close, shared_from_this()));
					if (!start())
					{
						conn->rep->set_content_type("text/plain");
						conn->rep->set_code(conn->rep->bad_request);
						conn->rep->set_content((char*)_ret_data.data(), _ret_data.size());
						yield conn->write_reply(NULL, false);
						close();
						return;
					}
					conn->rep->set_content_length(0, true);
					yield conn->write_reply(HL_STRAND_BIND(&data_transmission::api_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

					conn->start();					
					while (1)
					{
						yield get_data();
						if (!_is_get_data)
						{
							conn->rep->set_content_type("text/plain");
							conn->rep->set_code(conn->rep->internal_server_error);
							conn->rep->set_content((char*)_data_number.data(), _data_number.size());
							yield conn->write_reply(NULL, false);
							if (_cb != NULL)
								_cb();
							close();
							return;
						}
						yield conn->write((char*)_data_number.data(), _data_number.size(), HL_STRAND_BIND(&data_transmission::api_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					}
				}
			}
#include <boost/asio/unyield.hpp>
		void api_register_Time(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, const web::register_api_param& param)
		{
		    boost::make_shared<data_transmission>(param)->api_service_sender(result, conn, body);
		}	
	}

	void transmission_handlerapi_register(const web::register_api_param& param)
	{
		register_request_handler(param.prefix, HL_STRAND_BIND(Download_data::api_register_Time, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, param), param.is_internal, param.max_body_size, param.is_exact, param.is_auth);
	}
}

