#pragma once

#include <multicast/server.h>
#include <multicast/impl/context.h>
#include <hl/ipchg_notify.h>
#include <boost/asio.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/typeof/typeof.hpp>
#include <iostream>
#include <map>
#include <random>
#include <sl/std/functional>
#include <sl/std/memory>
#include <sl/std/utility>
#include <string>
#include <vector>

namespace multicast_server {

	namespace __detail {

		bool listen_status{ false };

		struct request {
			std::string body;
			boost::asio::ip::udp::endpoint end_point;
			std::shared_ptr<boost::asio::ip::udp::socket> socket;
			request(std::string str, boost::asio::ip::udp::endpoint endpoint, std::shared_ptr<boost::asio::ip::udp::socket> udp) :
				body(std::move(str)), end_point(std::move(endpoint)), socket(udp) {
			}
		};

		struct reply {
			boost::asio::ip::udp::endpoint endpoint;
			std::shared_ptr<boost::asio::ip::udp::socket> udp_socket;
			std::string reply_data;

			reply(boost::asio::ip::udp::endpoint end_point,
				std::shared_ptr<boost::asio::ip::udp::socket>& socket, std::string data)
				: endpoint(std::move(end_point)),
				udp_socket(socket),
				reply_data(std::move(data)) {}
		};

		struct register_handle {
			std::map<unsigned short, register_multi_handle> _register_map;

			static register_handle& instance() {
				static register_handle h;
				return h;
			}

			bool register_service(const unsigned short& tag,
				const register_multi_handle& handle) {

				auto it = _register_map.find(tag);
				if (it != _register_map.end()) {
					std::cout << "multicast has register the service, please check."
						<< std::endl;
					return false;
				}

				_register_map.emplace(tag, handle);
				return (_register_map.size() == 1) ? true : false;
			}

			register_multi_handle get_handle_pointer(unsigned short tag)
			{
				auto it = _register_map.find(tag);
				if (it != _register_map.end()) 
					return it->second;
				
				return nullptr;
			}
		};

		inline unsigned short read_two_bytes(std::string& str) {
			if (str.size() <= 2) return 0;
			unsigned char* p = (unsigned char*)str.c_str();
			unsigned short s = (unsigned short)(*p++) << 8;
			s = s + (unsigned short)(*p);
			return s;
		}

		struct reply_handle {
			boost::asio::steady_timer _timer;
			unsigned int _timer_count{};
			bool _send_flag{};
			bool _empty_list{ true };
			std::multimap<unsigned int, std::shared_ptr<reply>> _send_list;


			static reply_handle& instance() {
				static reply_handle s_conn;
				return s_conn;
			}

			reply_handle() : _timer(get_context()) {

			}

			void start_timer() {
				_timer.expires_after(boost::asio::chrono::milliseconds(TIMER_UNIT));
				_timer.async_wait(std::bind_front(&reply_handle::time_out, this));
			}

			void time_out(const boost::system::error_code&) {
				if (_send_list.empty()) {
					_empty_list = true;
					return;
				}

				_empty_list = false;
				_timer_count++;
				if (_timer_count > MAX_TIME_COUNT) {
					_timer_count = 0;
				}

				boost::asio::post(get_context(),
					std::bind_front(&reply_handle::start_timer, this));

				auto iter = _send_list.find(_timer_count);
				if (iter != std::end(_send_list)) {
					std::cout << "_timer_count:" << _timer_count << std::endl;

					if (_timer_count != 0) {
						auto pr = _send_list.equal_range(iter->first);
						for (auto p = pr.first; p != pr.second; p++) {
							auto element = p->second;
							_send_list.emplace(std::make_pair(0, element));
						}
						
						_send_list.erase(iter->first);
					}

					if (!_send_flag)
						boost::asio::post(get_context(),
							std::bind_front(&reply_handle::do_send, this));
				}
			}

			void do_send() {
				if (_send_list.empty()) {
					_send_flag = false;
					std::cout << "do_send _send_flag:" << _send_flag << std::endl;
					return;
				}

				std::cout << "do_send:" << std::endl;

				auto iter = _send_list.find(0);
				if (iter == std::end(_send_list)) {
					_send_flag = false;
					return;
				}

				auto pr = _send_list.equal_range(iter->first);
				auto p = pr.first;
				if (p == pr.second) {
					_send_flag = false;
					return;
				}

				_send_flag = true;
				auto send_reply = p->second;
				_send_list.erase(p);
				auto buffer = boost::asio::buffer(send_reply->reply_data);
				auto multi_func = std::move(
					[this, send_reply](
						const boost::system::error_code& e, std::size_t) mutable {
					// std::cout << "multi cast reply finished.e:" << e.message()
					// 	<< std::endl;
					auto buffer1 =
						boost::asio::buffer(send_reply->reply_data);

					auto uni_fun = [this, send_reply](
						const boost::system::error_code& e,
						std::size_t) mutable {
						// std::cout << "unique cast reply finished.e:" << e.message()
						// 	<< std::endl;
						boost::asio::post(get_context(),
							std::bind_front(&reply_handle::do_send, this));
					};

					std::cout << "unique cast reply:" << std::endl;
					send_reply->udp_socket->async_send_to(buffer1, send_reply->endpoint, std::move(uni_fun));
				});
				if (send_reply->endpoint.address().is_v4())
				{
					boost::asio::ip::udp::endpoint multi_endpoint(
						boost::asio::ip::make_address_v4(MULTICAST_ADDR), send_reply->endpoint.port());
					std::cout << "multi cast reply:" << std::endl;
					send_reply->udp_socket->async_send_to(buffer, multi_endpoint, std::move(multi_func));
				}
				else
				{
					boost::asio::ip::udp::endpoint multi_endpoint(
						boost::asio::ip::make_address_v6(MULTICAST_ADDR_ipv6), send_reply->endpoint.port());
					std::cout << "multi cast reply:" << std::endl;
					send_reply->udp_socket->async_send_to(buffer, multi_endpoint, std::move(multi_func));
				}

			}

			void add_to_reply(const std::shared_ptr<request>& req, std::string& reply_str,
				unsigned int delay) {
				THREAD_ENSURE(&reply_handle::add_to_reply, this, req, reply_str, delay);
				struct timespec t;
				clock_gettime(CLOCK_MONOTONIC, &t);

				unsigned int cal_delay = ((delay > 1000) ? 1000 : delay) / TIMER_UNIT;
				if (cal_delay != 0)
					cal_delay = static_cast<unsigned int>(t.tv_nsec) % cal_delay;
				cal_delay = cal_delay + 1 + _timer_count;
				cal_delay =
					(cal_delay > MAX_TIME_COUNT) ? (cal_delay - MAX_TIME_COUNT) : cal_delay;

				std::string str = req->body.substr(0, 2);
				str.append(reply_str);

				std::shared_ptr<reply> rep =
					std::make_shared<reply>(req->end_point, req->socket, str);
				_send_list.emplace(cal_delay, rep);
				if (_empty_list) {
					_empty_list = false;
					start_timer();
				}
			}
			
			void handle_reply(const std::shared_ptr<request>& req, std::string& net_card) {
				THREAD_ENSURE(&reply_handle::handle_reply, this, req, net_card);

				unsigned short tag = read_two_bytes(req->body);
				auto p = register_handle::instance().get_handle_pointer(tag);
				if (p)
				{
					p(req->body.substr(2),
						std::bind_front(&reply_handle::add_to_reply, this, req), net_card);
				}
					
			}
			
		};

		struct socket {
			static socket& instance()
			{
				static socket s;
				return s;
			}
			
		private:
			boost::shared_ptr<void> _register_id;
			struct server : std::enable_shared_from_this<server> {
				std::shared_ptr<boost::asio::ip::udp::socket> _udp_socket;
				boost::asio::ip::udp::endpoint _sender_endpoint;
				boost::asio::steady_timer _timer;
				std::string _received_data;
				std::string _ip;
				std::string _net_card;
				unsigned short _port{};
				int _count{};
				bool _dead{};

				server(const std::string& ip, const std::string& net_card)
					: _timer(get_context()), _ip(ip), _net_card(net_card), _port(MULTICAST_LISTEN_PORT) {
					_received_data.resize(4096);
				}

				~server() {}

				void stop() {
					THREAD_ENSURE(&server::stop, shared_from_this());

					_dead = true;
					_timer.cancel();
					if (_udp_socket)
					{
						_udp_socket.reset();
					}
				}

				void start() {
					THREAD_ENSURE(&server::start, shared_from_this());

					go();
				}

				void go() {
					if (_dead) {
						return;
					}

					if (_ip == "127.0.0.1" || _ip == "::1") {
						return;
					}

					//std::string::size_type n = _ip.find(":");
					//if (n != std::string::npos) { return; }

					bool failed{ true };
					bool is_ipv4_listen{ false };
					boost::system::error_code ec;

					std::string::size_type idx;
					idx = _ip.find(":");

					if (idx == std::string::npos)
					{
						do {
							boost::asio::ip::udp::endpoint listen_endpoint(
								boost::asio::ip::address::from_string(MULTICAST_ADDR), MULTICAST_LISTEN_PORT);
							_udp_socket = std::shared_ptr<boost::asio::ip::udp::socket>(
								new boost::asio::ip::udp::socket(get_context()),
								[](boost::asio::ip::udp::socket* p) {
								p->close();
								delete p;
							});
							_udp_socket->open(listen_endpoint.protocol(), ec);
							if (ec) { break; }

							if ((::setsockopt(_udp_socket->native_handle(), SOL_SOCKET, SO_BINDTODEVICE,
								_net_card.c_str(), _net_card.size() + 1) == -1))
							{
								printf("\033[1;31;47m %s func: %s ---- line: %d --- SO_BINDTODEVICE failed ---_debug_\033[0m\n",
									__FILE__, __func__, __LINE__);
							}
							_udp_socket->set_option(
								boost::asio::ip::udp::socket::reuse_address(true), ec);
							if (ec) { break; }
							
							boost::asio::socket_base::do_not_route option(true);
							_udp_socket->set_option(option, ec);
							if (ec) { break; }

							_udp_socket->bind(listen_endpoint, ec);
							if (ec) { break; }

							_udp_socket->set_option(
								boost::asio::ip::multicast::join_group(boost::asio::ip::make_address_v4(MULTICAST_ADDR),
									boost::asio::ip::make_address_v4(_ip)),
								ec);
							if (ec) { break; }

							_udp_socket->set_option(boost::asio::ip::multicast::outbound_interface(boost::asio::ip::make_address_v4(_ip)), ec);
							if (ec) { break; }
							
							failed = false;
						} while (0);
						is_ipv4_listen = true;
					}
					else
					{
						do {
							boost::asio::ip::udp::endpoint listen_endpoint(
								boost::asio::ip::address::from_string(MULTICAST_ADDR_ipv6), MULTICAST_LISTEN_PORT);

							_udp_socket = std::shared_ptr<boost::asio::ip::udp::socket>(
								new boost::asio::ip::udp::socket(get_context()),
								[](boost::asio::ip::udp::socket* p) {
								p->close();
								delete p;
							});
							_udp_socket->open(listen_endpoint.protocol(), ec);
							if (ec) { break; }


							if ((::setsockopt(_udp_socket->native_handle(), SOL_SOCKET, SO_BINDTODEVICE,
								_net_card.c_str(), _net_card.size() + 1) == -1))
							{
								printf("\033[1;31;47m %s func: %s ---- line: %d --- SO_BINDTODEVICE failed ---_debug_\033[0m\n",
									__FILE__, __func__, __LINE__);
							}

							_udp_socket->set_option(
								boost::asio::ip::udp::socket::reuse_address(true), ec);
							if (ec) { break; }

							boost::asio::socket_base::do_not_route option(true);
							_udp_socket->set_option(option, ec);
							if (ec) { break; }
							
							_udp_socket->bind(listen_endpoint, ec);
							if (ec) { break; }

							_udp_socket->set_option(
								boost::asio::ip::multicast::join_group(boost::asio::ip::make_address_v6(MULTICAST_ADDR_ipv6),
									boost::asio::ip::make_address_v6(_ip).scope_id()),
								ec);
							if (ec) { break; }

							failed = false;
						} while (0);
					}
					std::cout << "multicast join ip:" << _ip << std::endl;

					if (failed) {
						// std::cout << ec.message() << std::endl;
						_count++;
						if (_count > 3)
						{
							socket::instance().restart();
							return;
						}

						_timer.expires_after(boost::asio::chrono::seconds(5));
						_timer.async_wait(HL_STRAND_BIND(&server::go, shared_from_this()));
						return;
					}
					if(is_ipv4_listen)
						listen_status = true;

					receive();
				}

				void receive() {
					if (_dead)
						return;
					_udp_socket->async_receive_from(
						boost::asio::buffer(_received_data), _sender_endpoint,
						std::bind_front(&server::do_receive, shared_from_this()));
				}

				void do_receive(const boost::system::error_code& ec, std::size_t length) {
					if (_dead)
						return;
					boost::asio::post(get_context(),
						std::bind_front(&server::receive, shared_from_this()));

					if (ec || length <= 2) {
						std::cout << "ec || length <= 0" << std::endl;
						return;
					}
					std::string data = _received_data;
					data.resize(length);
					std::shared_ptr<request> req = std::make_shared<request>(
						data, _sender_endpoint, _udp_socket);

					reply_handle::instance().handle_reply(req, _net_card);
				}
			};

			typedef std::shared_ptr<server> server_ptr;

			struct servers {
				std::pair<std::string, server_ptr> servers_ipv4;
				std::pair<std::string, server_ptr> servers_ipv6;
				std::pair<std::string, server_ptr> servers_ipv6_link;
			};

			std::map<std::string, servers> _servers;

			void start_server(const std::map<std::string, hl::extern_ips>& ips) {
				THREAD_ENSURE(&socket::start_server, this, ips);

				for (auto& n : ips) {
					if (_servers.find(n.first) == _servers.end()) {
						_servers[n.first] = servers();
					}

					auto& if_server = _servers[n.first];

					if (n.second.ipv4 != if_server.servers_ipv4.first) {
						if (if_server.servers_ipv4.second)
							if_server.servers_ipv4.second->stop();

						if (n.second.ipv4.size()) {
							if_server.servers_ipv4 = std::make_pair(
								n.second.ipv4, std::make_shared<server>(n.second.ipv4, n.first));
							if_server.servers_ipv4.second->start();
						}
					}

					if_server.servers_ipv4.first = n.second.ipv4;

					if (n.second.ipv6 != if_server.servers_ipv6.first) {
						if (if_server.servers_ipv6.second)
							if_server.servers_ipv6.second->stop();

						if (n.second.ipv6.size()) {
							if_server.servers_ipv6 = std::make_pair(
								n.second.ipv6,
								std::make_shared<server>(n.second.ipv6 + "%" + n.first, n.first));
							if_server.servers_ipv6.second->start();
						}
					}

					if_server.servers_ipv6.first = n.second.ipv6;

					if (n.second.ipv6_link != if_server.servers_ipv6_link.first) {
						if (if_server.servers_ipv6_link.second)
							if_server.servers_ipv6_link.second->stop();

						if (n.second.ipv6_link.size()) {
							if_server.servers_ipv6_link = std::make_pair(
								n.second.ipv6_link,
								std::make_shared<server>(n.second.ipv6_link + "%" + n.first, n.first));
							if_server.servers_ipv6_link.second->start();
						}
					}

					if_server.servers_ipv6_link.first = n.second.ipv6_link;
				}

				std::vector<std::string> delete_interface;

				for (auto& o : _servers)
					if (ips.find(o.first) == ips.end())
						delete_interface.emplace_back(o.first);

				for (auto& d : delete_interface) {
					auto s = _servers[d];
					if (s.servers_ipv4.second) s.servers_ipv4.second->stop();

					if (s.servers_ipv6.second) s.servers_ipv6.second->stop();

					if (s.servers_ipv6_link.second) s.servers_ipv6_link.second->stop();

					_servers.erase(d);
				}
			}

		public:
			socket(){}
			void start() {
				THREAD_ENSURE(&socket::start, this);

				_register_id = hl::ipchg_notify::register_server(
					HL_STRAND_BIND(&socket::start_server, this, std::placeholders::_1));
			}

			void restart() {
				hl::ipchg_notify::unregister_server(_register_id);
				start();
			}
		};

		inline void start_register_service(const unsigned short& tag,
			const register_multi_handle& handle)
		{
			THREAD_ENSURE(&start_register_service, tag, handle);

			if (register_handle::instance().register_service(tag, handle))
				socket::instance().start();
		}
	}  // namespace __detail

	void register_service(const unsigned short& tag,
		const register_multi_handle& handle) {
		__detail::start_register_service(tag, handle);
	}

	bool server_status()
	{
		if (__detail::listen_status)
			return true;
		else
			return false;
	}
}  // namespace multicast_server

