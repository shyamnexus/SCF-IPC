#pragma once

#include <boost/container/map.hpp>
#include <boost/container/vector.hpp>
#include <boost/asio/steady_timer.hpp>

#include <hl/strand.h>
#include <hl/socket.h>
#include <hl/acceptor.h>
#include <hl/http/server_detail/https_port.h>

#ifndef BOOST_PP_LOCAL_LIMITS
#define BOOST_PP_LOCAL_LIMITS (0, 19)
#define BOOST_PP_LOCAL_MACRO(n) \
    HL_PP_ENUM_TEMPLATE(n, typename Arg) \
    inline void __PA_DBG_I(const std::string& module, int line,  BOOST_PP_IF(n, const std::string &f, const std::string &f = "")  BOOST_PP_COMMA_IF(n) BOOST_PP_ENUM_BINARY_PARAMS(n, Arg, const& arg)) \
        { \
			std::cout << (boost::format("<%1%> [%2%] : ") % module % line).str() + (boost::format(f) HL_PP_ENUM_PARAMS(n, % arg)).str() + "\n"; \
        }

#include BOOST_PP_LOCAL_ITERATE()

#endif

#define PA_DBG(...)  __PA_DBG_I("HL::PROTOCOL_ADAPTER", __LINE__, ##__VA_ARGS__)

namespace hl
{
	namespace protocol_adapter
	{
		class impl : public hl::strand::cpu
		{
			struct index
			{
				unsigned short port;
				hl::acceptor::ptr acceptor_ptr;

				bool operator<(const index& x) const
				{
					return port < x.port;
				}

				index(unsigned port) : port(port) {}
				index(unsigned port, const hl::acceptor::ptr& acceptor_ptr) : port(port), acceptor_ptr(acceptor_ptr) {}
			};

			struct value
			{
				std::string character_match;
				acceptor::acceptor_callback_type cb;

				bool operator<(const value& v) const
				{
					if (character_match.size() > v.character_match.size())
						return true;

					if (character_match.size() < v.character_match.size())
						return false;

					return character_match < v.character_match;
				}

				value(const std::string& character_match, const acceptor::acceptor_callback_type& cb) : character_match(character_match), cb(cb) {}
				value(const std::string& character_match) : character_match(character_match) {}
			};

			std::map<index, std::set<value>> _acceptor_ptr_map;
			unsigned int _max_length_character;

			void on_peek(const boost::system::error_code& ec, size_t recv_len, const socket::ptr& socket_ptr, const boost::shared_ptr<std::vector<char> >& buf)
			{
				if (ec)
				{
					socket_ptr->close();
					return;
				}

				auto it = _acceptor_ptr_map.find(index(socket_ptr->local_port()));
				if (it == _acceptor_ptr_map.end())
				{
					socket_ptr->close();
					return;
				}

				for (auto &it2 : it->second)
				{
					auto character_match = it2.character_match;
					if (character_match.size() <= recv_len && memcmp((void*)(character_match.c_str()), buf->data(), character_match.size()) == 0)
					{
						if (it2.cb)
						{
							it2.cb(socket_ptr);
							return;
						}
					}
				}

				socket_ptr->close();
			}

			void on_acceptor(const socket::ptr& socket_ptr)
			{
				if (!socket_ptr->get_base_info())
				{
					socket_ptr->close();
					return;
				}

				boost::shared_ptr<std::vector<char> > buf = boost::make_shared<std::vector<char> >();
				buf->resize(_max_length_character);

				socket_ptr->async_peek_receive(boost::asio::buffer(buf->data(), buf->size()), HL_STRAND_BIND(&impl::on_peek, this, std::placeholders::_1, std::placeholders::_2, socket_ptr, buf));
			}

		public:
			impl() : _max_length_character(0)
			{

			}

			void register_handle(const std::string& character_match, const acceptor::acceptor_callback_type& acceptor_callback, unsigned short port)
			{
				HL_STRAND_ENSURE(&impl::register_handle, this, character_match, acceptor_callback, port);

				PA_DBG("register port %1%, character_match %2%\n", port, character_match);

				auto it = _acceptor_ptr_map.find(index(port));
				if (it == _acceptor_ptr_map.end())
				{
					auto acceptor_ptr = hl::acceptor::create(port, false, HL_STRAND_BIND(&impl::on_acceptor, this, std::placeholders::_1));
					acceptor_ptr->start();
					_acceptor_ptr_map[index(port, acceptor_ptr)].emplace(value(character_match, acceptor_callback));
				}
				else
				{
					if (it->second.find(value(character_match)) != it->second.end())
					{
						PA_DBG("same character_match");
						return;
					}

					it->second.emplace(value(character_match, acceptor_callback));
				}

				if (character_match.size() > _max_length_character)
					_max_length_character = character_match.size();

				PA_DBG("register port %1%, character_match %2% success\n", port, character_match);
			}

			void unregister_handle(const std::string& character_match, unsigned short port)
			{
				HL_STRAND_ENSURE(&impl::unregister_handle, this, character_match, port);

				PA_DBG("unregister port %1%, character_match %2%\n", port, character_match);

				auto it = _acceptor_ptr_map.find(index(port));
				if (it == _acceptor_ptr_map.end())
					return;

				auto it2 = it->second.find(character_match);
				if (it2 != it->second.end())
				{
					it->second.erase(it2);
					PA_DBG("unregister port %1%, character_match %2% success\n", port, character_match);

					if (it->second.empty())
					{
						it->first.acceptor_ptr->stop();
						_acceptor_ptr_map.erase(it);
					}
				}
			}
		};

		inline impl& instance()
		{
			static impl s_impl;
			return s_impl;
		}
	}
}
