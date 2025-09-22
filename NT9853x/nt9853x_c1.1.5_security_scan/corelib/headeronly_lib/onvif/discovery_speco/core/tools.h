#pragma once

#include <hl/strand.h>
#include <hl/uuid_generator.h>

#include <boost/function.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/asio/ip/udp.hpp>
#include <boost/asio/steady_timer.hpp>

#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>
#include <rapidxml/rapidxml.hpp>  
#include <rapidxml/rapidxml_print.hpp> 

#include <string>
#include <deque>

#include "dbg.h"

namespace onvif
{
	namespace discovery
	{
		namespace tools
		{
			namespace name_space
			{
				struct key_value_map
				{
					const char* prefix;
					const char* ns;
					const char* in;
				};

				static key_value_map kv_arr[] =
				{
					{"SOAP-ENV", "http://www.w3.org/2003/05/soap-envelope", "http://schemas.xmlsoap.org/soap/envelope/"},
					{"SOAP-ENC", "http://www.w3.org/2003/05/soap-encoding", "http://schemas.xmlsoap.org/soap/encoding/"},
					{"xsi", "http://www.w3.org/2001/XMLSchema-instance", NULL},
					{"xsd", "http://www.w3.org/2001/XMLSchema", NULL},
					{"wsa5", "http://www.w3.org/2005/08/addressing", NULL},
					{"wsu", "http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-utility-1.0.xsd", NULL},
					{"wsa", "http://schemas.xmlsoap.org/ws/2004/08/addressing", NULL},	
					//{"dn", "http://www.onvif.org/ver10/network/wsdl", NULL},
					{"tns1", "http://www.onvif.org/ver10/topics", NULL},
					{"wsdd", "http://schemas.xmlsoap.org/ws/2005/04/discovery", NULL},
					{"tds", "http://www.onvif.org/ver10/device/wsdl", NULL},
					{"tdn", "http://www.onvif.org/ver10/network/wsdl", NULL},
					{NULL, NULL, NULL}
				};

				inline size_t kv_arr_size()
				{
					return sizeof(kv_arr) / sizeof(key_value_map);
				}

				class prefix
				{
					struct default_pf
					{
						default_pf()
						{
							const char* arr[] = {
							"http://www.w3.org/2003/05/soap-envelope", "SOAP-ENV",
							"http://schemas.xmlsoap.org/soap/envelope/", "SOAP-ENV",
							"http://www.w3.org/2003/05/soap-encoding", "SOAP-ENC",
							"http://schemas.xmlsoap.org/soap/encoding/", "SOAP-ENC",
							"http://www.w3.org/2001/XMLSchema-instance", "xsi",
							"http://www.w3.org/*/XMLSchema-instance", "xsi",
							"http://www.w3.org/2001/XMLSchema", "xsd",
							"http://www.w3.org/*/XMLSchema", "xsd",
							"http://schemas.xmlsoap.org/ws/2004/08/addressing", "wsa",
							"http://schemas.xmlsoap.org/ws/2005/04/discovery", "wsdd",
							"http://schemas.microsoft.com/ws/2005/02/duplex", "chan",
							"http://www.w3.org/2005/08/addressing", "wsa5",
							"http://www.w3.org/2001/10/xml-exc-c14n#", "c14n",
							"http://www.w3.org/2000/09/xmldsig#", "ds",
							"urn:oasis:names:tc:SAML:1.0:assertion", "saml1",
							"urn:oasis:names:tc:SAML:2.0:assertion", "saml2",
							"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-utility-1.0.xsd", "wsu",
							"http://www.w3.org/2001/04/xmlenc#", "xenc",
							"http://docs.oasis-open.org/ws-sx/ws-secureconversation/200512", "wsc",
							"http://schemas.xmlsoap.org/ws/2005/02/sc", "wsc",
							"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-secext-1.0.xsd", "wsse",
							"http://docs.oasis-open.org/wss/oasis-wss-wssecurity-secext-1.1.xsd", "wsse",
							"http://tempuri.org/xmime.xsd", "xmime",
							"http://www.w3.org/2004/08/xop/include", "xop",
							"http://www.onvif.org/ver10/schema", "tt",
							"http://docs.oasis-open.org/wsrf/bf-2", "wsrfbf",
							"http://docs.oasis-open.org/wsn/t-1", "wstop",
							"http://docs.oasis-open.org/wsrf/r-2", "wsrfr",
							"http://www.onvif.org/ver10/network/wsdl", "dn",
							"http://www.onvif.org/ver20/analytics/wsdl", "tdn",
							"http://www.onvif.org/ver10/device/wsdl", "tds",
							"http://www.onvif.org/ver10/events/wsdl", "tev",
							"http://docs.oasis-open.org/wsn/b-2", "wsnt",
							"http://www.onvif.org/ver20/imaging/wsdl", "timg",

							"http://www.onvif.org/ver10/deviceIO/wsdl", "tmd",
							"http://www.onvif.org/ver20/ptz/wsdl", "tptz",
							"http://www.onvif.org/ver20/media/wsdl", "tr2",
							"http://www.onvif.org/ver10/recording/wsdl", "trc",
							"http://www.onvif.org/ver10/replay/wsdl", "trp",
							"http://www.onvif.org/ver10/media/wsdl", "trt",
							"http://www.onvif.org/ver10/search/wsdl", "tse",
							};
							
							for (unsigned int i = 0; i < sizeof(arr) / sizeof(const char*); i+=2)
							{
								_default_prefix.emplace(arr[i], arr[i + 1]);
							}
						}

						static default_pf& instance()
						{
							static default_pf df;
							return df;
						}

						std::string get(const std::string& url)
						{
							std::map<std::string, std::string>::iterator it;
							if ((it = _default_prefix.find(url)) != _default_prefix.end())
								return it->second;
							else
								return std::string();
						}

					private:
						std::map<std::string, std::string> _default_prefix;
					};

					typedef std::map<std::string, std::string> prefix_map_type;

					static void replace_single_node(rapidxml::xml_node<>* node, prefix_map_type& old_new_pf_map, std::string& default_att)
					{
						if (!node)
							return;

						// replace attribute
						for (rapidxml::xml_attribute<>* attr = node->first_attribute(); attr; attr = attr->next_attribute())
						{
							replace_attribute(attr, old_new_pf_map, default_att);
						}

						// replace node name
						std::string old_name = node->name();
						if (old_name.empty())
							return;
					//	DISCOVERY_CLIENT_DBG("node->name():  %1%", node->name());
						size_t pos = old_name.find(":");
						if (pos == std::string::npos)
						{
							if (default_att.empty())
							{
							auto it = old_new_pf_map.find("default_prefix");
							if (it != old_new_pf_map.end())
							{
								node->name(node->document()->allocate_string((it->second + ":" + old_name).c_str()));
								}
							}
							else
								node->name(node->document()->allocate_string((default_att + ":" + old_name).c_str()));
						}
						else
						{
							std::string old_prefix(std::string(old_name, 0, pos));
							auto it = old_new_pf_map.find(old_prefix);
							if (it != old_new_pf_map.end())
							{
								old_name.erase(0, pos);
								node->name(node->document()->allocate_string((it->second + old_name).c_str()));
							}
						}
					}

					static void replace_attribute(rapidxml::xml_attribute<>* attr, prefix_map_type& old_new_pf_map, std::string& default_att)
					{
						if (!attr)
							return;

						std::string old_name = attr->name();
						if (old_name.empty())
							return;
					
						size_t pos = old_name.find(":");
						std::string new_attr = name_space::prefix::default_pf::instance().get(attr->value());
						if (pos == std::string::npos) // no prefix
						{
							if (!new_attr.empty())
							{
								attr->name(attr->document()->allocate_string(("xmlns:" + new_attr).c_str()));
								default_att.clear();
								old_new_pf_map["default_prefix"] = new_attr;
							}
						}
						else
						{
							if (!new_attr.empty()) // xmlns(xmlns:SOAP-ENV)
							{
								attr->name(attr->document()->allocate_string(("xmlns:" + new_attr).c_str()));
								old_name.erase(0, pos + 1);
								auto it =  old_new_pf_map.find(old_name);
								if (it != old_new_pf_map.end())
									it->second = new_attr;
								else
									old_new_pf_map.emplace(old_name, new_attr);
							}
							else // specific attribute(SOAP-ENV:mustUnderstand)
							{
								std::string old_prefix(std::string(old_name, 0, pos));
								auto it = old_new_pf_map.find(old_prefix);
								if (it != old_new_pf_map.end())
								{
									old_name.erase(0, pos); // retain":"
									attr->name(attr->document()->allocate_string((it->second + old_name).c_str()));
								}
							}
						}
					}

				public:
					static void replace(rapidxml::xml_node<>* node)
					{
						prefix_map_type old_new_pf_map;
						std::deque<std::pair<rapidxml::xml_node<>*, std::string>> sibling_nodes;
						std::string default_att;
						replace_single_node(node, old_new_pf_map, default_att);

						for (;;)
						{
							while (node = node->first_node())
							{
								replace_single_node(node, old_new_pf_map, default_att);
								for (rapidxml::xml_node<>* snode = node->next_sibling(); snode != NULL; snode = snode->next_sibling())
								{
									replace_single_node(snode, old_new_pf_map, default_att);
									sibling_nodes.emplace_back(snode, old_new_pf_map["default_prefix"]);
								}	
							}
							if (sibling_nodes.size() && (node = sibling_nodes.front().first))
							{
								default_att = sibling_nodes.front().second;
								sibling_nodes.pop_front();
							}
							else
								break;
							
						}
					}
				};
			}

			class soap
			{
				struct node
				{
				private:
					boost::property_tree::ptree* _self;

				public:
					node(boost::property_tree::ptree* p) : _self(p) {}

					operator bool() const
					{
						if (_self)
							return true;
						else
							return false;
					}

					node add_child(const std::string& name, const std::string& value = "")
					{
						if (value.empty())
							return node(&_self->add_child(name, boost::property_tree::ptree()));
						else
						{
							boost::property_tree::ptree& t_node = _self->add_child(name, boost::property_tree::ptree());
							t_node.put_value(value);
							return node(&t_node);
						}
					}

					node add_attribute(const std::string& name, const std::string& value)
					{
						std::string attr;
						attr += "<xmlattr>." + name;
						_self->put(attr, value);
						return *this;
					}

					node get_child(const std::string& name)
					{
						if (name.empty())
							return node(NULL);

						try
						{
							return node(&_self->get_child(name));
						}
						catch (boost::property_tree::ptree_error err)
						{
							DISCOVERY_DBG("get child(%1%) error:%2%", name, err.what());
							return node(NULL);
						}
					}

					std::string get_child_string(const std::string& name)
					{
						try
						{
							boost::property_tree::ptree& p = _self->get_child(name);
							return p.data();
						}
						catch (boost::property_tree::ptree_error err)
						{
							return std::string();
						}
					}

					void from_string(const std::string& buff)
					{
						try
						{
							std::istringstream xml_buf;
							xml_buf.str(buff);
							boost::property_tree::read_xml(xml_buf, *_self);
						}
						catch (const std::exception & err)
						{
							DISCOVERY_DBG("parse node from string(%1%) error:%2%", buff, err.what());
							return;
						}
					}

					void to_string(std::string& container)
					{
						std::ostringstream stream;
						boost::property_tree::write_xml(stream, *_self);
						container = stream.str();
					}
				};

				boost::property_tree::ptree* _proot_bk;
				node _root;
				node _head;
				node _body;

				void build_default()
				{
					node env = _root.add_child("SOAP-ENV:Envelope");
					for (unsigned int i = 0; i < name_space::kv_arr_size(); i++)
					{
						if (name_space::kv_arr[i].prefix == NULL)
							continue;

						std::string name = "xmlns:";
						name.append(name_space::kv_arr[i].prefix);
						env.add_attribute(name, name_space::kv_arr[i].ns);
					}

					_head = env.add_child("SOAP-ENV:Header");
					_body = env.add_child("SOAP-ENV:Body");
				}

				void build_from_string(const char* str, size_t size)
				{
					std::string xml_string(str, size);
					if (xml_string.empty())
						return;

					replace_ns_prefix(xml_string);

					_root.from_string(xml_string);
					_head = _root.get_child("SOAP-ENV:Envelope.SOAP-ENV:Header");
					_body = _root.get_child("SOAP-ENV:Envelope.SOAP-ENV:Body");
				}

				void replace_ns_prefix(std::string& xml_string)
				{
					rapidxml::xml_document<> doc;
					try
					{
						doc.parse<1>(doc.allocate_string(xml_string.c_str()));
					}
					catch (const rapidxml::parse_error & err)
					{
						DISCOVERY_DBG("replace namespace prefix error:%1%", err.what());
						return;
					}

					rapidxml::xml_node<>* root = doc.first_node();
					if (!root)
					{
						DISCOVERY_DBG("parse xml node  failed");
						return;
					}
					name_space::prefix::replace(root);

					xml_string.clear();
					rapidxml::print(std::back_inserter(xml_string), doc, 1);

#ifdef DBG
					DISCOVERY_CLIENT_DBG("after replace:  %1%", xml_string);
#endif
				}

			public:
				soap() : _proot_bk(new boost::property_tree::ptree()), _root(_proot_bk), _head(NULL), _body(NULL)
				{
					build_default();
				}

				soap(const char* str, size_t size) : _proot_bk(new boost::property_tree::ptree()), _root(_proot_bk), _head(NULL), _body(NULL)
				{
					build_from_string(str, size);
				}

				~soap()
				{
					if (_proot_bk)
						delete(_proot_bk);
				}

				operator bool() const
				{
					if (_root && _head && _body)
						return true;
					else
						return false;
				}

				node head()
				{
					return _head;
				}

				node body()
				{
					return _body;
				}

				void to_string(std::string& container)
				{
					_root.to_string(container);
				}
			};
		}


		#define WS_DISCOVERY_MULTICAST_ADDRESS_V4 "239.255.255.250"
		#define WS_DISCOVERY_MULTICAST_ADDRESS_V6 "ff02::c"
		#define WS_DISCOVERY_MULTICAST_PORT (3702)
	}
}