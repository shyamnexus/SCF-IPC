#pragma once

#include <boost/asio/ip/multicast.hpp>
#include <boost/lexical_cast.hpp>
#include "core/tools.h"
#include <onvif/discovery/server.h>

// #define DBG
namespace onvif
{
	namespace discovery
	{
			struct match_info
			{
				match_param_comm params;
				std::string endpoint;
				std::string relates_to;
				std::string types;
				std::string instance_id;
				int message_num;

				match_info(const match_param_comm& param) : params(param), endpoint(std::string("urn:uuid:") + hl::uuid_generator::gen()),
					instance_id(boost::lexical_cast<std::string>(time(NULL))), message_num(1)
				{}
			};
			void server::set_metadata_version()
			{
				_metadata_version++;
			}
			std::string server::metadata_version()
			{
				return boost::lexical_cast<std::string>(_metadata_version);
			}

			using set_mtdv_cb_type = std::function<void()>;
			using get_mtdv_cb_type = std::function<std::string()>;
			using close_cb_type = std::function<void()>;

			class server::impl : public boost::asio::coroutine, public std::enable_shared_from_this<impl>, public hl::strand::cpu
			{
				bool _dead;
				match_info _match_info;
				std::string _send_buff;
				std::vector<char> _recv_buff;

				boost::asio::ip::udp::endpoint _endpoint_multicast;
				boost::asio::ip::udp::endpoint _endpoint_client;
				boost::asio::ip::udp::socket _socket_multicast;
				boost::asio::ip::udp::socket _socket_unicast;
				bool _over_ipv6;

				set_mtdv_cb_type _cb_set_metadata_version;
				get_mtdv_cb_type _cb_metadata_version;
				close_cb_type _cb_close;

				struct jude_segment
				{
					int local[4]{};
					int mask[4]{};

					jude_segment(const std::string& local_str, const std::string& mask_str)
					{
						sscanf(local_str.c_str(), "%d.%d.%d.%d", &local[0], &local[1], &local[2], &local[3]);
						sscanf(mask_str.c_str(), "%d.%d.%d.%d", &mask[0], &mask[1], &mask[2], &mask[3]);
					}

					bool check(const std::string& ip_str)
					{
						int ip[4] = { 0 };
						sscanf(ip_str.c_str(), "%d.%d.%d.%d", &ip[0], &ip[1], &ip[2], &ip[3]);

						for (int i = 0; i < 4; i++)
						{
							if ((ip[i] & mask[i]) != (local[i] & mask[i]))
								return false;
						}
						return true;
					}
				}_jude_segment;

				void socket_bind()
				{
					boost::system::error_code ec;
					boost::asio::ip::address address = boost::asio::ip::address::from_string(_match_info.params.ip, ec);
					if (ec)
					{
						DISCOVERY_SERVER_DBG("make address err:%1%(%2%), _match_info.params: %3%", ec.value(), ec.message(), _match_info.params.ip);
						return;
					}
#ifdef _WIN32					
					boost::asio::ip::udp::endpoint listen_endpoint(address, 3702);	
#else
					boost::asio::ip::address listen_address;
					if (_over_ipv6)
						listen_address = boost::asio::ip::address::from_string(WS_DISCOVERY_MULTICAST_ADDRESS_V6);
					else
						listen_address = boost::asio::ip::address::from_string(WS_DISCOVERY_MULTICAST_ADDRESS_V4);
					boost::asio::ip::udp::endpoint listen_endpoint(listen_address, 3702);
#endif
					_socket_multicast.set_option(boost::asio::ip::udp::socket::reuse_address(true));
					_socket_multicast.bind(listen_endpoint, ec);
					if (ec)
					{
						DISCOVERY_SERVER_DBG("bind multicast address error:%1%(%2%)", ec.value(), ec.message());
						return;
					}

					boost::asio::ip::udp::endpoint listen_endpoint_unicast(address, 3702);
					_socket_unicast.set_option(boost::asio::ip::udp::socket::reuse_address(true));
					_socket_unicast.bind(listen_endpoint_unicast, ec);
					if (ec)
					{
						DISCOVERY_SERVER_DBG("bind local ip error:%1%(%2%)", ec.value(), ec.message());
						return;
					}
				}

				enum e_group_op
				{
					JOIN,
					LEAVE
				};

				void set_multicast_group(e_group_op op)
				{
					boost::system::error_code ec;
					boost::asio::ip::address multicast_address;
					if (_over_ipv6)
						multicast_address = boost::asio::ip::address::from_string(WS_DISCOVERY_MULTICAST_ADDRESS_V6);
					else
						multicast_address = boost::asio::ip::address::from_string(WS_DISCOVERY_MULTICAST_ADDRESS_V4);

					if (op == JOIN)
					{
						boost::asio::ip::multicast::outbound_interface intf;
						if (_over_ipv6)
							intf = boost::asio::ip::multicast::outbound_interface(boost::asio::ip::address_v6::from_string(_match_info.params.ip, ec).scope_id());
						else
							intf = boost::asio::ip::multicast::outbound_interface(boost::asio::ip::address::from_string(_match_info.params.ip, ec).to_v4());
						if (ec)
						{
							DISCOVERY_SERVER_DBG("make address error :%1%(%2%), %3%", ec.value(), ec.message(), _match_info.params.ip);
							return;
						}

						_socket_multicast.set_option(intf, ec);
						if (ec)
						{
							DISCOVERY_SERVER_DBG("set outbound error :%1%(%2%)", ec.value(), ec.message());
							//return;
						}

						_socket_multicast.set_option(boost::asio::ip::multicast::join_group(multicast_address), ec); 
						if (ec)
						{
							DISCOVERY_SERVER_DBG("join group error:%1%(%2%)", ec.value(), ec.message());
							//return;
						}

						_socket_multicast.set_option(boost::asio::ip::multicast::enable_loopback(false), ec);
						if (ec)
						{
							DISCOVERY_SERVER_DBG("disable loopback error:%1%(%2%)", ec.value(), ec.message());
							//return;
						}
					}
					else if (op == LEAVE)
					{
						_socket_multicast.set_option(boost::asio::ip::multicast::leave_group(multicast_address), ec);
						if (ec)
						{
							DISCOVERY_SERVER_DBG("leave group error:%1%(%2%)", ec.value(), ec.message());
							return;
						}
					}

				}

				void send_hello()
				{
					build_hello();
#ifdef DBG
					DISCOVERY_SERVER_DBG("[%3%] send hello %2% :\n%1%", _send_buff, _send_buff.size(), _match_info.params.ip);
#endif

					_socket_multicast.async_send_to(boost::asio::buffer(_send_buff.c_str(), _send_buff.size()),
						_endpoint_multicast, std::bind(&impl::on_send, shared_from_this(), std::placeholders::_1, std::placeholders::_2, false, false));
				}

				void build_hello()
				{
					tools::soap soap;
					soap.head().add_child("wsa:Action", "http://schemas.xmlsoap.org/ws/2005/04/discovery/Hello").add_attribute("SOAP-ENV:mustUnderstand", "1");
					soap.head().add_child("wsa:MessageID", std::string("uuid:") + hl::uuid_generator::gen());
					soap.head().add_child("wsa:To", "urn:schemas-xmlsoap-org:ws:2005:04:discovery").add_attribute("SOAP-ENV:mustUnderstand", "1");
					soap.head().add_child("wsdd:AppSequence").add_attribute("InstanceId", _match_info.instance_id)\
						.add_attribute("MessageNumber", boost::lexical_cast<std::string>(_match_info.message_num++));
					if(_match_info.params.endpoint.empty())
						soap.body().add_child("wsdd:Hello.wsa:EndpointReference.wsa:Address", _match_info.endpoint);
					else
						soap.body().add_child("wsdd:Hello.wsa:EndpointReference.wsa:Address", _match_info.params.endpoint);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:Types", _match_info.types);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:Scopes", _match_info.params.scopes);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:XAddrs", _match_info.params.xaddrs);
					soap.body().add_child("wsdd:Hello.wsdd:MetadataVersion", _cb_metadata_version ? _cb_metadata_version() : ""); // server::instance().metadata_version()
					soap.to_string(_send_buff);
				}

				void on_send(const boost::system::error_code& error, std::size_t bytes_transferred, bool need_recv, bool is_unicast)
				{
					if (_dead)
						return;

					if (error)
					{
						DISCOVERY_SERVER_DBG("send to [%2%] error:%1%", error.message(), _endpoint_client.address().to_string());
						// close();
						// return;
					}
#ifdef DBG
					else
						DISCOVERY_SERVER_DBG("send to[%1%] ok ", _endpoint_client.address().to_string());
#endif
					if (need_recv)
						go(RECV_PROBE, is_unicast);
				}

				void recv_probe(bool is_unicast)
				{
					_recv_buff.clear();
					_recv_buff.resize(1024 * 4);

#ifdef DBG
					DISCOVERY_SERVER_DBG("recving...");
#endif
					
					if (is_unicast)
						_socket_unicast.async_receive_from(boost::asio::buffer(_recv_buff.data(), _recv_buff.size()), _endpoint_client,
							std::bind(&impl::on_recv_probe, shared_from_this(), std::placeholders::_1, std::placeholders::_2, true));
					else
						_socket_multicast.async_receive_from(boost::asio::buffer(_recv_buff.data(), _recv_buff.size()), _endpoint_client,
						std::bind(&impl::on_recv_probe, shared_from_this(), std::placeholders::_1, std::placeholders::_2, false));
				}

				void on_recv_probe(const boost::system::error_code& error, std::size_t bytes_transferred, bool is_unicast)
				{
					if (_dead)
						return;

					if (error)
					{
						DISCOVERY_SERVER_DBG("recv error:%1%--%2%", error.value(), error.message());
						close();
						return;
					}

#ifdef DBG
					DISCOVERY_SERVER_DBG("[%5%] addr:%1%:%2%, size:%4% recv:\n%3%", 
						_endpoint_client.address().to_string(), _endpoint_client.port(), 
						(char*)_recv_buff.data(), bytes_transferred, _match_info.params.ip);
#endif

					bool flag = _jude_segment.check(_endpoint_client.address().to_string());
					if (!flag)
					{
						DISCOVERY_SERVER_DBG("[%1%] %2% jude_segment check false", _match_info.params.ip, _endpoint_client.address().to_string());
						//return;
					}

					if (flag && parse_probe(bytes_transferred))
					{
						go(SEND_MATCH, is_unicast);
					}
					else
					{
						go(RECV_PROBE, is_unicast);		
					}
				}

				bool  parse_probe(std::size_t bytes_transferred)
				{
					tools::soap s((char*)_recv_buff.data(), bytes_transferred);
					if (!s)
					{
						DISCOVERY_SERVER_DBG("no data");
						return false;
					}

					if (s.head().get_child_string("wsa:Action") != "http://schemas.xmlsoap.org/ws/2005/04/discovery/Probe")
					{
					#ifdef DBG
						DISCOVERY_SERVER_DBG("[%1%]invalid probe request", _match_info.params.ip);
					#endif
						return false;
					}

					std::string tmp = s.body().get_child_string("wsdd:Probe.wsdd:Types");
					if (tmp.empty())
						tmp = s.body().get_child_string("SOAP-ENV:Probe.SOAP-ENV:Types");	
					
					if (!tmp.empty())
					{
						bool nvt = tmp.find("NetworkVideoTransmitter") == std::string::npos ? false : true;
						bool nvd = tmp.find("NetworkVideoDisplay") == std::string::npos ? false : true;
						bool d = tmp.find("Device") == std::string::npos ? false : true;
						
						_match_info.types.clear();
						if (nvt)
							_match_info.types += "dn:NetworkVideoTransmitter";
						if (nvd)
							_match_info.types += " dn:NetworkVideoDisplay";
						if (d)
							_match_info.types += " tds:Device";

						if (_match_info.types.empty())
						{
							DISCOVERY_SERVER_DBG("match wsdd:Types failed:%1%(by %2%)", tmp, _endpoint_client.address().to_string());
							return false;
						}
					}
					else
						_match_info.types = "dn:NetworkVideoTransmitter dn:NetworkVideoDisplay tds:Device";

					tmp = s.head().get_child_string("wsa:MessageID");
					if (tmp.empty())
					{
						DISCOVERY_SERVER_DBG("field wsa:MessageID is empty");
						return false;
					}
					_match_info.relates_to = tmp;

					return true;
				}

				void send_probe_match(bool is_unicast)
				{
					build_probe_match();
#ifdef DBG
					DISCOVERY_SERVER_DBG("[%4%]send probe match to%3% :\n%1%, _unicast_flag:%2%", 
						_send_buff, is_unicast, _endpoint_client.address().to_string(),
						is_unicast ? _socket_unicast.local_endpoint().address().to_string() : _socket_multicast.local_endpoint().address().to_string());
#endif
					if (is_unicast)
						_socket_unicast.async_send_to(boost::asio::buffer(_send_buff.c_str(), _send_buff.size()),
						_endpoint_client, std::bind(&impl::on_send, shared_from_this(), std::placeholders::_1, std::placeholders::_2, true, true));
					else
						_socket_multicast.async_send_to(boost::asio::buffer(_send_buff.c_str(), _send_buff.size()),
							_endpoint_client, std::bind(&impl::on_send, shared_from_this(), std::placeholders::_1, std::placeholders::_2, true, false));
				}

				void build_probe_match()
				{
					tools::soap soap;
					soap.head().add_child("wsa:Action", "http://schemas.xmlsoap.org/ws/2005/04/discovery/ProbeMatches").add_attribute("SOAP-ENV:mustUnderstand", "1");
					soap.head().add_child("wsa:MessageID", std::string("uuid:") + hl::uuid_generator::gen());
					soap.head().add_child("wsa:RelatesTo", _match_info.relates_to);
					soap.head().add_child("wsa:To", "http://schemas.xmlsoap.org/ws/2004/08/addressing/role/anonymous").add_attribute("SOAP-ENV:mustUnderstand", "1");
					soap.head().add_child("wsdd:AppSequence").add_attribute("InstanceId", _match_info.instance_id)\
						.add_attribute("MessageNumber", boost::lexical_cast<std::string>(_match_info.message_num++));
					if (_match_info.params.endpoint.empty())
						soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsa:EndpointReference.wsa:Address", _match_info.endpoint);
					else
						soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsa:EndpointReference.wsa:Address", _match_info.params.endpoint);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:Types", _match_info.types);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:Scopes", _match_info.params.scopes);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:XAddrs", _match_info.params.xaddrs);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:MetadataVersion", _cb_metadata_version ? _cb_metadata_version() : ""); // server::instance().metadata_version());
					soap.to_string(_send_buff);
				}

				void send_bye()
				{
					build_bye();
#ifdef DBG
					DISCOVERY_SERVER_DBG("[%2%]bye :\n%1%", _send_buff, _match_info.params.ip);
#endif
					_socket_multicast.async_send_to(boost::asio::buffer(_send_buff.c_str(), _send_buff.size()),
						_endpoint_multicast, std::bind(&impl::on_send, shared_from_this(), std::placeholders::_1, std::placeholders::_2, false, false));
				}

				void build_bye()
				{
					tools::soap soap;
					soap.head().add_child("wsa:Action", "http://schemas.xmlsoap.org/ws/2005/04/discovery/Bye").add_attribute("SOAP-ENV:mustUnderstand", "1");
					soap.head().add_child("wsa:MessageID", std::string("uuid:") + hl::uuid_generator::gen());
					soap.head().add_child("wsa:To", "urn:schemas-xmlsoap-org:ws:2005:04:discovery").add_attribute("SOAP-ENV:mustUnderstand", "1");
					if (_match_info.params.endpoint.empty())
						soap.body().add_child("wsdd:Bye.wsa:EndpointReference.wsa:Address", _match_info.endpoint);
					else
						soap.body().add_child("wsdd:Bye.wsa:EndpointReference.wsa:Address", _match_info.params.endpoint);
					soap.to_string(_send_buff);
				}

#include <boost/asio/yield.hpp>

				enum operate_type
				{
					SEND_HELLO,
					RECV_PROBE,
					SEND_MATCH,
					SEND_BYE,
				};

				void go(operate_type ot, bool is_unicast = false)
				{
					if (_dead)
						return;

					reenter(this)
					{
						socket_bind();
						set_multicast_group(JOIN);

						for (;;)
						{
							if (ot == RECV_PROBE)
								yield recv_probe(is_unicast);
							else if (ot == SEND_MATCH)
								yield send_probe_match(is_unicast);
							else if (ot == SEND_HELLO)
								yield send_hello();
							else if (ot == SEND_BYE)
								yield send_bye();
							else
								yield DISCOVERY_SERVER_DBG("error operate type");
						}
					}
				}
#include <boost/asio/unyield.hpp>

				void close(bool internal = true)
				{
					if (_dead)
						return;

					_dead = true;
					_socket_multicast.close();
					_socket_unicast.close();
					if (internal && _cb_close)
						_cb_close();
				}

				
			public:
				impl(const match_param_comm& param, bool over_ipv6, 
					const set_mtdv_cb_type& cb_set, const get_mtdv_cb_type& cb_get,
					const close_cb_type& cb_close)
					: _dead(false), _match_info(param),
					_endpoint_multicast(boost::asio::ip::make_address(
						over_ipv6 ? std::string(WS_DISCOVERY_MULTICAST_ADDRESS_V6)
						: std::string(WS_DISCOVERY_MULTICAST_ADDRESS_V4)),
						int(WS_DISCOVERY_MULTICAST_PORT)), 
					_socket_multicast(get_strand(), _endpoint_multicast.protocol()), 
					_socket_unicast(get_strand(), _endpoint_multicast.protocol()),
					_over_ipv6(over_ipv6), _cb_set_metadata_version(cb_set), 
					_cb_metadata_version(cb_get), _cb_close(cb_close),
					_jude_segment(param.ip, param.mask)
				{
					DISCOVERY_SERVER_DBG("[%1%] start", param.ip); 					
				}

#ifdef DBG
				~impl()
				{
					DISCOVERY_SERVER_DBG("[%1%] close", _match_info.params.ip);
				}
#endif

				void start()
				{
					go(RECV_PROBE);
					//go(RECV_PROBE, true);
				}

				void hello(const match_param_comm& param)
				{
					if (_match_info.params != param)
					{
						_match_info.params = param;
						if (_cb_set_metadata_version)
							_cb_set_metadata_version();
						// server::instance().set_metadata_version();
					}

					go(SEND_HELLO);
				}

				void bye()
				{
					go(SEND_BYE);
				}

				void stop()
				{
					DISCOVERY_SERVER_DBG("[%1%] stop", _match_info.params.ip);
					set_multicast_group(LEAVE);
					close(false);
				}
			};

			server::server() : _metadata_version(1), _timer(get_strand()) {}

			void server::on_close(bool is_v6)
			{
				DISCOVERY_SERVER_DBG("[%1%] internal close, retry after 2s", is_v6?_match_param.v6.ip: _match_param.v4.ip);

				_timer.expires_after(std::chrono::seconds(2));
				_timer.async_wait(std::bind(&server::on_timer, shared_from_this(), is_v6));	
			}

			void server::on_timer(bool is_v6)
			{
				if (is_v6)
					start_v6(_match_param);
				else
					start_v4(_match_param);
			}

			void server::start_v4(const match_param& param) //, bool support_ipv6)
			{
				_impl_v4 = std::make_shared<impl>(param.v4, false,
					std::bind(&server::set_metadata_version, shared_from_this()),
					std::bind(&server::metadata_version, shared_from_this()),
					std::bind(&server::on_close, shared_from_this(), false));
				_impl_v4->start();
			}

			void server::start_v6(const match_param& param)
			{
				_impl_v6 = std::make_shared<impl>(param.v6, true,
					std::bind(&server::set_metadata_version, shared_from_this()),
					std::bind(&server::metadata_version, shared_from_this()),
					std::bind(&server::on_close, shared_from_this(), true));
				_impl_v6->start();
			}

			void server::start(const match_param& param, bool support_ipv6)
			{
				if (_impl_v4)
					return;

				_match_param = param;	
				start_v4(_match_param);
				if (support_ipv6)
					start_v6(_match_param);
			}

			void server::hello(const match_param& param)
			{
				if (!_impl_v4)
					return;

				_match_param = param;
				_impl_v4->hello(param.v4);
				if (_impl_v6)
					_impl_v6->hello(param.v6);
			}

			void server::bye()
			{
				if (!_impl_v4)
					return;

				_impl_v4->bye();
				if (_impl_v6)
					_impl_v6->bye();
			}

			void server::stop()
			{
				_timer.cancel();

				if (_impl_v4)
				{
					_impl_v4->stop();
					_impl_v4.reset();
				}

				if (_impl_v6)
				{
					_impl_v6->stop();
					_impl_v6.reset();
				}
			}
	}
}
