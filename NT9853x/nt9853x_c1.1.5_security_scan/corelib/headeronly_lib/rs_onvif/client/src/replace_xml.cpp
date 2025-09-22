#include "replace_xml.h"

static std::map<std::string, std::string> onvifXmlMap = {
	{"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-utility-1.0.xsd", "wsu"},
	{"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-secext-1.0.xsd", "wsse"},
	{"http://www.w3.org/2001/XMLSchema-instance", "xsi"},
	{"http://www.w3.org/2001/XMLSchema", "xs"},
	{"http://www.onvif.org/ver10/schema", "tt"},
	{"http://www.onvif.org/ver10/device/wsdl", "tds"},
	{"http://www.onvif.org/ver10/media/wsdl", "trt"},
	{"http://www.onvif.org/ver20/imaging/wsdl", "timg"},
	{"http://www.onvif.org/ver10/events/wsdl", "tev"},
	{"http://www.onvif.org/ver20/ptz/wsdl", "tptz"},
	{"http://www.onvif.org/ver20/analytics/wsdl", "tan"},
	{"http://www.onvif.org/ver10/storage/wsdl", "tst"},
	{"http://www.onvif.org/ver10/error", "ter"},
	{"http://www.onvif.org/ver10/network/wsdl", "dn"},
	{"http://www.onvif.org/ver10/topics", "tns1"},
	{"http://www.onvif.org/ver10/deviceIO/wsdl", "tmd"},
	{"http://schemas.xmlsoap.org/wsdl", "wsdl"},
	{"http://schemas.xmlsoap.org/wsdl/soap12", "wsoap12"},
	{"http://schemas.xmlsoap.org/wsdl/http", "http"},
	{"http://schemas.xmlsoap.org/ws/2005/04/discovery", "wsdd"},
	{"http://schemas.xmlsoap.org/ws/2004/08/addressing", "wsadis"},
	{"http://docs.oasis-open.org/wsn/b-2", "wsnt"},
	{"http://www.w3.org/2005/08/addressing", "wsa"},
	{"http://www.onvif.org/ver10/network/wsdl/DiscoveryLookupBinding", "d4"},
	{"http://www.onvif.org/ver10/network/wsdl/RemoteDiscoveryBinding", "d3"},
	{"http://docs.oasis-open.org/wsn/t-1", "wstop"},
	{"http://docs.oasis-open.org/wsrf/bf-2", "wsrf-bf"},
	{"http://docs.oasis-open.org/wsn/bw-2", "wsntw"},
	{"http://docs.oasis-open.org/wsrf/rw-2", "wsrf-rw"},
	{"http://www.w3.org/2006/05/addressing/wsdl", "wsaw"},
	{"http://docs.oasis-open.org/wsrf/r-2", "wsrf-r"},
	{"http://www.onvif.org/ver10/recording/wsdl", "trc"},
	{"http://www.onvif.org/ver10/search/wsdl", "tse"},
	{"http://www.onvif.org/ver10/replay/wsdl", "trp"},
	{"http://www.hikvision.com/2011/event/topics", "tnshik"},
	{"http://www.onvifext.com/onvif/ext/ver10/wsdl", "hikwsd"},
	{"http://www.onvifext.com/onvif/ext/ver10/schema", "hikxsd"},
	{"http://www.onvif.org/ver10/advancedsecurity/wsdl", "tas"},
	{"http://www.onvif.org/ver20/media/wsdl", "tr2"},
	{"http://www.onvif.org/ver20/analytics", "axt"},
	{"http://www.w3.org/2003/05/soap-envelope", "env"},
	{"http://www.w3.org/2003/05/soap-encoding", "SOAP-ENC"}};

namespace onvif
{
	namespace xml_handle
	{
		static std::string AttrHandle(const boost::property_tree::ptree &pxml, std::string nodeAttr, boost::property_tree::ptree &pt, std::map<std::string, std::string> replaceMap)
		{
			std::string ret;
			try
			{
				for (const auto &attr : pxml)
				{
					if (std::string(attr.first.data()) != "<xmlattr>")
					{
						continue;
					}

					for (auto &att : attr.second)
					{
						std::string value = att.second.data();
						std::string key;
						if ((ret = onvifXmlMap[value]) != std::string())
						{
							key = "<xmlattr>.xmlns:" + ret;
						}
						else
						{
							std::string first = std::string(att.first.data());
							boost::replace_all(first, ".", "_");
							std::size_t pos = first.find(":");
							if (pos == std::string::npos || pos == 0)
							{
								if (nodeAttr.empty())
								{
									key = "<xmlattr>." + first;
								}
								else
								{
									key = "<xmlattr>." + nodeAttr + ":" + first;
								}
							}
							else
							{
								std::string temp = first.substr(0, pos);
								std::string header = replaceMap[temp];
								if (header == std::string())
								{
									key = "<xmlattr>." + first;
								}
								else
								{
									key = "<xmlattr>." + header + first.substr(pos);
								}
							}
						}
						pt.put(key, value);
					}
				}
			}
			catch (boost::property_tree::ptree_error err)
			{
				std::cerr << "[replace_xml][" << __LINE__ << "][WARNING] xmlattr error! " << err.what() << std::endl;
				return std::string();
			}
			return ret;
		}

		void NodeHandle(const boost::property_tree::ptree &pxml, std::string attr, boost::property_tree::ptree &pt, std::map<std::string, std::string> replaceMap)
		{
			try
			{
				for (const auto &node : pxml)
				{
					std::string nodeKey = node.first.data();
					if (nodeKey == "<xmlattr>")
					{
						continue;
					}

					boost::property_tree::ptree pnode;
					std::string ret = AttrHandle(node.second, attr, pnode, replaceMap);
					std::size_t pos = nodeKey.find(":");
					if (pos == std::string::npos)
					{
						if (ret != std::string())
						{
							attr = ret;
						}
						nodeKey = attr + ":" + nodeKey;
					}
					else
					{
						std::string temp = nodeKey.substr(0, pos);
						std::string header = replaceMap[temp];
						nodeKey = header + nodeKey.substr(pos);
					}

					pnode.put(std::string(), std::string(node.second.data()));
					NodeHandle(node.second, attr, pnode, replaceMap);
					pt.add_child(nodeKey, pnode);
				}
			}
			catch (boost::property_tree::ptree_error err)
			{
				std::cerr << "[replace_xml][" << __LINE__ << "][WARNING] node error! " << err.what() << std::endl;
			}
		}

		std::string XmlSoapReplace(std::string xmlObject)
		{
			// if (xmlObject.empty())
			// {
			// 	std::cout << "[" << __FILE__ << "][" << __FUNCTION__ << "][" << __LINE__ << "][WARNING]xml is null! " << std::endl;
			// 	return xmlObject;
			// }

			try
			{
				boost::property_tree::ptree pt;
				std::istringstream xmlStream;
				xmlStream.str(xmlObject);
				boost::property_tree::read_xml(xmlStream, pt, boost::property_tree::xml_parser::trim_whitespace);

				std::map<std::string, std::string> replaceMap;
				for (const auto &node : pt)
				{
					for (const auto &attr : node.second)
					{
						std::string name = attr.first.data();
						if (name != "<xmlattr>")
						{
							continue;
						}
						std::string label = "xmlns:";
						std::size_t labelSize = label.size();

						for (auto &att : attr.second)
						{
							std::string first = att.first.data();
							std::size_t pos = first.find(label);
							if (pos != std::string::npos)
							{
								std::string oldValue = first.substr(labelSize);
								std::string newValue = onvifXmlMap[std::string(att.second.data())];
								replaceMap[oldValue] = newValue;
							}
						}
					}
				}

				boost::property_tree::ptree newPt;
				NodeHandle(pt, std::string(), newPt, replaceMap);

				std::ostringstream ostream;
				boost::property_tree::write_xml(ostream, newPt);
				return ostream.str();
			}
			catch (boost::property_tree::ptree_error err)
			{
				std::cerr << "[replace_xml][" << __LINE__ << "][WARNING] parse error! " << err.what() << std::endl;
			}

			return xmlObject;
		}
	}
}