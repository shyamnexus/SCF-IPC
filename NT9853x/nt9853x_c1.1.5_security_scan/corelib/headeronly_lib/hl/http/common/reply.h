#pragma once

#include <boost/container/map.hpp>
#include <boost/container/vector.hpp>

#include <hl/smart_buffer.h>
#include <hl/json.h>

#include <boost/foreach.hpp>

#include <boost/asio/buffer.hpp>
#include <boost/lexical_cast.hpp>

#include <hl/http/common/request.h>

namespace hl
{
	namespace http
	{
		namespace __detail
		{
			namespace misc_strings
			{
				const char httpver11[] = { 'H', 'T', 'T', 'P', '/', '1', '.', '1', ' ' };
				const char name_value_separator[] = { ':', ' ' };
				const char crlf[] = { '\r', '\n' };
			};

			class reply
			{
			public:
				enum status_code_enum
				{
					switching_protocols = 101,
					ok = 200,
					created = 201,
					accepted = 202,
					non_authoritative_information = 203,
					no_content = 204,
					reset_content = 205,
					partial_content = 206,
					multiple_choices = 300,
					moved_permanently = 301,
					found = 302,
					see_other = 303,
					not_modified = 304,
					use_proxy = 305,
					temporary_redirect = 307,
					bad_request = 400,
					unauthorized = 401,
					payment_required = 402,
					forbidden = 403,
					not_found = 404,
					method_not_allowed = 405,
					not_acceptable = 406,
					proxy_authentication_required = 407,
					request_timeout = 408,
					conflict = 409,
					gone = 410,
					length_required = 411,
					precondition_failed = 412,
					payload_too_large = 413,
					uri_too_long = 414,
					unsupported_media_type = 415,
					range_not_satisfiable = 416,
					expectation_failed = 417,
					upgrade_required = 426,
					internal_server_error = 500,
					not_implemented = 501,
					bad_gateway = 502,
					service_unavailable = 503,
					gateway_timeout = 504,
					http_version_not_supported = 505
				};

				reply() :_status_code(ok), _is_unknow_size(false), _need_csp(true)
				{

				}

				void set_code(status_code_enum code)
				{
					_status_code = code;
				}

				void set_header(const std::string& name, const std::string& value)
				{
					if (is_unduplicate_header(name))
						_headers[name] = value;
					else
						_multi_headers.emplace_back(name, value);
				}

				void set_content_type(const std::string& content_type)
				{
					_headers["Content-Type"] = content_type;
				}

				bool has_content_type()
				{
					return (_headers.find("Content-Type") != _headers.end());
				}

				void set_content(const void* p, size_t size)
				{
					hl::shared_buffer sb(p, size);
					_shared_buffer = sb;
				}

				void set_content(const hl::shared_buffer& sb)
				{
					_shared_buffer = sb;
				}

				hl::shared_buffer get_content()
				{
					return _shared_buffer;
				}

				void set_content_length(size_t size, bool is_unknow_size = false)
				{
					_is_unknow_size = is_unknow_size;

					if (!is_unknow_size)
					{
						std::string length = boost::lexical_cast<std::string>(size);
						_headers["Content-Length"] = length;
					}
				}

				void set_need_csp(bool need)
				{
					_need_csp = need;
				}


				std::vector<boost::asio::const_buffer> to_buffers(bool is_https, bool is_persistent_conn = true)
				{
					std::vector<boost::asio::const_buffer> buffers;
					buffers.reserve(64);

					buffers.emplace_back(boost::asio::buffer(misc_strings::httpver11));
					buffers.emplace_back(boost::asio::buffer(code_to_buffer(_status_code)));

					if (_headers.find("Content-Length") == _headers.end() && !_is_unknow_size)
					{
						if (_shared_buffer.size())
						{
							_headers["Content-Length"] = boost::lexical_cast<std::string>(_shared_buffer.size());
						}
						else
						{
							_headers["Content-Length"] = "0";
						}
					}

					if (!is_persistent_conn)
						_headers["Connection"] = "close";

					//_headers["X-Content-Security-Policy"] = "default-src 'self'";
					//_headers["Content-Security-Policy"] = "default-src 'self'";

					/*_headers["X-Content-Security-Policy"] = 
						"default-src 'self'; script-src * 'unsafe-inline'";*/
					if (_need_csp)
					{
						if (_headers.find("Content-Security-Policy") == _headers.end())
							_headers["Content-Security-Policy"] =
							"default-src 'self'; style-src 'self' 'unsafe-inline'; script-src 'self' 'unsafe-eval'  'unsafe-inline'; worker-src 'self' data: blob:; media-src 'self' data: blob:; img-src 'self' data:";
					}

					_headers["X-Content-Type-Options"] = "nosniff";
					_headers["X-XSS-Protection"] = "1; mode=block";
					_headers["X-Frame-Options"] = "SAMEORIGIN";
					_headers["X-Robots-Tag"] = "noindex";

					if (is_https)
						_headers["Strict-Transport-Security"] = "max-age=315360000; includeSubDomains";

					BOOST_FOREACH(map_t::value_type & v, _headers)
					{
						buffers.emplace_back(boost::asio::buffer(v.first));
						buffers.emplace_back(boost::asio::buffer(misc_strings::name_value_separator));
						buffers.emplace_back(boost::asio::buffer(v.second));
						buffers.emplace_back(boost::asio::buffer(misc_strings::crlf));
					}

					BOOST_FOREACH(auto& v, _multi_headers)
					{
						buffers.emplace_back(boost::asio::buffer(v.first));
						buffers.emplace_back(boost::asio::buffer(misc_strings::name_value_separator));
						buffers.emplace_back(boost::asio::buffer(v.second));
						buffers.emplace_back(boost::asio::buffer(misc_strings::crlf));
					}

					buffers.emplace_back(boost::asio::buffer(misc_strings::crlf));

					if (_shared_buffer.size())
					{
						buffers.emplace_back(boost::asio::buffer(_shared_buffer.data(), _shared_buffer.size()));
					}

					return buffers;
				}

				void reset()
				{
					_status_code = ok;
					_headers.clear();
					_multi_headers.clear();
					_shared_buffer.reset();
				}

			private:
				status_code_enum _status_code;
				typedef std::map<std::string, std::string> map_t;
				map_t _headers;
				std::vector<std::pair<std::string, std::string>> _multi_headers;


				hl::shared_buffer _shared_buffer;
				bool _is_unknow_size;
				bool _need_csp;

				boost::asio::const_buffer code_to_buffer(status_code_enum status)
				{
					static const char s_ok[] = "200 OK\r\n";
					static const char s_created[] = "201 Created\r\n";
					static const char s_accepted[] = "202 Accepted\r\n";
					static const char s_no_content[] = "204 No Content\r\n";
					static const char s_multiple_choices[] = "300 Multiple Choices\r\n";
					static const char s_moved_permanently[] = "301 Moved Permanently\r\n";
					static const char s_found[] = "302 Found\r\n";
					static const char s_not_modified[] = "304 Not Modified\r\n";
					static const char s_temporary_redirect[] = "307 Temporary Redirect\r\n";
					static const char s_bad_request[] = "400 Bad Request\r\n";
					static const char s_unauthorized[] = "401 Unauthorized\r\n";
					static const char s_forbidden[] = "403 Forbidden\r\n";
					static const char s_not_found[] = "404 Not Found\r\n";
					static const char s_method_not_allowed[] = "405 Method Not Allowed\r\n";
					static const char s_payload_too_large[] = "413 Payload Too Large\r\n";
					static const char s_uri_too_long[] = "414 URI Too Long";
					static const char s_unsupported_media_type[] = "415 Unsupported Media Type";
					static const char s_internal_server_error[] = "500 Internal Server Error\r\n";
					static const char s_not_implemented[] = "501 Not Implemented\r\n";
					static const char s_bad_gateway[] = "502 Bad Gateway\r\n";
					static const char s_service_unavailable[] = "503 Service Unavailable\r\n";

					switch (status)
					{
					case ok:
						return boost::asio::buffer(s_ok, sizeof(s_ok) - 1);
					case created:
						return boost::asio::buffer(s_created, sizeof(s_created) - 1);
					case accepted:
						return boost::asio::buffer(s_accepted, sizeof(s_accepted) - 1);
					case no_content:
						return boost::asio::buffer(s_no_content, sizeof(s_no_content) - 1);
					case multiple_choices:
						return boost::asio::buffer(s_multiple_choices, sizeof(s_multiple_choices) - 1);
					case moved_permanently:
						return boost::asio::buffer(s_moved_permanently, sizeof(s_moved_permanently) - 1);
					case found:
						return boost::asio::buffer(s_found, sizeof(s_found) - 1);
					case not_modified:
						return boost::asio::buffer(s_not_modified, sizeof(s_not_modified) - 1);
					case temporary_redirect:
						return boost::asio::buffer(s_temporary_redirect, sizeof(s_temporary_redirect) - 1);
					case bad_request:
						return boost::asio::buffer(s_bad_request, sizeof(s_bad_request) - 1);
					case unauthorized:
						return boost::asio::buffer(s_unauthorized, sizeof(s_unauthorized) - 1);
					case forbidden:
						return boost::asio::buffer(s_forbidden, sizeof(s_forbidden) - 1);
					case not_found:
						return boost::asio::buffer(s_not_found, sizeof(s_not_found) - 1);
					case method_not_allowed:
						return boost::asio::buffer(s_method_not_allowed, sizeof(s_method_not_allowed) - 1);
					case payload_too_large:
						return boost::asio::buffer(s_payload_too_large, sizeof(s_payload_too_large) - 1);
					case uri_too_long:
						return boost::asio::buffer(s_uri_too_long, sizeof(s_uri_too_long) - 1);
					case unsupported_media_type:
						return boost::asio::buffer(s_unsupported_media_type, sizeof(s_unsupported_media_type) - 1);
					case internal_server_error:
						return boost::asio::buffer(s_internal_server_error, sizeof(s_internal_server_error) - 1);
					case not_implemented:
						return boost::asio::buffer(s_not_implemented, sizeof(s_not_implemented) - 1);
					case bad_gateway:
						return boost::asio::buffer(s_bad_gateway, sizeof(s_bad_gateway) - 1);
					case service_unavailable:
						return boost::asio::buffer(s_service_unavailable, sizeof(s_service_unavailable) - 1);
					default:
						return boost::asio::buffer(s_bad_request, sizeof(s_bad_request) - 1);
					}
				}
			};
		}

		using __detail::reply;

		namespace build_error_code
		{
			inline void build(const boost::shared_ptr<hl::http::reply>& rep, const std::string& error_code, hl::http::reply::status_code_enum status_code)
			{
				hl::json::document doc;
				doc.AddMember("version", "1.0", doc.GetAllocator());
				doc.AddMember("error_code", error_code, doc.GetAllocator());

				hl::json::string s(doc);

				rep->set_content(s.data(), s.size());
				rep->set_code(status_code);
				rep->set_content_type("application/json");
			}

			inline void not_modified_304(const boost::shared_ptr<hl::http::reply>& rep)
			{
				build(rep, "not_modified", rep->not_modified);
			}

			inline void temporary_redirect_307(const boost::shared_ptr<hl::http::reply>& rep, const std::string& error_code, const std::string& new_url)
			{
				build(rep, error_code, rep->temporary_redirect);
				rep->set_header("Location", new_url);
			}

			inline void bad_request_400(const boost::shared_ptr<hl::http::reply>& rep, const std::string& error_code)
			{
				build(rep, error_code, rep->bad_request);
			}

			inline void not_found_404(const boost::shared_ptr<hl::http::reply>& rep)
			{
				build(rep, "not_found", rep->not_found);
			}

			inline void method_not_allowed_405(const boost::shared_ptr<hl::http::reply>& rep, const std::string& allow_method)
			{
				build(rep, "method_not_allowed", rep->method_not_allowed);
				rep->set_header("Allow", allow_method);
			}

			inline void payload_too_large_413(const boost::shared_ptr<hl::http::reply>& rep)
			{
				build(rep, "payload_too_large", rep->payload_too_large);
			}

			inline void uri_too_long_414(const boost::shared_ptr<hl::http::reply>& rep)
			{
				build(rep, "uri_too_long", rep->uri_too_long);
			}

			inline void internal_server_error_500(const boost::shared_ptr<hl::http::reply>& rep)
			{
				build(rep, "internal_server_error", rep->internal_server_error);
			}

			inline void service_unavailable_error_503(const boost::shared_ptr<hl::http::reply>& rep)
			{
				build(rep, "service_unavailable_error", rep->service_unavailable);
			}

			inline void unsupported_media_type_413(const boost::shared_ptr<hl::http::reply>& rep)
			{
				build(rep, "unsupported_media_type", rep->unsupported_media_type);
			}
		}
	}
}
