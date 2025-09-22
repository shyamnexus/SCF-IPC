#include "generate_xml.h"
#include "wsse.h"
#include "packbits.h"

namespace onvif
{
	namespace client
	{
		static std::string BoolToString(bool arg)
		{
			if (arg)
			{
				return "true";
			}
			else
			{
				return "false";
			}
		}

		static std::string EnumDateTimeTypeToString(enum DateTimeType_e dateTimeType)
		{
			if (dateTimeType == DateTimeTypeManual)
			{
				return "Manual";
			}
			else
			{
				return "NTP";
			}
		};

		static std::string EnumNetworkProtocolTypeToString(enum NetworkProtocolType_e networkProtocolType)
		{
			if (networkProtocolType == NetworkProtocolTypeHTTP)
			{
				return "HTTP";
			}
			else if (networkProtocolType == NetworkProtocolTypeHTTPS)
			{
				return "HTTPS";
			}
			else
			{
				return "RTSP";
			}
		}

		static std::string EnumUserLevelToString(enum UserLevel_e userLevel)
		{
			if (userLevel == UserLevelAdministrator)
			{
				return "Administrator";
			}
			else if (userLevel == UserLevelOperator)
			{
				return "Operator";
			}
			else if (userLevel == UserLevelUser)
			{
				return "User";
			}
			else if (userLevel == UserLevelAnonymous)
			{
				return "Anonymous";
			}
			else
			{
				return "Extended";
			}
		}

		static std::string EnumDuplexToString(enum Duplex_e duplex)
		{
			if (duplex == duplexFull)
			{
				return "Full";
			}
			else
			{
				return "Half";
			}
		}

		static std::string EnumIPv6DHCPConfigurationToString(enum IPv6DHCPConfiguration_e ipv6DhcpConfiguration)
		{
			if (ipv6DhcpConfiguration == IPv6DHCPConfigurationAuto)
			{
				return "Auto";
			}
			else if (ipv6DhcpConfiguration == IPv6DHCPConfigurationStateful)
			{
				return "Stateful";
			}
			else if (ipv6DhcpConfiguration == IPv6DHCPConfigurationStateless)
			{
				return "Stateless";
			}
			else
			{
				return "Off";
			}
		}

		static std::string EnumFactoryDefaultTypeToString(enum FactoryDefaultType_e factoryDefault)
		{
			if (factoryDefault == FactoryDefaultTypeHard)
			{
				return "Hard";
			}
			else
			{
				return "Soft";
			}
		};

		static std::string EnumRelayLogicalStateToString(enum RelayLogicalState_e relayLogicalState)
		{
			if (relayLogicalState == RelayLogicalStateActive)
			{
				return "active";
			}
			else
			{
				return "inactive";
			}
		}

		static std::string EnumRelayModeToString(enum RelayMode_e relayMode)
		{
			if (relayMode == RelayModeMonostable)
			{
				return "Monostable";
			}
			else
			{
				return "Bistable";
			}
		}

		static std::string EnumRelayIdleStateToString(enum AlarmIoState_e relayIdleState)
		{
			if (relayIdleState == AlarmIoStateClosed)
			{
				return "closed";
			}
			else
			{
				return "open";
			}
		}

		static std::string EnumStreamTypeToString(enum StreamType_e streamType)
		{
			if (streamType == StreamTypeRtpUnicast)
			{
				return "RTP-Unicast";
			}
			else
			{
				return "RTP-Multicast";
			}
		}

		static std::string EnumTransportProtocolToString(enum TransportProtocol_e protocol)
		{
			if (protocol == TransportProtocolUDP)
			{
				return "UDP";
			}
			else if (protocol == TransportProtocolTCP)
			{
				return "TCP";
			}
			else if (protocol == TransportProtocolRTSP)
			{
				return "RTSP";
			}
			else
			{
				return "HTTP";
			}
		}

		static std::string EnumIpTypeToString(enum IpType_e type)
		{
			if (type == IPTypeIPv4)
			{
				return "IPv4";
			}
			else
			{
				return "IPv6";
			}
		}

		static std::string EnumOSDTypeToString(enum OSDType_e type)
		{
			if (type == OSDTypeText)
			{
				return "Text";
			}
			else if (type == OSDTypeImage)
			{
				return "Image";
			}
			else
			{
				return "Extended";
			}
		}

		static std::string EnumVideoEncodingToString(enum VideoEncoding_e encoding)
		{
			if (encoding == VideoEncodingJPEG)
			{
				return "JPEG";
			}
			else if (encoding == VideoEncodingMPEG4)
			{
				return "MPEG4";
			}
			else
			{
				return "H264";
			}
		}

		static std::string EnumMpeg4ProfileToString(enum Mpeg4Profile_e profile)
		{
			if (profile == Mpeg4ProfileSP)
			{
				return "SP";
			}
			else
			{
				return "ASP";
			}
		}

		static std::string EnumH264ProfileToString(enum H264Profile_e profile)
		{
			if (profile == H264ProfileBaseline)
			{
				return "Baseline";
			}
			else if (profile == H264ProfileMain)
			{
				return "Main";
			}
			else if (profile == H264ProfileExtended)
			{
				return "Extended";
			}
			else
			{
				return "High";
			}
		}

		static std::string EnumAudioEncodingToString(enum AudioEncoding_e encoding)
		{
			if (encoding == AudioEncodingG711)
			{
				return "G711";
			}
			else if (encoding == AudioEncodingG726)
			{
				return "G726";
			}
			else
			{
				return "AAC";
			}
		}

		static std::string EnumPtzPresetTourOperationToString(enum PtzPresetTourOperation_e presetTourOperation)
		{
			if (presetTourOperation == PTZPresetTourOperationStart)
			{
				return "Start";
			}
			else if (presetTourOperation == PTZPresetTourOperationStop)
			{
				return "Stop";
			}
			else if (presetTourOperation == PTZPresetTourOperationPause)
			{
				return "Pause";
			}
			else
			{
				return "Extended";
			}
		}

		static std::string EnumPtzPresetTourStateToString(enum PtzPresetTourState_e ptzPresetTourState)
		{
			if (ptzPresetTourState == PTZPresetTourStateIdle)
			{
				return "Idle";
			}
			else if (ptzPresetTourState == PTZPresetTourStateTouring)
			{
				return "Touring";
			}
			else if (ptzPresetTourState == PTZPresetTourStatePaused)
			{
				return "Paused";
			}
			else
			{
				return "Extended";
			}
		}

		static std::string EnumPTZPresetTourDirectionToString(enum PTZPresetTourDirection_e direction)
		{
			if (direction == PTZPresetTourDirectionForward)
			{
				return "Forward";
			}
			else if (direction == PTZPresetTourDirectionBackward)
			{
				return "Backward";
			}
			else if (direction == PTZPresetTourDirectionExtended)
			{
				return "Extended";
			}
			else
			{
				return "";
			}
		}

		static std::string BacklightCompensationModeToString(BacklightCompensationMode_e backlightCompensationMode)
		{
			if (backlightCompensationMode == BacklightCompensationModeOFF)
			{
				return "OFF";
			}
			else
			{
				return "ON";
			}
		}

		static std::string ExposureModeToString(ExposureMode_e exposureMode)
		{
			if (exposureMode == ExposureModeAUTO)
			{
				return "AUTO";
			}
			else
			{
				return "MANUAL";
			}
		}

		static std::string ExposurePriorityToString(ExposurePriority_e exposurePriority)
		{
			if (exposurePriority == ExposurePriorityLowNoise)
			{
				return "LowNoise";
			}
			else if (exposurePriority == ExposurePriorityFrameRate)
			{
				return "FrameRate";
			}
			else
			{
				return "";
			}
		}

		static std::string AutoFocusModeToString(AutoFocusMode_e autoFocusMode)
		{
			if (autoFocusMode == AutoFocusModeAUTO)
			{
				return "AUTO";
			}
			else
			{
				return "MANUAL";
			}
		}

		static std::string IrCutFilterModeToString(IrCutFilterMode_e irCutFilterMode)
		{
			if (irCutFilterMode == IrCutFilterModeON)
			{
				return "ON";
			}
			else if (irCutFilterMode == IrCutFilterModeOFF)
			{
				return "OFF";
			}
			else if (irCutFilterMode == IrCutFilterModeAUTO)
			{
				return "AUTO";
			}
			else
			{
				return "";
			}
		}

		static std::string WideDynamicModeToString(WideDynamicMode_e wideDynamicMode)
		{
			if (wideDynamicMode == WideDynamicModeOFF)
			{
				return "OFF";
			}
			else
			{
				return "ON";
			}
		}

		static std::string WhiteBalanceModeToString(WhiteBalanceMode_e whiteBalanceMode)
		{
			if (whiteBalanceMode == WhiteBalanceModeAUTO)
			{
				return "AUTO";
			}
			else
			{
				return "MANUAL";
			}
		}

		static std::string FloatToString(float num)
		{
			std::ostringstream oss;
			oss << num;
			return oss.str();
		}

		static void AddDeviceHeader(boost::property_tree::ptree &pt)
		{
			pt.put("soap:Envelope.<xmlattr>.xmlns:soap", "http://www.w3.org/2003/05/soap-envelope");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tds", "http://www.onvif.org/ver10/device/wsdl");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tt", "http://www.onvif.org/ver10/schema");
		}

		static void AddDeviceIoHeader(boost::property_tree::ptree &pt)
		{
			pt.put("soap:Envelope.<xmlattr>.xmlns:soap", "http://www.w3.org/2003/05/soap-envelope");
			pt.put("soap:Envelope.<xmlattr>.xmlns:wsdl", "http://www.onvif.org/ver10/deviceIO/wsdl");
			pt.put("soap:Envelope.<xmlattr>.xmlns:sch", "http://www.onvif.org/ver10/schema");
		}

		static void AddMediaHeader(boost::property_tree::ptree &pt)
		{
			pt.put("soap:Envelope.<xmlattr>.xmlns:soap", "http://www.w3.org/2003/05/soap-envelope");
			pt.put("soap:Envelope.<xmlattr>.xmlns:trt", "http://www.onvif.org/ver10/media/wsdl");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tt", "http://www.onvif.org/ver10/schema");
		}

		static void AddMedia2Header(boost::property_tree::ptree &pt)
		{
			pt.put("soap:Envelope.<xmlattr>.xmlns:soap", "http://www.w3.org/2003/05/soap-envelope");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tr2", "http://www.onvif.org/ver20/media/wsdl");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tt", "http://www.onvif.org/ver10/schema");
		}

		static void AddPTZHeader(boost::property_tree::ptree &pt)
		{
			pt.put("soap:Envelope.<xmlattr>.xmlns:soap", "http://www.w3.org/2003/05/soap-envelope");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tptz", "http://www.onvif.org/ver20/ptz/wsdl");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tt", "http://www.onvif.org/ver10/schema");
		}

		static void AddImagingHeader(boost::property_tree::ptree &pt)
		{
			pt.put("soap:Envelope.<xmlattr>.xmlns:soap", "http://www.w3.org/2003/05/soap-envelope");
			pt.put("soap:Envelope.<xmlattr>.xmlns:timg", "http://www.onvif.org/ver20/imaging/wsdl");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tt", "http://www.onvif.org/ver10/schema");
		}

		static void AddAnalyticsHeader(boost::property_tree::ptree &pt)
		{
			pt.put("soap:Envelope.<xmlattr>.xmlns:soap", "http://www.w3.org/2003/05/soap-envelope");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tan", "http://www.onvif.org/ver20/analytics/wsdl");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tt", "http://www.onvif.org/ver10/schema");
		}

		static void AddEventHeader(boost::property_tree::ptree &pt)
		{
			pt.put("soap:Envelope.<xmlattr>.xmlns:soap", "http://www.w3.org/2003/05/soap-envelope");
			pt.put("soap:Envelope.<xmlattr>.xmlns:xsi", "http://www.w3.org/2001/XMLSchema");
			pt.put("soap:Envelope.<xmlattr>.xmlns:xs", "http://www.w3.org/2001/XMLSchema-instance");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tev", "http://www.onvif.org/ver10/events/wsdl");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tt", "http://www.onvif.org/ver10/schema");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tds", "http://www.onvif.org/ver10/device/wsdl");
			pt.put("soap:Envelope.<xmlattr>.xmlns:wsa", "http://www.w3.org/2005/08/addressing");
			pt.put("soap:Envelope.<xmlattr>.xmlns:wsnt", "http://docs.oasis-open.org/wsn/b-2");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tns1", "http://www.onvif.org/ver10/topics");
			pt.put("soap:Envelope.<xmlattr>.xmlns:ter", "http://www.onvif.org/ver10/error");
			pt.put("soap:Envelope.<xmlattr>.xmlns:tr2", "http://www.onvif.org/ver20/media/wsdl");
		}

		static std::string GetDeviceNodeKey(std::string interface)
		{
			return "soap:Envelope.soap:Body.tds:" + interface;
		}

		static std::string GetDeviceIoNodeKey(std::string interface)
		{
			return "soap:Envelope.soap:Body.wsdl:" + interface;
		}

		static std::string GetImagingNodeKey(std::string interface, std::string node)
		{
			return "soap:Envelope.soap:Body.timg:" + interface + "." + node;
		}

		static std::string GetAnalyticsNodeKey(std::string interface, std::string node)
		{
			return "soap:Envelope.soap:Body.tan:" + interface + "." + node;
		}

		static std::string GetEventNodeKey(std::string interface)
		{
			return "soap:Envelope.soap:Body.tev:" + interface;
		}

		static void GenerateUsernameTokenInfo(const DevInfo_s &dev, boost::property_tree::ptree &pt, std::string interface)
		{
			if (!dev.wsse_auth)
			{
				return;
			}

			Wsse_s userInfo(dev.user, dev.passwd, dev.timeDiff, interface);
			userInfo.generate_parts(true);
			// pt.put("soap:Envelope.<xmlattr>.xmlns:soap", "http://www.w3.org/2003/05/soap-envelope");
			pt.put("soap:Envelope.<xmlattr>.xmlns:wsse", "http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-secext-1.0.xsd");
			pt.put("soap:Envelope.<xmlattr>.xmlns:wsu", "http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-utility-1.0.xsd");

			pt.put("soap:Envelope.soap:Header.wsse:Security.<xmlattr>.soap:mustUnderstand", "true");
			pt.put("soap:Envelope.soap:Header.wsse:Security.wsse:UsernameToken.wsse:Username", dev.user);
			pt.put("soap:Envelope.soap:Header.wsse:Security.wsse:UsernameToken.wsse:Password.<xmlattr>.Type", "http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-username-token-profile-1.0#PasswordDigest");
			pt.put("soap:Envelope.soap:Header.wsse:Security.wsse:UsernameToken.wsse:Password", userInfo.get_pass());

			pt.put("soap:Envelope.soap:Header.wsse:Security.wsse:UsernameToken.wsse:Nonce", userInfo.get_nonce());
			pt.put("soap:Envelope.soap:Header.wsse:Security.wsse:UsernameToken.wsse:Nonce.<xmlattr>.EncodingType", "http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-soap-message-security-1.0#Base64Binary");
			pt.put("soap:Envelope.soap:Header.wsse:Security.wsse:UsernameToken.wsu:Created", userInfo.get_created());
		}

		std::string GenerateDeviceGeneralXml(const DevInfo_s &dev, std::string interface)
		{
			boost::property_tree::ptree pt;
			AddDeviceHeader(pt);

			GenerateUsernameTokenInfo(dev, pt, interface);

			pt.put(GetDeviceNodeKey(interface), std::string());

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateDiscoveryXml()
		{
			boost::property_tree::ptree pt;
			pt.put("Envelope.<xmlattr>.xmlns:dn", "http://www.onvif.org/ver10/network/wsdl");
			pt.put("Envelope.<xmlattr>.xmlns:tds", "http://www.onvif.org/ver10/device/wsdl");
			pt.put("Envelope.<xmlattr>.xmlns", "http://www.w3.org/2003/05/soap-envelope");

			boost::uuids::uuid temp = boost::uuids::random_generator()();
			std::string uuid = "uuid:" + boost::uuids::to_string(temp);
			pt.put("Envelope.Header.wsa:MessageID", uuid);
			pt.put("Envelope.Header.wsa:MessageID.<xmlattr>.xmlns:wsa", "http://schemas.xmlsoap.org/ws/2004/08/addressing");

			pt.put("Envelope.Header.wsa:To", "urn:schemas-xmlsoap-org:ws:2005:04:discovery");
			pt.put("Envelope.Header.wsa:To.<xmlattr>.xmlns:wsa", "http://schemas.xmlsoap.org/ws/2004/08/addressing");

			pt.put("Envelope.Header.wsa:Action", "http://schemas.xmlsoap.org/ws/2005/04/discovery/Probe");
			pt.put("Envelope.Header.wsa:Action.<xmlattr>.xmlns:wsa", "http://schemas.xmlsoap.org/ws/2004/08/addressing");

			pt.put("Envelope.Body.Probe.Types", "dn:NetworkVideoTransmitter");
			// pt.put("Envelope.Body.Probe.Types", "tds:Device");
			pt.put("Envelope.Body.Probe.<xmlattr>.xmlns:xsi", "http://www.w3.org/2001/XMLSchema-instance");
			pt.put("Envelope.Body.Probe.<xmlattr>.xmlns:xsd", "http://www.w3.org/2001/XMLSchema");
			pt.put("Envelope.Body.Probe.<xmlattr>.xmlns", "http://schemas.xmlsoap.org/ws/2005/04/discovery");

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetServicesXml(bool includeCapability = false)
		{
			boost::property_tree::ptree pt;
			AddDeviceHeader(pt);

			std::string incCap = BoolToString(includeCapability);
			pt.put("soap:Envelope.soap:Body.tds:GetServices.tds:IncludeCapability", incCap);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetNetworkInterfacesXml(const DevInfo_s &dev, const NetworkInterfacesReq_s &networkInterfacesReq)
		{
			boost::property_tree::ptree pt;
			AddDeviceHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "SetNetworkInterfaces");
			pt.put(GetDeviceNodeKey("SetNetworkInterfaces"), std::string());
			pt.put("soap:Envelope.soap:Body.tds:SetNetworkInterfaces.tds:InterfaceToken", networkInterfacesReq.interfaceToken);

			std::string networkInterface = "soap:Envelope.soap:Body.tds:SetNetworkInterfaces.tds:NetworkInterface.";
			pt.put(networkInterface + "tt:Enabled", BoolToString(networkInterfacesReq.networkInterface->enabled));

			if (networkInterfacesReq.networkInterface->mtu > 0)
			{
				std::string mtu = std::to_string(networkInterfacesReq.networkInterface->mtu);
				pt.put(networkInterface + "tt:MTU", mtu);
			}

			if (networkInterfacesReq.networkInterface->link != nullptr)
			{
				pt.put(networkInterface + "tt:Link.tt:AutoNegotiation", BoolToString(networkInterfacesReq.networkInterface->link->autoNegotiation));
				std::string speed = std::to_string(networkInterfacesReq.networkInterface->link->speed);
				pt.put(networkInterface + "tt:Link.tt:Speed", speed);
				pt.put(networkInterface + "tt:Link.tt:Duplex", EnumDuplexToString(networkInterfacesReq.networkInterface->link->duplex));
			}

			if (networkInterfacesReq.networkInterface->ipv4 != nullptr)
			{
				pt.put(networkInterface + "tt:IPv4.tt:Enabled", BoolToString(networkInterfacesReq.networkInterface->ipv4->enabled));
				pt.put(networkInterface + "tt:IPv4.tt:DHCP", BoolToString(networkInterfacesReq.networkInterface->ipv4->dhcp));
				if (networkInterfacesReq.networkInterface->ipv4->manual != nullptr)
				{
					pt.put(networkInterface + "tt:IPv4.tt:Manual.tt:Address", networkInterfacesReq.networkInterface->ipv4->manual->address);
					std::string length = std::to_string(networkInterfacesReq.networkInterface->ipv4->manual->prefixLength);
					pt.put(networkInterface + "tt:IPv4.tt:Manual.tt:PrefixLength", length);
				}
			}

			if (networkInterfacesReq.networkInterface->ipv6 != nullptr)
			{
				pt.put(networkInterface + "tt:IPv6.tt:Enabled", BoolToString(networkInterfacesReq.networkInterface->ipv6->enabled));
				pt.put(networkInterface + "tt:IPv6.tt:AcceptRouterAdvert", BoolToString(networkInterfacesReq.networkInterface->ipv6->acceptRouterAdvert));
				pt.put(networkInterface + "tt:IPv6.tt:DHCP", EnumIPv6DHCPConfigurationToString(networkInterfacesReq.networkInterface->ipv6->dhcp));
				if (networkInterfacesReq.networkInterface->ipv6->manual != nullptr)
				{
					pt.put(networkInterface + "tt:IPv6.tt:Manual.tt:Address", networkInterfacesReq.networkInterface->ipv6->manual->address);
					std::string length = std::to_string(networkInterfacesReq.networkInterface->ipv6->manual->prefixLength);
					pt.put(networkInterface + "tt:IPv6.tt:Manual.tt:PrefixLength", length);
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetNetworkProtocolsXml(const DevInfo_s &dev, const std::vector<NetworkProtocol_s> &networkProtocols)
		{
			boost::property_tree::ptree pt;
			AddDeviceHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "SetNetworkProtocols");
			pt.put(GetDeviceNodeKey("SetNetworkProtocols"), std::string());

			for (std::size_t i = 0; i < networkProtocols.size(); i++)
			{
				boost::property_tree::ptree networkProtocol;
				std::string name = EnumNetworkProtocolTypeToString(networkProtocols[i].name);
				networkProtocol.put("tt:Name", name);
				std::string enabled = BoolToString(networkProtocols[i].enabled);
				networkProtocol.put("tt:Enabled", enabled);

				for (std::size_t index = 0; index < networkProtocols[i].port.size(); index++)
				{
					boost::property_tree::ptree portNode;
					std::string port = std::to_string(networkProtocols[i].port[index]);
					portNode.put("", port);
					networkProtocol.add_child("tt:Port", portNode);
				}

				pt.add_child("soap:Envelope.soap:Body.tds:SetNetworkProtocols.tds:NetworkProtocols", networkProtocol);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateOperateUsersXml(const DevInfo_s &dev, const std::vector<UserInfo_s> &userInfos, std::string interface)
		{
			boost::property_tree::ptree pt;
			AddDeviceHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, interface);
			pt.put(GetDeviceNodeKey(interface), std::string());

			for (std::size_t i = 0; i < userInfos.size(); i++)
			{
				boost::property_tree::ptree user;
				user.put("tt:Username", userInfos[i].name);
				user.put("tt:Password", userInfos[i].password);

				std::string userLevel = EnumUserLevelToString(userInfos[i].userLevel);
				user.put("tt:UserLevel", userLevel);

				pt.add_child("soap:Envelope.soap:Body.tds:" + interface + ".tds:User", user);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateDeleteUsersXml(const DevInfo_s &dev, const std::vector<std::string> &deleteUsers)
		{
			boost::property_tree::ptree pt;
			AddDeviceHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "DeleteUsers");
			pt.put(GetDeviceNodeKey("DeleteUsers"), std::string());

			for (std::size_t i = 0; i < deleteUsers.size(); i++)
			{
				boost::property_tree::ptree user;
				user.put(std::string(), deleteUsers[i]);

				pt.add_child("soap:Envelope.soap:Body.tds:DeleteUsers.tds:Username", user);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetNetworkDefaultGatewayXml(const DevInfo_s &dev, const NetworkDefaultGateway_s &networkDefaultGateway)
		{
			boost::property_tree::ptree pt;
			AddDeviceHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "SetNetworkDefaultGateway");
			pt.put(GetDeviceNodeKey("SetNetworkDefaultGateway"), std::string());

			for (std::size_t i = 0; i < networkDefaultGateway.ipv4Address.size(); i++)
			{
				boost::property_tree::ptree address;
				address.put(std::string(), networkDefaultGateway.ipv4Address[i]);

				pt.add_child("soap:Envelope.soap:Body.tds:SetNetworkDefaultGateway.tds:IPv4Address", address);
			}

			for (std::size_t i = 0; i < networkDefaultGateway.ipv6Address.size(); i++)
			{
				boost::property_tree::ptree address;
				address.put(std::string(), networkDefaultGateway.ipv6Address[i]);

				pt.add_child("soap:Envelope.soap:Body.tds:SetNetworkDefaultGateway.tds:IPv6Address", address);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetDnsXml(const DevInfo_s &dev, const DnsInformation_s &dnsInformation)
		{
			boost::property_tree::ptree pt;
			AddDeviceHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "SetDNS");
			// pt.put(GetDeviceNodeKey("SetDNS"), std::string());
			pt.put("soap:Envelope.soap:Body.tds:SetDNS.tds:FromDHCP", BoolToString(dnsInformation.fromDhcp));

			for (std::size_t i = 0; i < dnsInformation.searchDomain.size(); i++)
			{
				boost::property_tree::ptree searchDomain;
				searchDomain.put(std::string(), dnsInformation.searchDomain[i]);

				pt.add_child("soap:Envelope.soap:Body.tds:SetDNS.tds:SearchDomain", searchDomain);
			}

			for (std::size_t i = 0; i < dnsInformation.dnsManual.size(); i++)
			{
				boost::property_tree::ptree dnsManual;
				if (dnsInformation.dnsManual[i].type == IPTypeIPv4)
				{
					dnsManual.put("tt:Type", "IPv4");
					dnsManual.put("tt:IPv4Address", dnsInformation.dnsManual[i].ipv4Address);
				}
				else
				{
					dnsManual.put("tt:Type", "IPv6");
					dnsManual.put("tt:IPv6Address", dnsInformation.dnsManual[i].ipv6Address);
				}

				pt.add_child("soap:Envelope.soap:Body.tds:SetDNS.tds:DNSManual", dnsManual);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetSystemDateAndTimeXml(const DevInfo_s &dev, const SystemDateTime_s &systemDateTime)
		{
			boost::property_tree::ptree pt;
			AddDeviceHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "SetSystemDateAndTime");
			// pt.put(GetDeviceNodeKey("SetSystemDateAndTime"), std::string());

			std::string nodeName = "soap:Envelope.soap:Body.tds:SetSystemDateAndTime";
			pt.put(nodeName + ".tds:DateTimeType", EnumDateTimeTypeToString(systemDateTime.dateTimeType));
			pt.put(nodeName + ".tds:DaylightSavings", BoolToString(systemDateTime.daylightSavings));

			if (systemDateTime.timeZone != nullptr)
			{
				pt.put(nodeName + ".tds:TimeZone.tt:TZ", systemDateTime.timeZone->tz);
			}

			if (systemDateTime.utcDateTime != NULL)
			{
				std::string year = std::to_string(systemDateTime.utcDateTime->date.year);
				std::string month = std::to_string(systemDateTime.utcDateTime->date.month);
				std::string day = std::to_string(systemDateTime.utcDateTime->date.day);

				pt.put(nodeName + ".tds:UTCDateTime.tt:Date.tt:Year", year);
				pt.put(nodeName + ".tds:UTCDateTime.tt:Date.tt:Month", month);
				pt.put(nodeName + ".tds:UTCDateTime.tt:Date.tt:Day", day);

				std::string hour = std::to_string(systemDateTime.utcDateTime->time.hour);
				std::string minute = std::to_string(systemDateTime.utcDateTime->time.minute);
				std::string second = std::to_string(systemDateTime.utcDateTime->time.second);

				pt.put(nodeName + ".tds:UTCDateTime.tt:Time.tt:Hour", hour);
				pt.put(nodeName + ".tds:UTCDateTime.tt:Time.tt:Minute", minute);
				pt.put(nodeName + ".tds:UTCDateTime.tt:Time.tt:Second", second);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetSystemFactoryDefaultXml(const DevInfo_s &dev, enum FactoryDefaultType_e factoryDefault)
		{
			boost::property_tree::ptree pt;
			AddDeviceHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "SetSystemFactoryDefault");
			// pt.put(GetDeviceNodeKey("SetSystemFactoryDefault"), std::string());
			pt.put("soap:Envelope.soap:Body.tds:SetSystemFactoryDefault.tds:FactoryDefault", EnumFactoryDefaultTypeToString(factoryDefault));

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateDeviceIoGeneralXml(const DevInfo_s &dev, std::string interface)
		{
			boost::property_tree::ptree pt;
			AddDeviceIoHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, interface);
			pt.put(GetDeviceIoNodeKey(interface), std::string());

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetDigitalInputConfigurationsXml(const DevInfo_s &dev, const std::vector<DigitalInputs_s> &confs)
		{
			boost::property_tree::ptree pt;
			AddDeviceIoHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "SetDigitalInputConfigurations");
			if (confs.size() == 0)
			{
				pt.put(GetDeviceIoNodeKey("SetDigitalInputConfigurations"), std::string());
			}

			for (size_t i = 0; i < confs.size(); i++)
			{
				boost::property_tree::ptree confNode;
				confNode.put("<xmlattr>.token", confs[i].token);
				std::string state = EnumRelayIdleStateToString(confs[i].state);
				confNode.put("<xmlattr>.IdleState", state);

				pt.add_child("soap:Envelope.soap:Body.wsdl:SetDigitalInputConfigurations.wsdl:DigitalInputs", confNode);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetRelayOutputStateXml(const DevInfo_s &dev, const SetRelayOutputState_s &setRelayOutputState)
		{
			boost::property_tree::ptree pt;
			AddDeviceIoHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "SetRelayOutputState");

			pt.put("soap:Envelope.soap:Body.wsdl:SetRelayOutputState.wsdl:RelayOutputToken", setRelayOutputState.relayOutputToken);
			pt.put("soap:Envelope.soap:Body.wsdl:SetRelayOutputState.wsdl:LogicalState", EnumRelayLogicalStateToString(setRelayOutputState.logicalState));

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetRelayOutputSettingsXml(const DevInfo_s &dev, const RelayOutput_s &relayOutput)
		{
			boost::property_tree::ptree pt;
			AddDeviceIoHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "SetRelayOutputSettings");

			std::string nodeName = "soap:Envelope.soap:Body.wsdl:SetRelayOutputSettings.wsdl:RelayOutput";
			pt.put(nodeName + ".<xmlattr>.token", relayOutput.relayOutputToken);
			pt.put(nodeName + ".sch:Properties.sch:Mode", EnumRelayModeToString(relayOutput.relayOutputSettings.mode));
			pt.put(nodeName + ".sch:Properties.sch:DelayTime", relayOutput.relayOutputSettings.delayTime);
			pt.put(nodeName + ".sch:Properties.sch:IdleState", EnumRelayIdleStateToString(relayOutput.relayOutputSettings.idleState));

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateMediaGeneralXml(const DevInfo_s &dev, std::string interface)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, interface);

			std::string node = "soap:Envelope.soap:Body.trt:" + interface;
			pt.put(node, std::string());

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMediaStreamUriXml(const DevInfo_s &dev, const GetStreamUri_s &getStreamUriInfo)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetStreamUri");

			pt.put("soap:Envelope.soap:Body.trt:GetStreamUri.trt:ProfileToken", getStreamUriInfo.token);
			pt.put("soap:Envelope.soap:Body.trt:GetStreamUri.trt:StreamSetup.tt:Stream", EnumStreamTypeToString(getStreamUriInfo.type));
			pt.put("soap:Envelope.soap:Body.trt:GetStreamUri.trt:StreamSetup.tt:Transport.tt:Protocol", EnumTransportProtocolToString(getStreamUriInfo.protocol));

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMediaVideoEncConfXml(const DevInfo_s &dev, std::string token)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetVideoEncoderConfiguration");

			pt.put("soap:Envelope.soap:Body.trt:GetVideoEncoderConfiguration.trt:ConfigurationToken", token);
			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMediaVideoEncConfsXml(const DevInfo_s &dev)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetVideoEncoderConfigurations");

			pt.put("soap:Envelope.soap:Body.trt:GetVideoEncoderConfigurations", std::string());
			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetMediaVideoEncConfXml(const DevInfo_s &dev, const VideoEncConf_s &vEncConf)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:SetVideoEncoderConfiguration");

			std::string nodeName = "soap:Envelope.soap:Body.trt:SetVideoEncoderConfiguration.trt:Configuration";

			pt.put(nodeName + ".<xmlattr>.token", vEncConf.token);
			pt.put(nodeName + ".tt:Name", vEncConf.name);
			pt.put(nodeName + ".tt:UseCount", std::to_string(vEncConf.useCount));
			// pt.put(nodeName + ".tt:GuaranteedFrameRate", BoolToString(vEncConf.guaranteedFrameRate));
			pt.put(nodeName + ".tt:Quality", FloatToString(vEncConf.quality));

			std::string encoder = EnumVideoEncodingToString(vEncConf.videoEncoding);
			pt.put(nodeName + ".tt:Encoding", encoder);

			pt.put(nodeName + ".tt:Resolution.tt:Width", std::to_string((vEncConf.resolution.width)));
			pt.put(nodeName + ".tt:Resolution.tt:Height", std::to_string((vEncConf.resolution.height)));

			if (vEncConf.rateControl != nullptr)
			{
				pt.put(nodeName + ".tt:RateControl.tt:EncodingInterval", std::to_string(vEncConf.rateControl->encodingInterval));
				pt.put(nodeName + ".tt:RateControl.tt:FrameRateLimit", FloatToString(vEncConf.rateControl->frameRateLimit));
				pt.put(nodeName + ".tt:RateControl.tt:BitrateLimit", std::to_string(vEncConf.rateControl->bitrateLimit));
			}

			if (vEncConf.mpeg4 != nullptr)
			{
				if (vEncConf.mpeg4->govLength > 0)
				{
					pt.put(nodeName + ".tt:MPEG4.tt:GovLength", std::to_string(vEncConf.mpeg4->govLength));
				}

				pt.put(nodeName + ".tt:MPEG4.tt:Mpeg4Profile", EnumMpeg4ProfileToString(vEncConf.mpeg4->mpeg4Profile));
			}

			if (vEncConf.h264 != nullptr)
			{
				pt.put(nodeName + ".tt:H264.tt:GovLength", std::to_string(vEncConf.h264->govLength));
				pt.put(nodeName + ".tt:H264.tt:H264Profile", EnumH264ProfileToString(vEncConf.h264->h264Profile));
			}

			if (vEncConf.multicast != nullptr)
			{
				pt.put(nodeName + ".tt:Multicast.tt:Port", std::to_string(vEncConf.multicast->port));
				pt.put(nodeName + ".tt:Multicast.tt:TTL", std::to_string(vEncConf.multicast->ttl));
				pt.put(nodeName + ".tt:Multicast.tt:AutoStart", BoolToString(vEncConf.multicast->autoStart));

				pt.put(nodeName + ".tt:Multicast.tt:Address.tt:Type", EnumIpTypeToString(vEncConf.multicast->address.type));

				if (!vEncConf.multicast->address.ipv4Address.empty())
				{
					pt.put(nodeName + ".tt:Multicast.tt:Address.tt:IPv4Address", vEncConf.multicast->address.ipv4Address);
				}

				if (!vEncConf.multicast->address.ipv6Address.empty())
				{
					pt.put(nodeName + ".tt:Multicast.tt:Address.tt:IPv6Address", vEncConf.multicast->address.ipv6Address);
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GetMediaAudioEncoderConfigurationsXml(const DevInfo_s &dev)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetAudioEncoderConfigurations");

			pt.put("soap:Envelope.soap:Body.trt:GetAudioEncoderConfigurations", std::string());

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMediaAudioEncConfXml(const DevInfo_s &dev, std::string token)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetAudioEncoderConfiguration");

			pt.put("soap:Envelope.soap:Body.trt:GetAudioEncoderConfiguration.trt:ConfigurationToken", token);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetMediaAudioEncConfXml(const DevInfo_s &dev, AudioEncConf_s aEncConf)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:SetAudioEncoderConfiguration");

			std::string nodeName = "soap:Envelope.soap:Body.trt:SetAudioEncoderConfiguration.trt:Configuration";
			pt.put(nodeName + ".<xmlattr>.token", aEncConf.token);
			pt.put(nodeName + ".tt:Name", aEncConf.name);

			std::string useCount = std::to_string(aEncConf.useCount);
			pt.put(nodeName + ".tt:UseCount", useCount);

			std::string encoding = EnumAudioEncodingToString(aEncConf.encoding);
			pt.put(nodeName + ".tt:Encoding", encoding);

			std::string bitrate = std::to_string(aEncConf.bitrate);
			pt.put(nodeName + ".tt:Bitrate", bitrate);

			std::string sampleRate = std::to_string(aEncConf.sampleRate);
			pt.put(nodeName + ".tt:SampleRate", sampleRate);

			if (aEncConf.multicast != nullptr)
			{
				pt.put(nodeName + ".tt:Multicast.tt:Port", std::to_string(aEncConf.multicast->port));
				pt.put(nodeName + ".tt:Multicast.tt:TTL", std::to_string(aEncConf.multicast->ttl));
				pt.put(nodeName + ".tt:Multicast.tt:AutoStart", BoolToString(aEncConf.multicast->autoStart));

				pt.put(nodeName + ".tt:Multicast.tt:Address.tt:Type", EnumIpTypeToString(aEncConf.multicast->address.type));

				if (!aEncConf.multicast->address.ipv4Address.empty())
				{
					pt.put(nodeName + ".tt:Multicast.tt:Address.tt:IPv4Address", aEncConf.multicast->address.ipv4Address);
				}

				if (!aEncConf.multicast->address.ipv6Address.empty())
				{
					pt.put(nodeName + ".tt:Multicast.tt:Address.tt:IPv6Address", aEncConf.multicast->address.ipv6Address);
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMediaVideoEncConfOptsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetVideoEncoderConfigurationOptions");

			pt.put("soap:Envelope.soap:Body.trt:GetVideoEncoderConfigurationOptions", std::string());

			if (!tokenInfo.confToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.trt:GetVideoEncoderConfigurationOptions.trt:ConfigurationToken", tokenInfo.confToken);
			}

			if (!tokenInfo.profileToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.trt:GetVideoEncoderConfigurationOptions.trt:ProfileToken", tokenInfo.profileToken);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMediaAudioEncConfOptionsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetAudioEncoderConfigurationOptions");

			pt.put("soap:Envelope.soap:Body.trt:GetAudioEncoderConfigurationOptions", std::string());

			if (!tokenInfo.confToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.trt:GetAudioEncoderConfigurationOptions.trt:ConfigurationToken", tokenInfo.confToken);
			}

			if (!tokenInfo.profileToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.trt:GetAudioEncoderConfigurationOptions.trt:ProfileToken", tokenInfo.profileToken);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetVideoSourceConfOptsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetVideoSourceConfigurationOptions");

			pt.put("soap:Envelope.soap:Body.trt:GetVideoSourceConfigurationOptions", std::string());

			if (!tokenInfo.confToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.trt:GetVideoSourceConfigurationOptions.trt:ConfigurationToken", tokenInfo.confToken);
			}

			if (!tokenInfo.profileToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.trt:GetVideoSourceConfigurationOptions.trt:ProfileToken", tokenInfo.profileToken);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetMediaVideoSourceConfigurationXml(const DevInfo_s &dev, VideoSourceConf_s vSrcConf)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:SetVideoSourceConfiguration");

			pt.put("soap:Envelope.soap:Body.trt:SetVideoSourceConfiguration.trt:Configuration.<xmlattr>.token", vSrcConf.token);
			pt.put("soap:Envelope.soap:Body.trt:SetVideoSourceConfiguration.trt:Configuration.tt:Name", vSrcConf.name);
			pt.put("soap:Envelope.soap:Body.trt:SetVideoSourceConfiguration.trt:Configuration.tt:SourceToken", vSrcConf.sourceToken);

			std::string useCount = std::to_string(vSrcConf.useCount);
			pt.put("soap:Envelope.soap:Body.trt:SetVideoSourceConfiguration.trt:Configuration.tt:UseCount", useCount);

			std::string forcePersistence = BoolToString(vSrcConf.forcePersistence);
			pt.put("soap:Envelope.soap:Body.trt:SetVideoSourceConfiguration.trt:ForcePersistence", forcePersistence);

			pt.put("soap:Envelope.soap:Body.trt:SetVideoSourceConfiguration.trt:Configuration.tt:Bounds.<xmlattr>.x", vSrcConf.bounds.x);
			pt.put("soap:Envelope.soap:Body.trt:SetVideoSourceConfiguration.trt:Configuration.tt:Bounds.<xmlattr>.y", vSrcConf.bounds.y);
			pt.put("soap:Envelope.soap:Body.trt:SetVideoSourceConfiguration.trt:Configuration.tt:Bounds.<xmlattr>.width", vSrcConf.bounds.width);
			pt.put("soap:Envelope.soap:Body.trt:SetVideoSourceConfiguration.trt:Configuration.tt:Bounds.<xmlattr>.height", vSrcConf.bounds.height);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateCreateOSDXml(const DevInfo_s &dev, OsdConfiguration_s osdConf, std::string interface)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, interface);

			std::string nodeName = "soap:Envelope.soap:Body.trt:" + interface + ".trt:OSD";
			pt.put(nodeName + ".<xmlattr>.token", osdConf.token);
			pt.put(nodeName + ".tt:VideoSourceConfigurationToken", osdConf.vSourceConfToken);
			pt.put(nodeName + ".tt:Type", EnumOSDTypeToString(osdConf.type));
			pt.put(nodeName + ".tt:Position.tt:Type", osdConf.position.type);

			if (osdConf.position.pos.size() > 0)
			{
				pt.put(nodeName + ".tt:Position.tt:Pos.<xmlattr>.x", osdConf.position.pos[0].x);
				pt.put(nodeName + ".tt:Position.tt:Pos.<xmlattr>.y", osdConf.position.pos[0].y);
			}

			if (osdConf.textString != nullptr)
			{
				std::string isPersistentText = BoolToString(osdConf.textString->isPersistentText);
				pt.put(nodeName + ".tt:TextString.<xmlattr>.IsPersistentText", isPersistentText);
				pt.put(nodeName + ".tt:TextString.tt:Type", osdConf.textString->type);

				if (!osdConf.textString->dateFormat.empty())
				{
					pt.put(nodeName + ".tt:TextString.tt:DateFormat", osdConf.textString->dateFormat);
				}

				if (!osdConf.textString->timeFormat.empty())
				{
					pt.put(nodeName + ".tt:TextString.tt:TimeFormat", osdConf.textString->timeFormat);
				}

				if (!osdConf.textString->plainText.empty())
				{
					pt.put(nodeName + ".tt:TextString.tt:PlainText", osdConf.textString->plainText);
				}

				if (osdConf.textString->fontSize > 0)
				{
					std::string fontSize = std::to_string(osdConf.textString->fontSize);
					pt.put(nodeName + ".tt:TextString.tt:FontSize", fontSize);
				}

				if (osdConf.textString->fontColor != nullptr)
				{
					if (osdConf.textString->fontColor->transparent > 0)
					{
						std::string transparent = std::to_string(osdConf.textString->fontColor->transparent);
						pt.put(nodeName + ".tt:TextString.tt:FontColor.<xmlattr>.Transparent", transparent);
					}

					std::string x = FloatToString(osdConf.textString->fontColor->x);
					pt.put(nodeName + ".tt:TextString.tt:FontColor.tt:Color.<xmlattr>.X", x);

					std::string y = FloatToString(osdConf.textString->fontColor->y);
					pt.put(nodeName + ".tt:TextString.tt:FontColor.tt:Color.<xmlattr>.Y", y);

					std::string z = FloatToString(osdConf.textString->fontColor->z);
					pt.put(nodeName + ".tt:TextString.tt:FontColor.tt:Color.<xmlattr>.Z", z);

					if (!osdConf.textString->fontColor->colorspace.empty())
					{
						pt.put(nodeName + ".tt:TextString.tt:FontColor.tt:Color.<xmlattr>.Colorspace", osdConf.textString->fontColor->colorspace);
					}
					else
					{
						pt.put(nodeName + ".tt:TextString.tt:FontColor.tt:Color.<xmlattr>.Colorspace", "http://www.onvif.org/ver10/colorspace/YCbCr");
					}
				}

				if (osdConf.textString->backgroundColor != nullptr)
				{
					if (osdConf.textString->backgroundColor->transparent > 0)
					{
						std::string transparent = std::to_string(osdConf.textString->backgroundColor->transparent);
						pt.put(nodeName + ".tt:TextString.tt:BackgroundColor.<xmlattr>.Transparent", transparent);
					}

					std::string x = FloatToString(osdConf.textString->backgroundColor->x);
					pt.put(nodeName + ".tt:TextString.tt:BackgroundColor.tt:Color.<xmlattr>.X", x);

					std::string y = FloatToString(osdConf.textString->backgroundColor->y);
					pt.put(nodeName + ".tt:TextString.tt:BackgroundColor.tt:Color.<xmlattr>.Y", y);

					std::string z = FloatToString(osdConf.textString->backgroundColor->z);
					pt.put(nodeName + ".tt:TextString.tt:BackgroundColor.tt:Color.<xmlattr>.Z", z);

					if (!osdConf.textString->backgroundColor->colorspace.empty())
					{
						pt.put(nodeName + ".tt:TextString.tt:BackgroundColor.tt:Color.<xmlattr>.Colorspace", osdConf.textString->backgroundColor->colorspace);
					}
					else
					{
						pt.put(nodeName + ".tt:TextString.tt:BackgroundColor.tt:Color.<xmlattr>.Colorspace", "http://www.onvif.org/ver10/colorspace/YCbCr");
					}
				}
			}

			if (osdConf.image != nullptr)
			{
				pt.put(nodeName + ".tt:Image.tt:ImgPath", osdConf.image->imgPath);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetOSDXml(const DevInfo_s &dev, const std::string &osdToken)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetOSD");

			pt.put("soap:Envelope.soap:Body.trt:GetOSD.trt:OSDToken", osdToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetOSDsXml(const DevInfo_s &dev, const std::string &token)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetOSDs");

			pt.put("soap:Envelope.soap:Body.trt:GetOSDs", std::string());

			if (!token.empty())
			{
				pt.put("soap:Envelope.soap:Body.trt:GetOSDs.trt:ConfigurationToken", token);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateDeleteOSDXml(const DevInfo_s &dev, std::string osdToken)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:DeleteOSD");

			pt.put("soap:Envelope.soap:Body.tr2:DeleteOSD.tr2:OSDToken", osdToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetOSDOptionsXml(const DevInfo_s &dev, std::string token)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetOSDOptions");

			pt.put("soap:Envelope.soap:Body.trt:GetOSDOptions.trt:ConfigurationToken", token);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMediaSnapshotUriXml(const DevInfo_s &dev, const std::string &profileToken)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:GetSnapshotUri");

			pt.put("soap:Envelope.soap:Body.trt:GetSnapshotUri.trt:ProfileToken", profileToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetMediaSynchronizationPointXml(const DevInfo_s &dev, const std::string &profileToken)
		{
			boost::property_tree::ptree pt;
			AddMediaHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "trt:SetSynchronizationPoint");

			pt.put("soap:Envelope.soap:Body.trt:SetSynchronizationPoint.trt:ProfileToken", profileToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMedia2ProfilesXml(const DevInfo_s &dev, std::string token, std::string type)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetProfiles");

			pt.put("soap:Envelope.soap:Body.tr2:GetProfiles", std::string());

			if (!token.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetProfiles.tr2:Token", token);
			}

			if (!type.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetProfiles.tr2:Type", type);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMedia2VideoEncConfsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetVideoEncoderConfigurations");

			pt.put("soap:Envelope.soap:Body.tr2:GetVideoEncoderConfigurations", std::string());

			if (!tokenInfo.confToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetVideoEncoderConfigurations.tr2:ConfigurationToken", tokenInfo.confToken);
			}

			if (!tokenInfo.profileToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetVideoEncoderConfigurations.tr2:ProfileToken", tokenInfo.profileToken);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetMedia2VideoEncConfXml(const DevInfo_s &dev, VideoEnc2Conf_s vEncConf)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:SetVideoEncoderConfiguration");

			std::string nodeName = "soap:Envelope.soap:Body.tr2:SetVideoEncoderConfiguration.tr2:Configuration";
			pt.put(nodeName + ".<xmlattr>.token", vEncConf.token);
			if (vEncConf.govLength > 0)
			{
				pt.put(nodeName + ".<xmlattr>.GovLength", std::to_string(vEncConf.govLength));
			}
			if (!vEncConf.profile.empty())
			{
				pt.put(nodeName + ".<xmlattr>.Profile", vEncConf.profile);
			}

			pt.put(nodeName + ".tt:Name", vEncConf.name);
			pt.put(nodeName + ".tt:Encoding", vEncConf.encoding);
			pt.put(nodeName + ".tt:UseCount", std::to_string(vEncConf.useCount));
			pt.put(nodeName + ".tt:Quality", FloatToString(vEncConf.quality));
			// pt.put(nodeName + ".tt:GuaranteedFrameRate", BoolToString(vEncConf.guaranteedFrameRate));

			pt.put(nodeName + ".tt:Resolution.tt:Width", std::to_string((vEncConf.resolution.width)));
			pt.put(nodeName + ".tt:Resolution.tt:Height", std::to_string((vEncConf.resolution.height)));

			if (vEncConf.rateControl != nullptr)
			{
				pt.put(nodeName + ".tt:RateControl.<xmlattr>.ConstantBitRate", BoolToString(vEncConf.rateControl->constantBitRate));
				pt.put(nodeName + ".tt:RateControl.tt:FrameRateLimit", FloatToString(vEncConf.rateControl->frameRateLimit));
				pt.put(nodeName + ".tt:RateControl.tt:BitrateLimit", std::to_string(vEncConf.rateControl->bitrateLimit));
			}

			if (vEncConf.multicast != nullptr)
			{
				pt.put(nodeName + ".tt:Multicast.tt:Port", std::to_string(vEncConf.multicast->port));
				pt.put(nodeName + ".tt:Multicast.tt:TTL", std::to_string(vEncConf.multicast->ttl));
				pt.put(nodeName + ".tt:Multicast.tt:AutoStart", BoolToString(vEncConf.multicast->autoStart));

				pt.put(nodeName + ".tt:Multicast.tt:Address.tt:Type", EnumIpTypeToString(vEncConf.multicast->address.type));

				if (!vEncConf.multicast->address.ipv4Address.empty())
				{
					pt.put(nodeName + ".tt:Multicast.tt:Address.tt:IPv4Address", vEncConf.multicast->address.ipv4Address);
				}

				if (!vEncConf.multicast->address.ipv6Address.empty())
				{
					pt.put(nodeName + ".tt:Multicast.tt:Address.tt:IPv6Address", vEncConf.multicast->address.ipv6Address);
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMedia2AudioEncConfsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetAudioEncoderConfigurations");

			pt.put("soap:Envelope.soap:Body.tr2:GetAudioEncoderConfigurations", std::string());

			if (!tokenInfo.confToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetAudioEncoderConfigurations.tr2:ConfigurationToken", tokenInfo.confToken);
			}

			if (!tokenInfo.profileToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetAudioEncoderConfigurations.tr2:ProfileToken", tokenInfo.profileToken);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetMedia2AudioEncConfXml(const DevInfo_s &dev, AudioEncoder2Configuration_s aEncConf)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:SetAudioEncoderConfiguration");

			pt.put("soap:Envelope.soap:Body.tr2:SetAudioEncoderConfiguration.tr2:Configuration.<xmlattr>.token", aEncConf.token);
			pt.put("soap:Envelope.soap:Body.tr2:SetAudioEncoderConfiguration.tr2:Configuration.tt:Name", aEncConf.name);
			std::string useCount = std::to_string(aEncConf.useCount);
			pt.put("soap:Envelope.soap:Body.tr2:SetAudioEncoderConfiguration.tr2:Configuration.tt:UseCount", useCount);
			pt.put("soap:Envelope.soap:Body.tr2:SetAudioEncoderConfiguration.tr2:Configuration.tt:Encoding", aEncConf.encoding);

			std::string bitrate = std::to_string(aEncConf.bitrate);
			pt.put("soap:Envelope.soap:Body.tr2:SetAudioEncoderConfiguration.tr2:Configuration.tt:Bitrate", bitrate);

			std::string sampleRate = std::to_string(aEncConf.sampleRate);
			pt.put("soap:Envelope.soap:Body.tr2:SetAudioEncoderConfiguration.tr2:Configuration.tt:SampleRate", sampleRate);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateCreateMaskXml(const DevInfo_s &dev, const Mask_s &mask, std::string interface)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, interface);

			pt.put("soap:Envelope.soap:Body.tr2:" + interface + ".tr2:Mask.tr2:ConfigurationToken", mask.confToken);

			if (!mask.type.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:" + interface + ".tr2:Mask.tr2:Type", mask.type);
			}

			if (!mask.token.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:" + interface + ".tr2:Mask.<xmlattr>.token", mask.token);
			}

			std::string enabled = BoolToString(mask.enabled);
			pt.put("soap:Envelope.soap:Body.tr2:" + interface + ".tr2:Mask.tr2:Enabled", enabled);

			for (size_t i = 0; i < mask.polygon.size(); i++)
			{
				boost::property_tree::ptree polygonNode;
				polygonNode.put("<xmlattr>.x", FloatToString(mask.polygon[i].x));
				polygonNode.put("<xmlattr>.y", FloatToString(mask.polygon[i].y));

				pt.add_child("soap:Envelope.soap:Body.tr2:" + interface + ".tr2:Mask.tr2:Polygon.tt:Point", polygonNode);
			}

			if (mask.color != nullptr)
			{
				pt.put("soap:Envelope.soap:Body.tr2:" + interface + ".tr2:Mask.tr2:Color.<xmlattr>.X", FloatToString(mask.color->x));
				pt.put("soap:Envelope.soap:Body.tr2:" + interface + ".tr2:Mask.tr2:Color.<xmlattr>.Y", FloatToString(mask.color->y));
				pt.put("soap:Envelope.soap:Body.tr2:" + interface + ".tr2:Mask.tr2:Color.<xmlattr>.Z", FloatToString(mask.color->z));

				if (!mask.color->colorspace.empty())
				{
					pt.put("soap:Envelope.soap:Body.tr2:" + interface + ".tr2:Mask.tr2:Color.<xmlattr>.Colorspace", mask.color->colorspace);
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMasksXml(const DevInfo_s &dev, std::string token, std::string maskToken)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetMasks");

			pt.put("soap:Envelope.soap:Body.tr2:GetMasks", std::string());
			if (!token.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetMasks.tr2:ConfigurationToken", token);
			}
			else if (!maskToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetMasks.tr2:Token", maskToken);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateDeleteMaskXml(const DevInfo_s &dev, std::string maskToken)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:DeleteMask");

			pt.put("soap:Envelope.soap:Body.tr2:DeleteMask.tr2:Token", maskToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMaskOptionsXml(const DevInfo_s &dev, std::string token)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetMaskOptions");

			pt.put("soap:Envelope.soap:Body.tr2:GetMaskOptions.tr2:ConfigurationToken", token);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMedia2StreamUriXml(const DevInfo_s &dev, std::string protocol, std::string profileToken)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetStreamUri");

			pt.put("soap:Envelope.soap:Body.tr2:GetStreamUri.tr2:Protocol", protocol);
			pt.put("soap:Envelope.soap:Body.tr2:GetStreamUri.tr2:ProfileToken", profileToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMedia2SnapshotUriXml(const DevInfo_s &dev, std::string profileToken)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetSnapshotUri");

			pt.put("soap:Envelope.soap:Body.tr2:GetSnapshotUri.tr2:ProfileToken", profileToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMedia2VideoEncConfOptsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetVideoEncoderConfigurationOptions");

			pt.put("soap:Envelope.soap:Body.tr2:GetVideoEncoderConfigurationOptions", std::string());

			if (!tokenInfo.confToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetVideoEncoderConfigurationOptions.tr2:ConfigurationToken", tokenInfo.confToken);
			}

			if (!tokenInfo.profileToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetVideoEncoderConfigurationOptions.tr2:ProfileToken", tokenInfo.profileToken);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMedia2AudioEncConfOptionsXml(const DevInfo_s &dev, const EncoderConfigurations_s &aEncConfOptions)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetAudioEncoderConfigurationOptions");

			pt.put("soap:Envelope.soap:Body.tr2:GetAudioEncoderConfigurationOptions", std::string());

			if (!aEncConfOptions.confToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetAudioEncoderConfigurationOptions.tr2:ConfigurationToken", aEncConfOptions.confToken);
			}

			if (!aEncConfOptions.profileToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetAudioEncoderConfigurationOptions.tr2:ProfileToken", aEncConfOptions.profileToken);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetMedia2SynchronizationPointXml(const DevInfo_s &dev, const std::string &token)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:SetSynchronizationPoint");

			pt.put("soap:Envelope.soap:Body.tr2:SetSynchronizationPoint.tr2:ProfileToken", token);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMedia2ServiceCapabilitiesXml(const DevInfo_s &dev)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetServiceCapabilities");

			pt.put("soap:Envelope.soap:Body.tr2:GetServiceCapabilities", std::string());

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetMedia2VideoSourceConfsXml(const DevInfo_s &dev, const EncoderConfigurations_s &videoSourceConfigurations)
		{
			boost::property_tree::ptree pt;
			AddMedia2Header(pt);
			GenerateUsernameTokenInfo(dev, pt, "tr2:GetVideoSourceConfigurations");

			pt.put("soap:Envelope.soap:Body.tr2:GetVideoSourceConfigurations", std::string());

			if (!videoSourceConfigurations.confToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetVideoSourceConfigurations.tr2:ConfigurationToken", videoSourceConfigurations.confToken);
			}

			if (!videoSourceConfigurations.profileToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tr2:GetVideoSourceConfigurations.tr2:ProfileToken", videoSourceConfigurations.profileToken);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetNodeXml(const DevInfo_s &dev, std::string nodeToken)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:GetNode");

			pt.put("soap:Envelope.soap:Body.tptz:GetNode.tptz:NodeToken", nodeToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetNodesXml(const DevInfo_s &dev)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:GetNodes");

			pt.put("soap:Envelope.soap:Body.tptz:GetNodes", std::string());

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetPresetsXml(const DevInfo_s &dev, std::string profileToken)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:GetPresets");

			pt.put("soap:Envelope.soap:Body.tptz:GetPresets.tptz:ProfileToken", profileToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetCompatibleConfigurationsXml(const DevInfo_s &dev, std::string profileToken)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:GetCompatibleConfigurations");

			pt.put("soap:Envelope.soap:Body.tptz:GetCompatibleConfigurations.tptz:ProfileToken", profileToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetPresetXml(const DevInfo_s &dev, SetPreset_s preset)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:SetPreset");

			pt.put("soap:Envelope.soap:Body.tptz:SetPreset.tptz:ProfileToken", preset.profileToken);

			if (!preset.presetName.empty())
			{
				pt.put("soap:Envelope.soap:Body.tptz:SetPreset.tptz:PresetName", preset.presetName);
			}

			if (!preset.presetToken.empty())
			{
				pt.put("soap:Envelope.soap:Body.tptz:SetPreset.tptz:PresetToken", preset.presetToken);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateRemovePresetXml(const DevInfo_s &dev, std::string profileToken, std::string presetToken)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:RemovePreset");

			pt.put("soap:Envelope.soap:Body.tptz:RemovePreset.tptz:ProfileToken", profileToken);
			pt.put("soap:Envelope.soap:Body.tptz:RemovePreset.tptz:PresetToken", presetToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGotoPresetXml(const DevInfo_s &dev, GotoPreset_s preset)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:GotoPreset");

			pt.put("soap:Envelope.soap:Body.tptz:GotoPreset.tptz:ProfileToken", preset.profileToken);
			pt.put("soap:Envelope.soap:Body.tptz:GotoPreset.tptz:PresetToken", preset.presetToken);

			if (preset.speed != nullptr)
			{
				if (preset.speed->panTilt != nullptr)
				{
					pt.put("soap:Envelope.soap:Body.tptz:GotoPreset.tptz:Speed.tt:PanTilt.<xmlattr>.x", FloatToString(preset.speed->panTilt->x));
					pt.put("soap:Envelope.soap:Body.tptz:GotoPreset.tptz:Speed.tt:PanTilt.<xmlattr>.y", FloatToString(preset.speed->panTilt->y));
				}

				if (preset.speed->zoom != nullptr)
				{
					pt.put("soap:Envelope.soap:Body.tptz:GotoPreset.tptz:Speed.tt:Zoom.<xmlattr>.x", FloatToString(preset.speed->zoom->x));

					if (!preset.speed->zoom->space.empty())
					{
						pt.put("soap:Envelope.soap:Body.tptz:GotoPreset.tptz:Speed.tt:Zoom.<xmlattr>.space", preset.speed->zoom->space);
					}
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateStopPtzXml(const DevInfo_s &dev, std::string profileToken, bool pantilt, bool zoom)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:Stop");

			pt.put("soap:Envelope.soap:Body.tptz:Stop.tptz:ProfileToken", profileToken);
			pt.put("soap:Envelope.soap:Body.tptz:Stop.tptz:PanTilt", BoolToString(pantilt));
			pt.put("soap:Envelope.soap:Body.tptz:Stop.tptz:Zoom", BoolToString(zoom));

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GetStatusXml(const DevInfo_s &dev, std::string profileToken)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:GetStatus");

			pt.put("soap:Envelope.soap:Body.tptz:GetStatus.tptz:ProfileToken", profileToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGotoHomePositionXml(const DevInfo_s &dev, const GotoHomePosition_s &homePosition)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:GotoHomePosition");

			pt.put("soap:Envelope.soap:Body.tptz:GotoHomePosition.tptz:ProfileToken", homePosition.profileToken);

			if (homePosition.speed != nullptr)
			{
				if (homePosition.speed->panTilt != nullptr)
				{
					pt.put("soap:Envelope.soap:Body.tptz:GotoHomePosition.tptz:Speed.tt:PanTilt.<xmlattr>.x", FloatToString(homePosition.speed->panTilt->x));
					pt.put("soap:Envelope.soap:Body.tptz:GotoHomePosition.tptz:Speed.tt:PanTilt.<xmlattr>.y", FloatToString(homePosition.speed->panTilt->y));
				}

				if (homePosition.speed->zoom != nullptr)
				{
					pt.put("soap:Envelope.soap:Body.tptz:GotoHomePosition.tptz:Speed.tt:Zoom.<xmlattr>.x", FloatToString(homePosition.speed->zoom->x));

					if (!homePosition.speed->zoom->space.empty())
					{
						pt.put("soap:Envelope.soap:Body.tptz:GotoHomePosition.tptz:Speed.tt:Zoom.<xmlattr>.space", homePosition.speed->zoom->space);
					}
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetHomePositionXml(const DevInfo_s &dev, const std::string &token)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:SetHomePosition");

			pt.put("soap:Envelope.soap:Body.tptz:SetHomePosition.tptz:ProfileToken", token);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetPtzConfigurationsXml(const DevInfo_s &dev)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:GetConfigurations");

			pt.put("soap:Envelope.soap:Body.tptz:GetConfigurations", "");

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetPtzConfigurationXml(const DevInfo_s &dev, const std::string &token)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:GetConfiguration");

			pt.put("soap:Envelope.soap:Body.tptz:GetConfiguration.tptz:PTZConfigurationToken", token);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetPtzConfigurationXml(const DevInfo_s &dev, const PtzConfiguration_s &ptzConfiguration)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:SetConfiguration");

			std::string nodeName = "soap:Envelope.soap:Body.tptz:SetConfiguration.tptz:PTZConfiguration";
			pt.put(nodeName + ".<xmlattr>.token", ptzConfiguration.token);
			pt.put(nodeName + ".tt:Name", ptzConfiguration.name);

			std::string useCount = std::to_string(ptzConfiguration.useCount);
			pt.put(nodeName + ".tt:UseCount", useCount);

			pt.put(nodeName + ".tt:NodeToken", ptzConfiguration.nodeToken);
			if (!ptzConfiguration.absPantTiltPosSpace.empty())
			{
				pt.put(nodeName + ".tt:DefaultAbsolutePantTiltPositionSpace", ptzConfiguration.absPantTiltPosSpace);
			}

			if (!ptzConfiguration.absZoomPosSpace.empty())
			{
				pt.put(nodeName + ".tt:DefaultAbsoluteZoomPositionSpace", ptzConfiguration.absZoomPosSpace);
			}

			if (!ptzConfiguration.relativePanTiltTransSpace.empty())
			{
				pt.put(nodeName + ".tt:DefaultRelativePanTiltTranslationSpace", ptzConfiguration.relativePanTiltTransSpace);
			}

			if (!ptzConfiguration.relativeZoomTransSpace.empty())
			{
				pt.put(nodeName + ".tt:DefaultRelativeZoomTranslationSpace", ptzConfiguration.relativeZoomTransSpace);
			}

			if (!ptzConfiguration.continuousPanTiltVelocitySpace.empty())
			{
				pt.put(nodeName + ".tt:DefaultContinuousPanTiltVelocitySpace", ptzConfiguration.continuousPanTiltVelocitySpace);
			}

			if (!ptzConfiguration.continuousZoomVelocitySpace.empty())
			{
				pt.put(nodeName + ".tt:DefaultContinuousZoomVelocitySpace", ptzConfiguration.continuousZoomVelocitySpace);
			}

			if (!ptzConfiguration.defaultPTZTimeout.empty())
			{
				pt.put(nodeName + ".tt:DefaultPTZTimeout", ptzConfiguration.defaultPTZTimeout);
			}

			pt.put(nodeName + ".tt:DefaultPTZSpeed", BoolToString(ptzConfiguration.forcePersistence));

			if (ptzConfiguration.defaultPTZSpeed != nullptr)
			{
				if (ptzConfiguration.defaultPTZSpeed->panTilt != nullptr)
				{
					pt.put(nodeName + ".tptz:Speed.tt:PanTilt.<xmlattr>.x", FloatToString(ptzConfiguration.defaultPTZSpeed->panTilt->x));
					pt.put(nodeName + ".tptz:Speed.tt:PanTilt.<xmlattr>.y", FloatToString(ptzConfiguration.defaultPTZSpeed->panTilt->y));
				}

				if (ptzConfiguration.defaultPTZSpeed->zoom != nullptr)
				{
					pt.put(nodeName + ".tptz:Speed.tt:Zoom.<xmlattr>.x", FloatToString(ptzConfiguration.defaultPTZSpeed->zoom->x));

					if (!ptzConfiguration.defaultPTZSpeed->zoom->space.empty())
					{
						pt.put(nodeName + ".tptz:Speed.tt:Zoom.<xmlattr>.space", ptzConfiguration.defaultPTZSpeed->zoom->space);
					}
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateGetPresetToursXml(const DevInfo_s &dev, const std::string &profileToken)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:GetPresetTours");

			pt.put("soap:Envelope.soap:Body.tptz:GetPresetTours.tptz:ProfileToken", profileToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateCreatePresetTourXml(const DevInfo_s &dev, const std::string &profileToken)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:CreatePresetTour");

			pt.put("soap:Envelope.soap:Body.tptz:CreatePresetTour.tptz:ProfileToken", profileToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateRemovePresetTourXml(const DevInfo_s &dev, const RemovePresetTour_s &presetTour)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:RemovePresetTour");

			pt.put("soap:Envelope.soap:Body.tptz:RemovePresetTour.tptz:ProfileToken", presetTour.profileToken);
			pt.put("soap:Envelope.soap:Body.tptz:RemovePresetTour.tptz:PresetTourToken", presetTour.presetTourToken);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSendAuxiliaryCommandXml(const DevInfo_s &dev, const SendAuxiliaryCommand_s &auxiliaryCommand)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:SendAuxiliaryCommand");

			pt.put("soap:Envelope.soap:Body.tptz:SendAuxiliaryCommand.tptz:ProfileToken", auxiliaryCommand.profileToken);
			pt.put("soap:Envelope.soap:Body.tptz:SendAuxiliaryCommand.tptz:AuxiliaryData", auxiliaryCommand.auxiliaryData);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateOperatePresetTourXml(const DevInfo_s &dev, const OperatePresetTour_s &operatePresetTour)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:OperatePresetTour");

			pt.put("soap:Envelope.soap:Body.tptz:OperatePresetTour.tptz:ProfileToken", operatePresetTour.profileToken);
			pt.put("soap:Envelope.soap:Body.tptz:OperatePresetTour.tptz:PresetTourToken", operatePresetTour.presetTourToken);

			std::string operation = EnumPtzPresetTourOperationToString(operatePresetTour.operation);
			pt.put("soap:Envelope.soap:Body.tptz:OperatePresetTour.tptz:Operation", operation);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateModifyPresetTourXml(const DevInfo_s &dev, const ModifyPresetTour_s &modifyPresetTour)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:ModifyPresetTour");

			pt.put("soap:Envelope.soap:Body.tptz:ModifyPresetTour.tptz:ProfileToken", modifyPresetTour.profileToken);

			std::string nodeName = "soap:Envelope.soap:Body.tptz:ModifyPresetTour.tptz:PresetTour";
			if (!modifyPresetTour.presetTour.name.empty())
			{
				pt.put(nodeName + ".tt:Name", modifyPresetTour.presetTour.name);
			}
			if (!modifyPresetTour.presetTour.token.empty())
			{
				pt.put(nodeName + ".<xmlattr>.token", modifyPresetTour.presetTour.token);
			}
			pt.put(nodeName + ".tt:AutoStart", BoolToString(modifyPresetTour.presetTour.autoStart));

			pt.put(nodeName + ".tt:Status.tt:State", EnumPtzPresetTourStateToString(modifyPresetTour.presetTour.status.state));
			if (modifyPresetTour.presetTour.status.currentTourSpot != nullptr)
			{
				if (!modifyPresetTour.presetTour.status.currentTourSpot->stayTime.empty())
				{
					pt.put(nodeName + ".tt:Status.tt:CurrentTourSpot.tt:StayTime", modifyPresetTour.presetTour.status.currentTourSpot->stayTime);
				}

				if (modifyPresetTour.presetTour.status.currentTourSpot->speed->panTilt != nullptr)
				{
					std::string x = FloatToString(modifyPresetTour.presetTour.status.currentTourSpot->speed->panTilt->x);
					std::string y = FloatToString(modifyPresetTour.presetTour.status.currentTourSpot->speed->panTilt->y);

					pt.put(nodeName + ".tt:Status.tt:CurrentTourSpot.tt:Speed.tt:PanTilt.<xmlattr>.x", x);
					pt.put(nodeName + ".tt:Status.tt:CurrentTourSpot.tt:Speed.tt:PanTilt.<xmlattr>.y", y);
				}

				if (modifyPresetTour.presetTour.status.currentTourSpot->speed->zoom != nullptr)
				{
					std::string x = FloatToString(modifyPresetTour.presetTour.status.currentTourSpot->speed->zoom->x);

					pt.put(nodeName + ".tt:Status.tt:CurrentTourSpot.tt:Speed.tt:Zoom.<xmlattr>.x", x);

					if (!modifyPresetTour.presetTour.status.currentTourSpot->speed->zoom->space.empty())
					{
						pt.put(nodeName + ".tt:Status.tt:CurrentTourSpot.tt:Speed.tt:Zoom.<xmlattr>.space", modifyPresetTour.presetTour.status.currentTourSpot->speed->zoom->space);
					}
				}

				if (!modifyPresetTour.presetTour.status.currentTourSpot->presetDetail.presetToken.empty())
				{
					pt.put(nodeName + ".tt:Status.tt:CurrentTourSpot.tt:PresetDetail.tt:presetToken", modifyPresetTour.presetTour.status.currentTourSpot->presetDetail.presetToken);
				}
			}

			if (modifyPresetTour.presetTour.tourSpot.size() > 0)
			{
				for (std::size_t i = 0; i < modifyPresetTour.presetTour.tourSpot.size(); i++)
				{
					boost::property_tree::ptree tourSpotNode;
					if (!modifyPresetTour.presetTour.tourSpot[i].presetDetail.presetToken.empty())
					{
						tourSpotNode.put("tt:PresetDetail.tt:presetToken", modifyPresetTour.presetTour.status.currentTourSpot->presetDetail.presetToken);
					}

					if (modifyPresetTour.presetTour.tourSpot[i].speed != nullptr)
					{
						if (modifyPresetTour.presetTour.tourSpot[i].speed->panTilt != nullptr)
						{
							std::string x = FloatToString(modifyPresetTour.presetTour.tourSpot[i].speed->panTilt->x);
							std::string y = FloatToString(modifyPresetTour.presetTour.tourSpot[i].speed->panTilt->y);

							tourSpotNode.put("tt:Speed.tt:PanTilt.<xmlattr>.x", x);
							tourSpotNode.put("tt:Speed.tt:PanTilt.<xmlattr>.y", y);
						}

						if (modifyPresetTour.presetTour.tourSpot[i].speed->zoom != nullptr)
						{
							std::string x = FloatToString(modifyPresetTour.presetTour.tourSpot[i].speed->zoom->x);

							tourSpotNode.put("tt:Speed.tt:Zoom.<xmlattr>.x", x);

							if (!modifyPresetTour.presetTour.tourSpot[i].speed->zoom->space.empty())
							{
								tourSpotNode.put("tt:Speed.tt:Zoom.<xmlattr>.space", modifyPresetTour.presetTour.tourSpot[i].speed->zoom->space);
							}
						}
					}

					if (!modifyPresetTour.presetTour.tourSpot[i].stayTime.empty())
					{
						tourSpotNode.put("tt:StayTime", modifyPresetTour.presetTour.tourSpot[i].stayTime);
					}

					pt.add_child(nodeName + ".tt:TourSpot", tourSpotNode);
				}
			}

			pt.put(nodeName + ".tt:StartingCondition.<xmlattr>.RandomPresetOrder", BoolToString(modifyPresetTour.presetTour.startingCondition.randomPresetOrder));

			if (modifyPresetTour.presetTour.startingCondition.recurringTime > 0)
			{
				std::string recurringTime = std::to_string(modifyPresetTour.presetTour.startingCondition.recurringTime);
				pt.put(nodeName + ".tt:StartingCondition.tt:RecurringTime", recurringTime);
			}

			if (!modifyPresetTour.presetTour.startingCondition.recurringDuration.empty())
			{
				pt.put(nodeName + ".tt:StartingCondition.tt:RecurringDuration", modifyPresetTour.presetTour.startingCondition.recurringDuration);
			}

			if (modifyPresetTour.presetTour.startingCondition.direction != PTZPresetTourDirectionInvalid)
			{
				pt.put(nodeName + ".tt:StartingCondition.tt:Direction", EnumPTZPresetTourDirectionToString(modifyPresetTour.presetTour.startingCondition.direction));
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateContinuousMoveXml(const DevInfo_s &dev, const ContinuousMove_s &continuousMove)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:ContinuousMove");

			pt.put("soap:Envelope.soap:Body.tptz:ContinuousMove.tptz:ProfileToken", continuousMove.profileToken);

			if (continuousMove.velocity.panTilt != nullptr)
			{
				std::string x = FloatToString(continuousMove.velocity.panTilt->x);
				std::string y = FloatToString(continuousMove.velocity.panTilt->y);

				pt.put("soap:Envelope.soap:Body.tptz:ContinuousMove.tptz:Velocity.tt:PanTilt.<xmlattr>.x", x);
				pt.put("soap:Envelope.soap:Body.tptz:ContinuousMove.tptz:Velocity.tt:PanTilt.<xmlattr>.y", y);

				if (!continuousMove.velocity.panTilt->space.empty())
				{
					pt.put("soap:Envelope.soap:Body.tptz:ContinuousMove.tptz:Velocity.tt:PanTilt.<xmlattr>.space", continuousMove.velocity.panTilt->space);
				}
			}

			if (continuousMove.velocity.zoom != nullptr)
			{
				std::string x = FloatToString(continuousMove.velocity.zoom->x);

				pt.put("soap:Envelope.soap:Body.tptz:ContinuousMove.tptz:Velocity.tt:Zoom.<xmlattr>.x", x);

				if (!continuousMove.velocity.zoom->space.empty())
				{
					pt.put("soap:Envelope.soap:Body.tptz:ContinuousMove.tptz:Velocity.tt:Zoom.<xmlattr>.space", continuousMove.velocity.zoom->space);
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateRelativeMoveXml(const DevInfo_s &dev, const RelativeMove_s &relativeMove)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:RelativeMove");

			pt.put("soap:Envelope.soap:Body.tptz:RelativeMove.tptz:ProfileToken", relativeMove.profileToken);

			if (relativeMove.translation.panTilt != nullptr)
			{
				std::string x = FloatToString(relativeMove.translation.panTilt->x);
				std::string y = FloatToString(relativeMove.translation.panTilt->y);
				pt.put("soap:Envelope.soap:Body.tptz:RelativeMove.tptz:Translation.tt:PanTilt.<xmlattr>.x", x);
				pt.put("soap:Envelope.soap:Body.tptz:RelativeMove.tptz:Translation.tt:PanTilt.<xmlattr>.y", y);

				if (!relativeMove.translation.panTilt->space.empty())
				{
					pt.put("soap:Envelope.soap:Body.tptz:RelativeMove.tptz:Translation.tt:PanTilt.<xmlattr>.space", relativeMove.translation.panTilt->space);
				}
			}

			if (relativeMove.translation.zoom != nullptr)
			{
				std::string x = FloatToString(relativeMove.translation.zoom->x);

				pt.put("soap:Envelope.soap:Body.tptz:RelativeMove.tptz:Translation.tt:Zoom.<xmlattr>.x", x);

				if (!relativeMove.translation.zoom->space.empty())
				{
					pt.put("soap:Envelope.soap:Body.tptz:RelativeMove.tptz:Translation.tt:Zoom.<xmlattr>.space", relativeMove.translation.zoom->space);
				}
			}

			if (relativeMove.speed != nullptr)
			{
				if (relativeMove.speed->panTilt != nullptr)
				{
					std::string x = FloatToString(relativeMove.speed->panTilt->x);
					std::string y = FloatToString(relativeMove.speed->panTilt->y);

					pt.put("soap:Envelope.soap:Body.tptz:RelativeMove.tptz:Speed.tt:PanTilt.<xmlattr>.x", x);
					pt.put("soap:Envelope.soap:Body.tptz:RelativeMove.tptz:Speed.tt:PanTilt.<xmlattr>.y", y);
				}

				if (relativeMove.speed->zoom != nullptr)
				{
					std::string x = FloatToString(relativeMove.speed->zoom->x);

					pt.put("soap:Envelope.soap:Body.tptz:RelativeMove.tptz:Speed.tt:Zoom.<xmlattr>.x", x);

					if (!relativeMove.speed->zoom->space.empty())
					{
						pt.put("soap:Envelope.soap:Body.tptz:RelativeMove.tptz:Speed.tt:Zoom.<xmlattr>.space", relativeMove.speed->zoom->space);
					}
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateAbsoluteMoveXml(const DevInfo_s &dev, const AbsoluteMove_s &absoluteMove)
		{
			boost::property_tree::ptree pt;
			AddPTZHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tptz:AbsoluteMove");

			pt.put("soap:Envelope.soap:Body.tptz:AbsoluteMove.tptz:ProfileToken", absoluteMove.profileToken);

			if (absoluteMove.position.panTilt != nullptr)
			{
				std::string x = FloatToString(absoluteMove.position.panTilt->x);
				std::string y = FloatToString(absoluteMove.position.panTilt->y);
				pt.put("soap:Envelope.soap:Body.tptz:AbsoluteMove.tptz:Position.tt:PanTilt.<xmlattr>.x", x);
				pt.put("soap:Envelope.soap:Body.tptz:AbsoluteMove.tptz:Position.tt:PanTilt.<xmlattr>.y", y);

				if (!absoluteMove.position.panTilt->space.empty())
				{
					pt.put("soap:Envelope.soap:Body.tptz:AbsoluteMove.tptz:Position.tt:PanTilt.<xmlattr>.space", absoluteMove.position.panTilt->space);
				}
			}

			if (absoluteMove.position.zoom != nullptr)
			{
				std::string x = FloatToString(absoluteMove.position.zoom->x);

				pt.put("soap:Envelope.soap:Body.tptz:AbsoluteMove.tptz:position.tt:Zoom.<xmlattr>.x", x);

				if (!absoluteMove.position.zoom->space.empty())
				{
					pt.put("soap:Envelope.soap:Body.tptz:AbsoluteMove.tptz:position.tt:Zoom.<xmlattr>.space", absoluteMove.position.zoom->space);
				}
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateImagingGeneralXml(const DevInfo_s &dev, std::string interface, const std::string &token)
		{
			boost::property_tree::ptree pt;
			AddImagingHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, interface);

			pt.put(GetImagingNodeKey(interface, "timg:VideoSourceToken"), token);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSetImagingSettingsXml(const DevInfo_s &dev, const std::string &token, const ImagingSettings20_s &imaSet)
		{
			boost::property_tree::ptree pt;
			AddImagingHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "timg:SetImagingSettings");

			pt.put("soap:Envelope.soap:Body.timg:SetImagingSettings.timg:VideoSourceToken", token);

			boost::property_tree::ptree imagingSettingsNode;
			if (imaSet.backlightCompensation != nullptr)
			{
				imagingSettingsNode.put("tt:BacklightCompensation.tt:Mode", BacklightCompensationModeToString(imaSet.backlightCompensation->mode));

				if (imaSet.backlightCompensation->level >= 0)
				{
					std::string level = FloatToString(imaSet.backlightCompensation->level);
					imagingSettingsNode.put("tt:BacklightCompensation.tt:Level", level);
				}
			}

			if (imaSet.brightness >= 0)
			{
				std::string brightness = FloatToString(imaSet.brightness);
				imagingSettingsNode.put("tt:Brightness", brightness);
			}

			if (imaSet.colorSaturation >= 0)
			{
				std::string colorSaturation = FloatToString(imaSet.colorSaturation);
				imagingSettingsNode.put("tt:ColorSaturation", colorSaturation);
			}

			if (imaSet.contrast >= 0)
			{
				std::string contrast = FloatToString(imaSet.contrast);
				imagingSettingsNode.put("tt:Contrast", contrast);
			}

			if (imaSet.exposure != nullptr)
			{
				imagingSettingsNode.put("tt:Exposure.tt:Mode", ExposureModeToString(imaSet.exposure->mode));

				if (imaSet.exposure->priority != ExposurePriorityInvalid)
				{
					imagingSettingsNode.put("tt:Exposure.tt:Priority", ExposurePriorityToString(imaSet.exposure->priority));
				}

				if (imaSet.exposure->window != nullptr)
				{
					if (imaSet.exposure->window->bottom >= 0)
					{
						std::string bottom = FloatToString(imaSet.exposure->window->bottom);
						imagingSettingsNode.put("tt:Exposure.tt:Window.<xmlattr>.bottom", bottom);
					}

					if (imaSet.exposure->window->top >= 0)
					{
						std::string top = FloatToString(imaSet.exposure->window->top);
						imagingSettingsNode.put("tt:Exposure.tt:Window.<xmlattr>.top", top);
					}

					if (imaSet.exposure->window->right >= 0)
					{
						std::string right = FloatToString(imaSet.exposure->window->right);
						imagingSettingsNode.put("tt:Exposure.tt:Window.<xmlattr>.right", right);
					}

					if (imaSet.exposure->window->left >= 0)
					{
						std::string left = FloatToString(imaSet.exposure->window->left);
						imagingSettingsNode.put("tt:Exposure.tt:Window.<xmlattr>.left", left);
					}
				}

				if (imaSet.exposure->minExposureTime >= 0)
				{
					std::string minExposureTime = FloatToString(imaSet.exposure->minExposureTime);
					imagingSettingsNode.put("tt:Exposure.tt:MinExposureTime", minExposureTime);
				}

				if (imaSet.exposure->maxExposureTime >= 0)
				{
					std::string maxExposureTime = FloatToString(imaSet.exposure->maxExposureTime);
					imagingSettingsNode.put("tt:Exposure.tt:MaxExposureTime", maxExposureTime);
				}

				if (imaSet.exposure->minGain >= 0)
				{
					std::string minGain = FloatToString(imaSet.exposure->minGain);
					imagingSettingsNode.put("tt:Exposure.tt:MinGain", minGain);
				}

				if (imaSet.exposure->maxGain >= 0)
				{
					std::string maxGain = FloatToString(imaSet.exposure->maxGain);
					imagingSettingsNode.put("tt:Exposure.tt:MaxGain", maxGain);
				}

				if (imaSet.exposure->minIris >= 0)
				{
					std::string minIris = FloatToString(imaSet.exposure->minIris);
					imagingSettingsNode.put("tt:Exposure.tt:MinIris", minIris);
				}

				if (imaSet.exposure->maxIris >= 0)
				{
					std::string maxIris = FloatToString(imaSet.exposure->maxIris);
					imagingSettingsNode.put("tt:Exposure.tt:MaxIris", maxIris);
				}

				if (imaSet.exposure->exposureTime >= 0)
				{
					std::string exposureTime = FloatToString(imaSet.exposure->exposureTime);
					imagingSettingsNode.put("tt:Exposure.tt:ExposureTime", exposureTime);
				}

				if (imaSet.exposure->gain >= 0)
				{
					std::string gain = FloatToString(imaSet.exposure->gain);
					imagingSettingsNode.put("tt:Exposure.tt:Gain", gain);
				}

				if (imaSet.exposure->iris >= 0)
				{
					std::string iris = FloatToString(imaSet.exposure->iris);
					imagingSettingsNode.put("tt:Exposure.tt:Iris", iris);
				}
			}

			if (imaSet.focus != nullptr)
			{
				imagingSettingsNode.put("tt:Focus.tt:AutoFocusMode", AutoFocusModeToString(imaSet.focus->autoFocusMode));

				if (imaSet.focus->defaultSpeed >= 0)
				{
					std::string defaultSpeed = FloatToString(imaSet.focus->defaultSpeed);
					imagingSettingsNode.put("tt:Focus.tt:DefaultSpeed", defaultSpeed);
				}

				if (imaSet.focus->nearLimit >= 0)
				{
					std::string nearLimit = FloatToString(imaSet.focus->nearLimit);
					imagingSettingsNode.put("tt:Focus.tt:NearLimit", nearLimit);
				}

				if (imaSet.focus->farLimit >= 0)
				{
					std::string farLimit = FloatToString(imaSet.focus->farLimit);
					imagingSettingsNode.put("tt:Focus.tt:FarLimit", farLimit);
				}

				if (!imaSet.focus->afMode.empty())
				{
					imagingSettingsNode.put("tt:Focus.<xmlattr>.AFMode", imaSet.focus->afMode);
				}
			}

			if (imaSet.irCutFilter != IrCutFilterModeInvalid)
			{
				imagingSettingsNode.put("tt:IrCutFilter", IrCutFilterModeToString(imaSet.irCutFilter));
			}

			if (imaSet.sharpness >= 0)
			{
				std::string sharpness = FloatToString(imaSet.sharpness);
				imagingSettingsNode.put("tt:Sharpness", sharpness);
			}

			if (imaSet.wideDynamicRange != nullptr)
			{
				imagingSettingsNode.put("tt:WideDynamicRange.tt:Mode", WideDynamicModeToString(imaSet.wideDynamicRange->mode));

				if (imaSet.wideDynamicRange->level >= 0)
				{
					std::string level = FloatToString(imaSet.wideDynamicRange->level);
					imagingSettingsNode.put("tt:WideDynamicRange.tt:Level", level);
				}
			}

			if (imaSet.whiteBalance != nullptr)
			{
				imagingSettingsNode.put("tt:WhiteBalance.tt:Mode", WhiteBalanceModeToString(imaSet.whiteBalance->mode));

				if (imaSet.whiteBalance->crGain >= 0)
				{
					std::string crGain = FloatToString(imaSet.whiteBalance->crGain);
					imagingSettingsNode.put("tt:WhiteBalance.tt:CrGain", crGain);
				}

				if (imaSet.whiteBalance->cbGain >= 0)
				{
					std::string cbGain = FloatToString(imaSet.whiteBalance->cbGain);
					imagingSettingsNode.put("tt:WhiteBalance.tt:CbGain", cbGain);
				}
			}

			pt.add_child("soap:Envelope.soap:Body.timg:SetImagingSettings.timg:ImagingSettings", imagingSettingsNode);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateMoveFocusXml(const DevInfo_s &dev, const TimgMove_s &timgMove)
		{
			boost::property_tree::ptree pt;
			AddImagingHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "timg:Move");

			pt.put("soap:Envelope.soap:Body.timg:Move.timg:VideoSourceToken", timgMove.videoSourceToken);

			boost::property_tree::ptree focusNode;
			if (timgMove.focus.absolute != nullptr)
			{
				std::string position = FloatToString(timgMove.focus.absolute->position);
				focusNode.put("tt:Absolute.tt:Position", position);

				if (fabs(timgMove.focus.absolute->speed) > 1e-6)
				{
					std::string speed = FloatToString(timgMove.focus.absolute->speed);
					focusNode.put("tt:Absolute.tt:Speed", speed);
				}
			}

			if (timgMove.focus.relative != nullptr)
			{
				std::string distance = FloatToString(timgMove.focus.relative->distance);
				focusNode.put("tt:Relative.tt:Distance", distance);

				if (fabs(timgMove.focus.relative->speed) > 1e-6)
				{
					std::string speed = FloatToString(timgMove.focus.relative->speed);
					focusNode.put("tt:Relative.tt:Speed", speed);
				}
			}

			if (timgMove.focus.continuous != nullptr)
			{
				std::string speed = FloatToString(timgMove.focus.continuous->speed);
				focusNode.put("tt:Continuous.tt:Speed", speed);
			}

			pt.add_child("soap:Envelope.soap:Body.timg:Move.timg:Focus", focusNode);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateAnalyticsGeneralXml(const DevInfo_s &dev, std::string interface, const std::string &token)
		{
			boost::property_tree::ptree pt;
			AddAnalyticsHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, interface);

			pt.put(GetAnalyticsNodeKey(interface, "tan:ConfigurationToken"), token);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateModifyRulesXml(const DevInfo_s &dev, const std::string &token, const std::vector<Config_s> &rules)
		{
			boost::property_tree::ptree pt;
			AddAnalyticsHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tan:ModifyRules");
			pt.put("soap:Envelope.soap:Body.tan:ModifyRules.tan:ConfigurationToken", token);

			for (std::size_t i = 0; i < rules.size(); i++)
			{
				boost::property_tree::ptree ruleNode;
				ruleNode.put("<xmlattr>.Name", rules[i].name);
				ruleNode.put("<xmlattr>.Type", rules[i].type);

				for (std::size_t j = 0; j < rules[i].parameters.simpleItem.size(); j++)
				{
					boost::property_tree::ptree simpleItemNode;
					simpleItemNode.put("<xmlattr>.Name", rules[i].parameters.simpleItem[j].name);

					if (rules[i].parameters.simpleItem[j].name == "ActiveCells")
					{
						int count = (rules[i].rows * rules[i].columns + 8) / 8;
						if (count > 0 && count < ONVIF_RSMAX_URL_LEN)
						{
							unsigned char packbits[ONVIF_RSMAX_URL_LEN] = {0};
							char base64[ONVIF_RSMAX_URL_LEN] = {0};

							int packlen = tiff6_PackBits(rules[i].parameters.simpleItem[j].ActiveCells, count, packbits);

							base64_bits_to_64(base64, packbits, packlen);
							simpleItemNode.put("<xmlattr>.Value", base64);
						}
					}
					else
					{
						simpleItemNode.put("<xmlattr>.Value", rules[i].parameters.simpleItem[j].value);
					}

					ruleNode.add_child("tt:Parameters.tt:SimpleItem", simpleItemNode);
				}

				for (std::size_t j = 0; j < rules[i].parameters.elementItem.size(); j++)
				{
					boost::property_tree::ptree elementItemNode;
					elementItemNode.put("<xmlattr>.Name", rules[i].parameters.elementItem[j].name);
					ruleNode.add_child("tt:Parameters.tt:ElementItem", elementItemNode);
				}

				pt.add_child("soap:Envelope.soap:Body.tan:ModifyRules.tan:Rule", ruleNode);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateModifyAnalyticsModulesXml(const DevInfo_s &dev, const std::string &token, const std::vector<Config_s> &configs)
		{
			boost::property_tree::ptree pt;
			AddAnalyticsHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tan:ModifyAnalyticsModules");
			pt.put("soap:Envelope.soap:Body.tan:ModifyAnalyticsModules.tan:ConfigurationToken", token);

			for (std::size_t i = 0; i < configs.size(); i++)
			{
				boost::property_tree::ptree analyticsModulesNode;
				analyticsModulesNode.put("<xmlattr>.Name", configs[i].name);
				analyticsModulesNode.put("<xmlattr>.Type", configs[i].type);

				for (std::size_t j = 0; j < configs[i].parameters.simpleItem.size(); j++)
				{
					boost::property_tree::ptree simpleItemNode;
					simpleItemNode.put("<xmlattr>.Name", configs[i].parameters.simpleItem[j].name);
					simpleItemNode.put("<xmlattr>.Value", configs[i].parameters.simpleItem[j].value);
					analyticsModulesNode.add_child("tt:Parameters.tt:SimpleItem", simpleItemNode);
				}

				for (std::size_t j = 0; j < configs[i].parameters.elementItem.size(); j++)
				{
					boost::property_tree::ptree elementItemNode;
					elementItemNode.put("<xmlattr>.Name", configs[i].parameters.elementItem[j].name);
					boost::property_tree::ptree layoutNode;
					int columns = 22;
					int rows = 18;
					if (configs[i].parameters.elementItem[j].columns > 0)
					{
						columns = configs[i].parameters.elementItem[j].columns;
					}
					if (configs[i].parameters.elementItem[j].rows > 0)
					{
						rows = configs[i].parameters.elementItem[j].rows;
					}
					layoutNode.put("<xmlattr>.Columns", std::to_string(columns));
					layoutNode.put("<xmlattr>.Rows", std::to_string(rows));
					elementItemNode.add_child("tt:CellLayout", layoutNode);
					analyticsModulesNode.add_child("tt:Parameters.tt:ElementItem", elementItemNode);
				}

				pt.add_child("soap:Envelope.soap:Body.tan:ModifyAnalyticsModules.tan:AnalyticsModule", analyticsModulesNode);
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		static std::string GetUrnUuid()
		{
			boost::uuids::uuid temp = boost::uuids::random_generator()();
			return "urn:uuid:" + boost::uuids::to_string(temp);
		}

		void SetSoapHeader(boost::property_tree::ptree &pt, std::string action, std::string to)
		{
			pt.put("soap:Envelope.soap:Header.wsa:MessageID", GetUrnUuid());
			pt.put("soap:Envelope.soap:Header.wsa:Action.<xmlattr>.soap:mustUnderstand", "1");
			pt.put("soap:Envelope.soap:Header.wsa:Action", action);
			pt.put("soap:Envelope.soap:Header.wsa:ReplyTo.wsa:Address", "http://www.w3.org/2005/08/addressing/anonymous");
			pt.put("soap:Envelope.soap:Header.wsa:To.<xmlattr>.soap:mustUnderstand", "1");
			pt.put("soap:Envelope.soap:Header.wsa:To", to);
		}
		
		std::string GenerateEventGeneralXml(const DevInfo_s &dev, std::string interface, const std::string &uri)
		{
			boost::property_tree::ptree pt;
			AddEventHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, interface);
			if(interface == "SetSynchronizationPoint")
			{
				SetSoapHeader(pt, "http://www.onvif.org/ver10/events/wsdl/PullPointSubscription/SetSynchronizationPointRequest", uri);
			}
			else if(interface == "Unsubscribe")
			{
				SetSoapHeader(pt, "http://docs.oasis-open.org/wsn/bw-2/SubscriptionManager/UnsubscribeRequest", uri);
			}
			else if(interface == "GetServiceCapabilities")
			{
				SetSoapHeader(pt, "http://www.onvif.org/ver10/events/wsdl/EventPortType/GetServiceCapabilitiesRequest", uri);
			}
			pt.put(GetEventNodeKey(interface), std::string());

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateCrtPullPointSubXml(const DevInfo_s &dev, const std::string &timeout, const std::string &uri)
		{
			boost::property_tree::ptree pt;
			AddEventHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tev:CreatePullPointSubscription");
			SetSoapHeader(pt, "http://www.onvif.org/ver10/events/wsdl/EventPortType/CreatePullPointSubscriptionRequest", uri);

			std::string nodeName = "soap:Envelope.soap:Body.tev:CreatePullPointSubscription";
			if (timeout.empty())
			{
				pt.put(nodeName, std::string());
			}
			else
			{
				pt.put(nodeName + ".tev:InitialTerminationTime", timeout);
			}
			// pt.put(nodeName + ".tev:Filter.wsnt:TopicExpression.<xmlattr>.Name", "http://www.onvif.org/ver10/tev/topicExpression/ConcreteSet");
			// pt.put(nodeName + ".tev:Filter.wsnt:TopicExpression", "tns1:VideoSource/MotionAlarm");

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GeneratePullMessagesXml(const DevInfo_s &dev, const PullMessages_s &pullMessages, const std::string &uri)
		{
			boost::property_tree::ptree pt;
			AddEventHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tev:PullMessages");

			SetSoapHeader(pt, "http://www.onvif.org/ver10/events/wsdl/PullPointSubscription/PullMessagesRequest", uri);
			if (pullMessages.timeout > 0)
			{
				std::string timeout = "PT" + std::to_string(pullMessages.timeout) + "S";
				pt.put("soap:Envelope.soap:Body.tev:PullMessages.tev:Timeout", timeout);
			}

			std::string messageLimit = std::to_string(pullMessages.messageLimit);
			pt.put("soap:Envelope.soap:Body.tev:PullMessages.tev:MessageLimit", messageLimit);

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateRenewXml(const DevInfo_s &dev, std::string terminationTime, const std::string &uri)
		{
			boost::property_tree::ptree pt;
			AddEventHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tev:Renew");
			SetSoapHeader(pt, "http://docs.oasis-open.org/wsn/bw-2/SubscriptionManager/RenewRequest", uri);
			if (!terminationTime.empty())
			{
				pt.put("soap:Envelope.soap:Body.tev:Renew.wsnt:TerminationTime", terminationTime);
			}
			else
			{
				pt.put("soap:Envelope.soap:Body.tev:Renew", std::string());
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}

		std::string GenerateSubscribeXml(const DevInfo_s &dev, const std::string &url, const std::string &terminationTime)
		{
			boost::property_tree::ptree pt;
			AddEventHeader(pt);
			GenerateUsernameTokenInfo(dev, pt, "tev:Subscribe");
			SetSoapHeader(pt, "http://docs.oasis-open.org/wsn/bw-2/NotificationProducer/SubscribeRequest", url);
			pt.put("soap:Envelope.soap:Body.tev:Subscribe.wsnt:ConsumerReference.wsa:Address", url);

			if (!terminationTime.empty())
			{
				pt.put("soap:Envelope.soap:Body.tev:Subscribe.wsnt:TerminationTime", terminationTime);
			}
			else
			{
				pt.put("soap:Envelope.soap:Body.tev:Subscribe", std::string());
			}

			std::ostringstream stream;
			boost::property_tree::write_xml(stream, pt);
			return stream.str();
		}
	}
}