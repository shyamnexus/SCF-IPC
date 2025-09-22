#pragma once

#include <boost/asio/ip/multicast.hpp>
#include <boost/lexical_cast.hpp>
#include "core/tools.h"

namespace onvif
{
	namespace discovery
	{
		struct match_param_comm
		{
			std::string ip;
			std::string xaddrs;
			std::string scopes;
			std::string endpoint;
			bool support_speco{false};
			bool open_multicast{true};
			bool open_unicast{true};
			bool operator!=(const match_param_comm& m) const
			{
				return !(xaddrs == m.xaddrs && scopes == m.scopes);
			}
		};
		struct match_param
		{
			match_param_comm v4;
			match_param_comm v6;		
		};

		class server
		{
			struct match_info
			{
				match_param_comm params;
				std::string endpoint;
				std::string relates_to;
				std::string types{"tdn:NetworkVideoTransmitter tds:Device"};
				std::string instance_id;
				int message_num;

				match_info(const match_param_comm& param) : params(param), endpoint(std::string("urn:uuid:") + hl::uuid_generator::gen()) ,
				instance_id(boost::lexical_cast<std::string>(time(NULL))), message_num(1)
				{}
			};

			unsigned int _metadata_version;
			void set_metadata_version()
			{
				_metadata_version++;
			}
			std::string metadata_version()
			{
				return boost::lexical_cast<std::string>(_metadata_version);
			}

			class impl : public boost::asio::coroutine, public boost::enable_shared_from_this<impl>, public hl::strand::cpu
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

				void socket_bind()
				{
					boost::system::error_code ec;
					if(_match_info.params.open_multicast)
					{
#ifdef _WIN32
						boost::asio::ip::udp::endpoint listen_endpoint(boost::asio::ip::address::from_string(_match_info.params.ip), 3702);
#else
						boost::asio::ip::address listen_address;
						if (_over_ipv6)
							listen_address = boost::asio::ip::address::from_string(WS_DISCOVERY_MULTICAST_ADDRESS_V6);
						else
							listen_address = boost::asio::ip::address::from_string(WS_DISCOVERY_MULTICAST_ADDRESS_V4);
						boost::asio::ip::udp::endpoint listen_endpoint(listen_address, 3702);
#endif
						_socket_multicast.bind(listen_endpoint, ec);
						if (ec)
						{
							DISCOVERY_SERVER_DBG("bind multicast address error:%1%(%2%)", ec.value(), ec.message());
							return;
						}
						set_multicast_group(JOIN);
					}

					if(_match_info.params.open_unicast)
					{
						boost::asio::ip::udp::endpoint listen_endpoint_unicast(boost::asio::ip::address::from_string(_match_info.params.ip), 3702);
						_socket_unicast.bind(listen_endpoint_unicast, ec);
						if (ec)
						{
							DISCOVERY_SERVER_DBG("bind local ip error:%1%(%2%)", ec.value(), ec.message());
							return;
						}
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
						/*
						boost::asio::ip::multicast::outbound_interface intf;
						if (_over_ipv6)
							intf = boost::asio::ip::multicast::outbound_interface(boost::asio::ip::address_v6::from_string(_match_info.params.ip).scope_id());
						else
							intf = boost::asio::ip::multicast::outbound_interface(boost::asio::ip::address::from_string(_match_info.params.ip).to_v4());
						_socket_multicast.set_option(intf, ec);
						if (ec)
						{
							DISCOVERY_SERVER_DBG("set outbound error :%1%(%2%)", ec.value(), ec.message());
							return;
						}
						*/
						_socket_multicast.set_option(boost::asio::ip::multicast::join_group(multicast_address), ec); 
						if (ec)
						{
							DISCOVERY_SERVER_DBG("join group error:%1%(%2%)", ec.value(), ec.message());
							return;
						}

						_socket_multicast.set_option(boost::asio::ip::multicast::enable_loopback(false), ec);
						if (ec)
						{
							DISCOVERY_SERVER_DBG("disable loopback error:%1%(%2%)", ec.value(), ec.message());
							return;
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
					DISCOVERY_SERVER_DBG("hello %2% :\n%1%", _send_buff, _send_buff.size());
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
					soap.body().add_child("wsdd:Hello.wsa:EndpointReference.wsa:Address", _match_info.params.endpoint);
					soap.body().add_child("wsdd:Hello.wsdd:Types", _match_info.types);
					soap.body().add_child("wsdd:Hello.wsdd:Scopes", _match_info.params.scopes);
					soap.body().add_child("wsdd:Hello.wsdd:XAddrs", _match_info.params.xaddrs);
					soap.body().add_child("wsdd:Hello.wsdd:MetadataVersion", server::instance().metadata_version());
					
					_send_buff.clear();
					soap.to_string(_send_buff);
				}

				void on_send(const boost::system::error_code& error, std::size_t bytes_transferred, bool need_recv, bool is_unicast)
				{
					if (_dead)
						return;

					if (error)
					{
						DISCOVERY_SERVER_DBG("error:%1%", error.message());
						close();
						return;
					}

#ifdef DBG
					DISCOVERY_SERVER_DBG("send ok ");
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
						DISCOVERY_SERVER_DBG("error:%1%--%2%", error.value(), error.message());
						close();
						return;
					}

#ifdef DBG
					DISCOVERY_SERVER_DBG("addr:%1%:%2%, size:%4% recv:\n%3%", _endpoint_client.address().to_string(), _endpoint_client.port(), (char*)_recv_buff.data(), bytes_transferred);
#endif

					if (parse_probe(bytes_transferred))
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
						DISCOVERY_SERVER_DBG("invalid probe request");
					#endif
						return false;
					}

					std::string tmp = s.body().get_child_string("wsdd:Probe.wsdd:Types");
					if (tmp.empty())
						tmp = s.body().get_child_string("SOAP-ENV:Probe.SOAP-ENV:Types");	

					tmp = s.body().get_child_string("wsdd:Probe.wsdd:Scopes");
					if (tmp.empty())
						tmp = s.body().get_child_string("SOAP-ENV:Probe.wsdd:Scopes");

					

					if (
!tmp.empty())
					{
						if (tmp.find("onvif://www.onvif.org") == std::string::npos)
						{
						#ifdef DBG
							DISCOVERY_SERVER_DBG("invalid probe request");
						#endif
							return false;
						}
						
						char *p = NULL;						
						p = strtok((char *)tmp.c_str(), " ");
						while(p)
						{  
							if (_match_info.params.scopes.find(p) == std::string::npos)
							{
							#ifdef DBG
								DISCOVERY_SERVER_DBG("invalid probe request");
							#endif	
								return false;
							}
							p = strtok(NULL, " ");  
						}
					}
				
					/*
					if (!tmp.empty())
					{
						bool nvt = tmp.find("NetworkVideoTransmitter") == std::string::npos ? false : true;
						bool nvd = tmp.find("NetworkVideoDisplay") == std::string::npos ? false : true;
						bool d = tmp.find("Device") == std::string::npos ? false : true;
						
						_match_info.types.clear();
						if (nvt)
							_match_info.types += "tdn:NetworkVideoTransmitter";
						if (nvd)
						{
							if(!_match_info.types.empty())
								_match_info.types += " ";
							
							_match_info.types += "tdn:NetworkVideoDisplay";
						}
						if (d)
						{
							if(!_match_info.types.empty())
								_match_info.types += " ";
							_match_info.types += "tds:Device";
						}
						if (_match_info.types.empty())
						{
							DISCOVERY_SERVER_DBG("match wsdd:Types failed:%1%(by %2%)", tmp, _endpoint_client.address().to_string());
							return false;
						}
					}
					else
						_match_info.types = "tdn:NetworkVideoTransmitter tdn:NetworkVideoDisplay tds:Device";
					*/					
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
					DISCOVERY_SERVER_DBG("probe match :\n%1%, _unicast_flag:%2%", _send_buff, is_unicast);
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
					soap.head().add_child("wsa:MessageID", std::string("uuid:") + hl::uuid_generator::gen());
					soap.head().add_child("wsa:RelatesTo", _match_info.relates_to);
					soap.head().add_child("wsa:ReplyTo").add_attribute("SOAP-ENV:mustUnderstand", "true").add_child("wsa:Address", "http://schemas.xmlsoap.org/ws/2004/08/addressing/role/anonymous");
					soap.head().add_child("wsa:To", "http://schemas.xmlsoap.org/ws/2004/08/addressing/role/anonymous").add_attribute("SOAP-ENV:mustUnderstand", "true");
					soap.head().add_child("wsa:Action", "http://schemas.xmlsoap.org/ws/2005/04/discovery/ProbeMatches").add_attribute("SOAP-ENV:mustUnderstand", "true");
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsa:EndpointReference.wsa:Address", _match_info.params.endpoint);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:Types", _match_info.types);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:Scopes", _match_info.params.scopes);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:XAddrs", _match_info.params.xaddrs);
					soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:MetadataVersion", server::instance().metadata_version());
					if(_match_info.params.support_speco)	
						soap.body().add_child("wsdd:ProbeMatches.wsdd:ProbeMatch.tns1:Extension", "Speco2.0");
					soap.to_string(_send_buff);
				}

				void send_bye()
				{
					build_bye();
#ifdef DBG
					DISCOVERY_SERVER_DBG("bye :\n%1%", _send_buff);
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

					soap.body().add_child("wsdd:Bye.wsa:EndpointReference.wsa:Address", _match_info.params.endpoint);
					_send_buff.clear();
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

				void close()
				{
					if (_dead)
						return;

					_dead = true;
					_socket_multicast.close();
					_socket_unicast.close();
				}

				
			public:
				impl(const match_param_comm& param, bool over_ipv6) : _dead(false), _match_info(param),
					_endpoint_multicast(boost::asio::ip::make_address(
						over_ipv6 ? std::string(WS_DISCOVERY_MULTICAST_ADDRESS_V6)
						: std::string(WS_DISCOVERY_MULTICAST_ADDRESS_V4)),
						int(WS_DISCOVERY_MULTICAST_PORT)), 
					_socket_multicast(get_strand(), _endpoint_multicast.protocol()), 
					_socket_unicast(get_strand(), _endpoint_multicast.protocol()),
					_over_ipv6(over_ipv6)
				{
				}

#ifdef DBG
				~impl()
				{
					DISCOVERY_SERVER_DBG("closeeeeeeeeeeeee");
				}
#endif

				void start()
				{
					if(_match_info.params.open_multicast)
						go(RECV_PROBE);
					if(_match_info.params.open_unicast)
						go(RECV_PROBE, true);
				}

				void hello(const match_param_comm& param)
				{
					if(!_match_info.params.open_multicast)
						return;
					
					if (_match_info.params != param)
					{
						_match_info.params = param;
						//server::instance().set_metadata_version();
					}

					go(SEND_HELLO);
				}

				void bye()
				{
					if(_match_info.params.open_multicast)
						go(SEND_BYE);
				}

				void stop()
				{
					if(_match_info.params.open_multicast)
						set_multicast_group(LEAVE);
					close();
				}
			};

			boost::shared_ptr<impl> _impl_v4;
			boost::shared_ptr<impl> _impl_v6;

			


		public:
			static server& instance()
			{
				static server s;
				return s;
			}
			server() : _metadata_version(10) {}
			void start(const match_param& param, bool support_ipv6)
			{
				if (_impl_v4)
					return;

				_impl_v4 = boost::make_shared<impl>(param.v4, false);
				_impl_v4->start();

				if (support_ipv6)
				{
					_impl_v6 = boost::make_shared<impl>(param.v6, true);
					_impl_v6->start();
				}
			}

			void hello(const match_param& param)
			{
				if (!_impl_v4)
					return;

				_impl_v4->hello(param.v4);
				if (_impl_v6)
					_impl_v6->hello(param.v6);
			}

			void bye()
			{
				if (!_impl_v4)
					return;

				_impl_v4->bye();
				if (_impl_v6)
					_impl_v6->bye();
			}

			void stop()
			{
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
		};
	}
}
