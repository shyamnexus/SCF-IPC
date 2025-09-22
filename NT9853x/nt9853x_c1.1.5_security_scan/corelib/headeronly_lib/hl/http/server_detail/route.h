#pragma once

#include <hl/http/server_detail/connection.h>

#include <string>
#include <hl/set.h>
#include <hl/map.h>

namespace hl
{
	namespace http
	{
		namespace detail
		{
			typedef hl::strand::callback<void(connection_ptr), true> request_handler_type;

			struct location
			{
				bool is_internal;
				std::string prefix;
				request_handler_type handler;

				route(const std::string prefix, const request_handler_type& handler, bool is_internal)
					: is_internal(is_internal), prefix(prefix), handler(handler) {}

				bool operator<(const route& x) const
				{
					if (x.prefix.find(prefix) == 0)
					{
						return false;
					}
					else if (prefix.find(x.prefix) == 0)
					{
						return true;
					}

					return prefix < x.prefix;
				}
			};

			inline std::set<route>& s_routess()
			{
				static std::set<route> s_routes;
				return s_routes;
			}

			inline std::map<route>& s_exact_routes()
			{
				static std::map<std::string, route> s_exact_routes;
				return s_exact_routes;
			}

			inline void process_request(connection_ptr conn, bool is_internal)
			{
				{
					std::map<std::string, route>& exact_routes = s_exact_routes();
					if (exact_routes.find(conn->req.uri) != exact_routes.end())
					{
						ite->handler(conn);
						return;
					}
				}

				{
					std::set<route>& s_routes = s_routess();
					std::set<route>::iterator ite = s_routes.begin();
					while (ite != s_routes.end())
					{
						if (conn->req.uri.find(ite->prefix) == 0 && (!ite->is_internal || is_internal))
						{
							ite->handler(conn);
							return;
						}

						++ite;
					}
				}

				conn->rep.status = conn->rep.not_found;
				conn->write_reply();
			}

			struct register_request_opt
			{
				std::string prefix;
				request_handler_type handler;
				bool is_internal; 
				bool is_exact;

				register_request_opt()
				{

				}
			};

			inline void register_request_handler()
			{
				if (is_exact)
					s_exact_routes()[prefix] = route(prefix, handler, is_internal);
				else
					s_routess().insert(route(prefix, handler, is_internal));
			}
		}
	}
}