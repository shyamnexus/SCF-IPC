#pragma once

#include <boost/typeof/typeof.hpp>

#include <cassert>
#include <string>
#include <set>
#include <map>
#include <hl/mutex.h>
#include <vector>
#include <hl/singleton.h>
#include <hl/uuid_generator.h>
#include <iostream>
namespace hl
{
	namespace http
	{
		namespace server
		{
			typedef boost::shared_ptr<std::vector<char> > message_type;
			namespace __detail
			{
				class connection;
				typedef hl::strand::callback<void(bool, const boost::shared_ptr<connection>&, const message_type&)> request_handler_type;
				typedef hl::strand::callback<void(bool, const boost::shared_ptr<connection>&, const message_type&)> data_callback_type;
				typedef hl::strand::callback<void(bool, const boost::shared_ptr<connection>&, const message_type&)> write_callback_type;
				typedef hl::strand::callback<void(const boost::shared_ptr<connection>&)> close_notify_type;

				struct route
				{
					std::string prefix;
					request_handler_type handler;
					bool is_internal;
					int max_body_size;
					std::vector<std::string> server_name;

					route(const std::string prefix, const request_handler_type& handler, bool is_internal, int max_body_size, const std::vector<std::string>& server_nmae)
						: prefix(prefix), handler(handler), is_internal(is_internal), max_body_size(max_body_size), server_name(server_nmae){}

					route() {}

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

				inline hl::mutex& location_mutex()
				{
					static hl::mutex s_location_mutex;
					return s_location_mutex;
				}

				inline std::set<route>& s_routes()
				{
					static std::set<route> s_route;
					return s_route;
				}

				inline std::set<std::string>& whitelist()
				{
					static std::set<std::string> white_l;
					return white_l;
				}

				inline std::map<std::string, route>& s_exact_routes()
				{
					static std::map<std::string, route> s_exact_route;
					return s_exact_route;
				}

				inline bool process_request(const std::string& path, route& r, bool is_internal)
				{
					hl::mutex::scoped_lock lock(location_mutex());

					{
						BOOST_AUTO(route_ref, s_exact_routes());
						BOOST_AUTO(it, route_ref.find(path));
						if (it != route_ref.end())
						{
							if ((!it->second.is_internal || is_internal))
							{
								r = it->second;
								return true;
							}

							return false;
						}
					}

					{
						BOOST_AUTO(route_ref, s_routes());
						BOOST_AUTO(it, route_ref.begin());
						while (it != route_ref.end())
						{
							if (path.find(it->prefix) == 0 && (!it->is_internal || is_internal))
							{
								r = *it;
								return true;
							}

							++it;
						}
					}

					return false;
				}

				inline void register_request_handler(const std::string prefix, const request_handler_type& handler, bool is_internal, int max_body_size, bool is_exact = true, bool is_auth = false, const std::vector<std::string>& server_name = { "normal" })
				{
					hl::mutex::scoped_lock lock(location_mutex());
					if(!is_auth)
					{
						auto it = whitelist().find(prefix);
						if(it == whitelist().end())
						{
							std::cout<<"["<<__FUNCTION__<<":"<<__LINE__<<"]"<<"<"<<prefix<<">"<<std::endl;
							exit(0);
						}
					}
					
					if (is_exact)
						s_exact_routes().insert(std::pair<std::string, route>(prefix, route(prefix, handler, is_internal, max_body_size, server_name)));
					else
						s_routes().insert(route(prefix, handler, is_internal, max_body_size, server_name));
				}
			}
		}
	}
}
