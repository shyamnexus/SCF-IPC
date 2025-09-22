#include "parse_xml.h"

#include "packbits.h"

#define ONVIF_CLIENT_PARSE_PRINT (std::cerr << "[parse_xml][" << __FUNCTION__ << "][" << __LINE__ << "][warning] ")

namespace onvif
{
    namespace client
    {
        static enum Duplex_e StringToEnumDuplex(std::string duplex)
        {
            if (duplex == "Full")
            {
                return duplexFull;
            }
            else
            {
                return duplexHalf;
            }
        }

        static enum IPv6DHCPConfiguration_e StringToEnumIPv6DHCPConfiguration(std::string iPv6DHCPConfiguration)
        {
            if (iPv6DHCPConfiguration == "Auto")
            {
                return IPv6DHCPConfigurationAuto;
            }
            else if (iPv6DHCPConfiguration == "Stateful")
            {
                return IPv6DHCPConfigurationStateful;
            }
            else if (iPv6DHCPConfiguration == "Stateless")
            {
                return IPv6DHCPConfigurationStateless;
            }
            else
            {
                return IPv6DHCPConfigurationOff;
            }
        }

        static enum NetworkProtocolType_e StringToEnumNetworkProtocolType(std::string networkProtocolType)
        {
            if (networkProtocolType == "HTTP")
            {
                return NetworkProtocolTypeHTTP;
            }
            else if (networkProtocolType == "HTTPS")
            {
                return NetworkProtocolTypeHTTPS;
            }
            else
            {
                return NetworkProtocolTypeRTSP;
            }
        }

        static enum DateTimeType_e StringToEnumDateTimeType(std::string dateTimeType)
        {
            if (dateTimeType == "Manual")
            {
                return DateTimeTypeManual;
            }
            else
            {
                return DateTimeTypeNTP;
            }
        }

        static enum UserLevel_e StringToEnumUserLevel(std::string userLevel)
        {
            if (userLevel == "Administrator")
            {
                return UserLevelAdministrator;
            }
            else if (userLevel == "Operator")
            {
                return UserLevelOperator;
            }
            else if (userLevel == "User")
            {
                return UserLevelUser;
            }
            else if (userLevel == "Anonymous")
            {
                return UserLevelAnonymous;
            }
            else
            {
                return UserLevelExtended;
            }
        }

        static enum IpType_e StringToEnumIpType(std::string ipType)
        {
            if (ipType == "IPv4")
            {
                return IPTypeIPv4;
            }
            else
            {
                return IPTypeIPv6;
            }
        }

        static enum RelayMode_e StringToEnumRelayMode(std::string relayMode)
        {
            if (relayMode == "Monostable")
            {
                return RelayModeMonostable;
            }
            else
            {
                return RelayModeBistable;
            }
        }

        static enum AlarmIoState_e StringToEnumAlarmIoState(std::string state)
        {
            if (state == "closed")
            {
                return AlarmIoStateClosed;
            }
            else
            {
                return AlarmIoStateOpen;
            }
        }

        static enum VideoEncoding_e StringToEnumVideoEncoding(std::string videoEncoding)
        {
            if (videoEncoding == "JPEG")
            {
                return VideoEncodingJPEG;
            }
            else if (videoEncoding == "MPEG4")
            {
                return VideoEncodingMPEG4;
            }
            else
            {
                return VideoEncodingH264;
            }
        }

        static enum AudioEncoding_e StringToEnumAudioEncoding(std::string audioEncoding)
        {

            if (audioEncoding == "G711")
            {
                return AudioEncodingG711;
            }
            else if (audioEncoding == "G726")
            {
                return AudioEncodingG726;
            }
            else
            {
                return AudioEncodingAAC;
            }
        }

        static enum Mpeg4Profile_e StringToEnumMpeg4Profile(std::string profile)
        {
            if (profile == "SP")
            {
                return Mpeg4ProfileSP;
            }
            else
            {
                return Mpeg4ProfileASP;
            }
        }

        static enum H264Profile_e StringToEnumH264Profile(std::string profile)
        {
            if (profile == "Baseline")
            {
                return H264ProfileBaseline;
            }
            else if (profile == "Main")
            {
                return H264ProfileMain;
            }
            else if (profile == "Extended")
            {
                return H264ProfileExtended;
            }
            else
            {
                return H264ProfileHigh;
            }
        }

        static enum OSDType_e StringToEnumOSDType(std::string type)
        {
            if (type == "Text")
            {
                return OSDTypeText;
            }
            else if (type == "Image")
            {
                return OSDTypeImage;
            }
            else
            {
                return OSDTypeExtended;
            }
        }

        static enum PtzPresetTourState_e StringToPtzPresetTourState(std::string state)
        {
            if (state == "Idle")
            {
                return PTZPresetTourStateIdle;
            }
            else if (state == "Touring")
            {
                return PTZPresetTourStateTouring;
            }
            else if (state == "Paused")
            {
                return PTZPresetTourStatePaused;
            }
            else
            {
                return PTZPresetTourStateExtended;
            }
        }

        static enum BacklightCompensationMode_e StringToBacklightCompensationMode(std::string backlightCompensationMode)
        {
            if (backlightCompensationMode == "OFF")
            {
                return BacklightCompensationModeOFF;
            }
            else
            {
                return BacklightCompensationModeON;
            }
        }

        static enum ExposureMode_e StringToExposureMode(std::string exposureMode)
        {
            if (exposureMode == "AUTO")
            {
                return ExposureModeAUTO;
            }
            else
            {
                return ExposureModeMANUAL;
            }
        }

        static enum ExposurePriority_e StringToExposurePriority(std::string exposurePriority)
        {
            if (exposurePriority == "LowNoise")
            {
                return ExposurePriorityLowNoise;
            }
            else if (exposurePriority == "FrameRate")
            {
                return ExposurePriorityFrameRate;
            }
            else
            {
                return ExposurePriorityInvalid;
            }
        }

        static enum AutoFocusMode_e StringToAutoFocusMode(std::string autoFocusMode)
        {
            if (autoFocusMode == "AUTO")
            {
                return AutoFocusModeAUTO;
            }
            else
            {
                return AutoFocusModeMANUAL;
            }
        }

        static enum IrCutFilterMode_e StringToIrCutFilterMode(std::string irCutFilterMode)
        {
            if (irCutFilterMode == "ON")
            {
                return IrCutFilterModeON;
            }
            else if (irCutFilterMode == "OFF")
            {
                return IrCutFilterModeOFF;
            }
            else if (irCutFilterMode == "AUTO")
            {
                return IrCutFilterModeAUTO;
            }
            else
            {
                return IrCutFilterModeInvalid;
            }
        }

        static enum WideDynamicMode_e StringToWideDynamicMode(std::string wideDynamicMode)
        {
            if (wideDynamicMode == "OFF")
            {
                return WideDynamicModeOFF;
            }
            else
            {
                return WideDynamicModeON;
            }
        }

        static enum WhiteBalanceMode_e StringToWhiteBalanceMode(std::string whiteBalanceMode)
        {
            if (whiteBalanceMode == "AUTO")
            {
                return WhiteBalanceModeAUTO;
            }
            else
            {
                return WhiteBalanceModeMANUAL;
            }
        }

        static std::string GetNodeStringValue(boost::property_tree::ptree &pt, std::string key)
        {
            try
            {
                std::string value = pt.get<std::string>(key, std::string());
                return value;
            }
            catch (boost::property_tree::ptree_error err)
            {
                return std::string();
            }
        }

        static int GetNodeIntValue(boost::property_tree::ptree &pt, std::string key)
        {
            try
            {
                int value = pt.get<int>(key, -1);
                return value;
            }
            catch (boost::property_tree::ptree_error err)
            {
                return -1;
            }
        }

        static bool GetNodeBoolValue(boost::property_tree::ptree &pt, std::string key, bool ret = false)
        {
            try
            {
                bool value = pt.get<bool>(key, ret);
                return value;
            }
            catch (boost::property_tree::ptree_error err)
            {
                return false;
            }
        }

        static bool GetChildNode(boost::property_tree::ptree &pt, boost::property_tree::ptree &child, std::string key)
        {
            if (key.empty())
            {
                return false;
            }

            try
            {
                child = pt.get_child(key);
                return true;
            }
            catch (boost::property_tree::ptree_error err)
            {
                return false;
            }
        }

        static std::string ParseUri(const std::string &uri)
        {
            std::size_t protocolEnd = uri.find("://");
            std::size_t pathStart = uri.find('/', protocolEnd + 3);
            if (pathStart == std::string::npos)
            {
                return "";
            }
            return uri.substr(pathStart);
        }

        static int PrefixLengthToNetMask(unsigned char *mask, int PrefixLength)
        {
            int ret = 0;
            do
            {
                int i = 0, j = 0, temp = PrefixLength;
                if (PrefixLength > 32 || PrefixLength < 0)
                {
                    ret = -1;
                }
                else if (PrefixLength > 24)
                {
                    temp = PrefixLength - 24;
                    mask[0] = 255;
                    mask[1] = 255;
                    mask[2] = 255;
                    i = 3;
                }
                else if (PrefixLength > 16) // 22
                {
                    temp = PrefixLength - 16;
                    mask[0] = 255;
                    mask[1] = 255;
                    i = 2;
                }
                else if (PrefixLength > 8)
                {
                    temp = PrefixLength - 8;
                    mask[0] = 255;
                    i = 1;
                }

                for (j = 8 - temp; j < 8; j++)
                {
                    mask[i] |= (0x1 << j);
                }
            } while (0);
            if (ret != 0)
            {
                mask[0] = 255;
                mask[1] = 255;
                mask[2] = 0;
                mask[3] = 0;
            }
            return ret;
        }

        static float StringToFloat(std::string str)
        {
            try
            {
                if (str.empty())
                {
                    return -1;
                }

                return std::stof(str);
            }
            catch (const std::exception &e)
            {
                return -1;
            }
        }

        int ParseDiscoveryXml(std::vector<std::string> xmls, std::vector<ProbeItem_s> *probeItems)
        {
            if (probeItems == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "probeItems is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            for (std::size_t i = 0; i < xmls.size(); i++)
            {

                try
                {
                    ProbeItem_s probeItem;
                    boost::property_tree::ptree pt;
                    std::istringstream xmlStream;
                    xmlStream.str(xmls[i]);
                    boost::property_tree::read_xml(xmlStream, pt);

                    probeItem.address = GetNodeStringValue(pt, "env:Envelope.env:Body.wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:XAddrs");
                    probeItem.deviceType = GetNodeStringValue(pt, "env:Envelope.env:Body.wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:Types");
                    probeItem.uuid = GetNodeStringValue(pt, "env:Envelope.env:Body.wsdd:ProbeMatches.wsdd:ProbeMatch.wsadis:EndpointReference.wsadis:Address");
                    probeItem.scopes = GetNodeStringValue(pt, "env:Envelope.env:Body.wsdd:ProbeMatches.wsdd:ProbeMatch.wsdd:Scopes");

                    probeItems->push_back(probeItem);
                }
                catch (boost::property_tree::ptree_error err)
                {
                    ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                }
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetServicesXml(const std::string &xmlObject, ServicesInfo_s *servicesInfo)
        {
            if (servicesInfo == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "servicesInfo is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree servicesNode;
                std::string servicesKey = "env:Envelope.env:Body.tds:GetServicesResponse";
                if (!GetChildNode(pt, servicesNode, servicesKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetServicesResponse, xmlObject : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = servicesNode.begin(); itr != servicesNode.end(); itr++)
                {
                    std::string space = GetNodeStringValue(itr->second, "tds:Namespace");
                    if (space == "http://www.onvif.org/ver10/device/wsdl")
                    {
                        servicesInfo->deviceAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                    }
                    else if (space == "http://www.onvif.org/ver10/media/wsdl")
                    {
                        servicesInfo->mediaAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                    }
                    else if (space == "http://www.onvif.org/ver10/events/wsdl")
                    {
                        servicesInfo->eventAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                    }
                    else if (space == "http://www.onvif.org/ver20/ptz/wsdl")
                    {
                        servicesInfo->ptzAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                    }
                    else if (space == "http://www.onvif.org/ver20/imaging/wsdl")
                    {
                        servicesInfo->imagingAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                    }
                    else if (space == "http://www.onvif.org/ver10/deviceIO/wsdl")
                    {
                        servicesInfo->deviceIoAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                    }
                    else if (space == "http://www.onvif.org/ver20/analytics/wsdl")
                    {
                        servicesInfo->analyticsAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                    }
                    else if (space == "http://www.onvif.org/ver10/recording/wsdl")
                    {
                        servicesInfo->recordingAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                    }
                    else if (space == "http://www.onvif.org/ver20/media/wsdl")
                    {
                        servicesInfo->media2Addr = GetNodeStringValue(itr->second, "tds:XAddr");
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetServicesXml(const std::string &xmlObject, Capabilities_s *capabilities)
        {
            if (capabilities == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "capabilities is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree servicesNode;
                std::string servicesKey = "env:Envelope.env:Body.tds:GetServicesResponse";
                if (!GetChildNode(pt, servicesNode, servicesKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetServicesResponse, xmlObject : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = servicesNode.begin(); itr != servicesNode.end(); itr++)
                {
                    std::string space = GetNodeStringValue(itr->second, "tds:Namespace");
                    if (space == "http://www.onvif.org/ver10/device/wsdl")
                    {
                        if (capabilities->device != nullptr)
                        {
                            continue;
                        }
                        capabilities->device = boost::make_shared<DeviceCapabilities_s>();
                        capabilities->device->xAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                        capabilities->device->path = ParseUri(capabilities->device->xAddr);

                        boost::property_tree::ptree capabilitiesNode;
                        std::string capabilitiesKey = "tds:Capabilities.tds:Capabilities";
                        if (GetChildNode(itr->second, capabilitiesNode, capabilitiesKey))
                        {
                            boost::property_tree::ptree networkNode;
                            std::string networkKey = "tds:Network";
                            if (!capabilities->device->network && GetChildNode(capabilitiesNode, networkNode, networkKey))
                            {
                                capabilities->device->network = boost::make_shared<NetworkCapabilities_s>();
                                capabilities->device->network->ipFilter = GetNodeBoolValue(networkNode, "<xmlattr>.IPFilter");
                                capabilities->device->network->zeroConfiguration = GetNodeBoolValue(networkNode, "<xmlattr>.ZeroConfiguration");
                                capabilities->device->network->ipVersion6 = GetNodeBoolValue(networkNode, "<xmlattr>.IPVersion6");
                                capabilities->device->network->dynDns = GetNodeBoolValue(networkNode, "<xmlattr>.DynDNS");
                            }

                            boost::property_tree::ptree systemNode;
                            std::string systemKey = "tds:System";
                            if (!capabilities->device->system && GetChildNode(capabilitiesNode, systemNode, systemKey))
                            {
                                capabilities->device->system = boost::make_shared<SystemCapabilities_s>();
                                capabilities->device->system->discoveryResolve = GetNodeBoolValue(systemNode, "<xmlattr>.DiscoveryResolve");
                                capabilities->device->system->discoveryBye = GetNodeBoolValue(systemNode, "<xmlattr>.DiscoveryBye");
                                capabilities->device->system->remoteDiscovery = GetNodeBoolValue(systemNode, "<xmlattr>.RemoteDiscovery");
                                capabilities->device->system->systemBackup = GetNodeBoolValue(systemNode, "<xmlattr>.SystemBackup");
                                capabilities->device->system->systemLogging = GetNodeBoolValue(systemNode, "<xmlattr>.SystemLogging");
                                capabilities->device->system->firmwareUpgrade = GetNodeBoolValue(systemNode, "<xmlattr>.FirmwareUpgrade");
                            }

                            boost::property_tree::ptree securityNode;
                            std::string securityKey = "tds:Security";
                            if (!capabilities->device->security && GetChildNode(capabilitiesNode, securityNode, securityKey))
                            {
                                capabilities->device->security = boost::make_shared<SecurityCapabilities_s>();
                                capabilities->device->security->tls1X002e1 = GetNodeBoolValue(systemNode, "<xmlattr>.TLS1.1");
                                capabilities->device->security->tls1X002e2 = GetNodeBoolValue(systemNode, "<xmlattr>.TLS1.2");
                                capabilities->device->security->onboardKeyGeneration = GetNodeBoolValue(systemNode, "<xmlattr>.OnboardKeyGeneration");
                                capabilities->device->security->accessPolicyConfig = GetNodeBoolValue(systemNode, "<xmlattr>.AccessPolicyConfig");
                            }
                        }
                    }
                    else if (space == "http://www.onvif.org/ver10/media/wsdl")
                    {
                        if (capabilities->media != nullptr)
                        {
                            continue;
                        }
                        capabilities->media = boost::make_shared<MediaCapabilities_s>();
                        capabilities->media->xAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                        capabilities->media->path = ParseUri(capabilities->media->xAddr);

                        boost::property_tree::ptree capabilitiesNode;
                        std::string capabilitiesKey = "tds:Capabilities.trt:Capabilities";
                        if (GetChildNode(itr->second, capabilitiesNode, capabilitiesKey))
                        {
                            capabilities->media->snapshotUri = GetNodeBoolValue(capabilitiesNode, "<xmlattr>.SnapshotUri");
                            capabilities->media->rotation = GetNodeBoolValue(capabilitiesNode, "<xmlattr>.Rotation");
                            capabilities->media->videoSourceMode = GetNodeBoolValue(capabilitiesNode, "<xmlattr>.VideoSourceMode");
                            capabilities->media->osd = GetNodeBoolValue(capabilitiesNode, "<xmlattr>.OSD");

                            boost::property_tree::ptree streamingNode;
                            std::string streamingKey = "trt:StreamingCapabilities";
                            if (GetChildNode(capabilitiesNode, streamingNode, streamingKey))
                            {
                                capabilities->media->streamingCapabilities = boost::make_shared<StreamingCapabilities_s>();
                                capabilities->media->streamingCapabilities->rtpMulticast = GetNodeBoolValue(streamingNode, "<xmlattr>.RTPMulticast");
                                capabilities->media->streamingCapabilities->rtpUscoreTcp = GetNodeBoolValue(streamingNode, "<xmlattr>.RTP_TCP");
                                capabilities->media->streamingCapabilities->rtpUscoreRtspUscoreTcp = GetNodeBoolValue(streamingNode, "<xmlattr>.RTP_RTSP_TCP");
                                capabilities->media->streamingCapabilities->nonAggregateControl = GetNodeBoolValue(streamingNode, "<xmlattr>.NonAggregateControl");
                                capabilities->media->streamingCapabilities->noRtspStreaming = GetNodeBoolValue(streamingNode, "<xmlattr>.NoRTSPStreaming");
                            }
                        }
                    }
                    else if (space == "http://www.onvif.org/ver10/events/wsdl")
                    {
                        if (capabilities->events != nullptr)
                        {
                            continue;
                        }
                        capabilities->events = boost::make_shared<EventCapabilities_s>();
                        capabilities->events->xAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                        capabilities->events->path = ParseUri(capabilities->events->xAddr);

                        boost::property_tree::ptree capabilitiesNode;
                        std::string capabilitiesKey = "tds:Capabilities.tev:Capabilities";
                        if (GetChildNode(itr->second, capabilitiesNode, capabilitiesKey))
                        {
                            capabilities->events->wsSubscriptionPolicySupport = GetNodeBoolValue(capabilitiesNode, "<xmlattr>.WSSubscriptionPolicySupport");
                            capabilities->events->wsPullPointSupport = GetNodeBoolValue(capabilitiesNode, "<xmlattr>.WSPullPointSupport");
                            capabilities->events->wsPausableSubscriptionMgrItfSupport = GetNodeBoolValue(capabilitiesNode, "<xmlattr>.WSPausableSubscriptionManagerInterfaceSupport");
                            capabilities->events->maxNotificationProducers = GetNodeIntValue(capabilitiesNode, "<xmlattr>.MaxNotificationProducers");
                            capabilities->events->maxPullPoints = GetNodeIntValue(capabilitiesNode, "<xmlattr>.MaxPullPoints");
                            capabilities->events->persistentNotificationStorage = GetNodeBoolValue(capabilitiesNode, "<xmlattr>.PersistentNotificationStorage");
                            capabilities->events->eventBrokerProtocols = GetNodeStringValue(capabilitiesNode, "<xmlattr>.EventBrokerProtocols");
                            capabilities->events->maxEventBrokers = GetNodeIntValue(capabilitiesNode, "<xmlattr>.MaxEventBrokers");
                        }
                    }
                    else if (space == "http://www.onvif.org/ver20/ptz/wsdl")
                    {
                        if (capabilities->ptz != nullptr)
                        {
                            continue;
                        }
                        capabilities->ptz = boost::make_shared<PtzCapabilities_s>();
                        capabilities->ptz->xAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                        capabilities->ptz->path = ParseUri(capabilities->ptz->xAddr);
                    }
                    else if (space == "http://www.onvif.org/ver20/imaging/wsdl")
                    {
                        if (capabilities->imaging != nullptr)
                        {
                            continue;
                        }
                        capabilities->imaging = boost::make_shared<ImagingCapabilities_s>();
                        capabilities->imaging->xAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                        capabilities->imaging->path = ParseUri(capabilities->imaging->xAddr);
                    }
                    else if (space == "http://www.onvif.org/ver10/deviceIO/wsdl")
                    {
                        if (capabilities->deviceIO != nullptr)
                        {
                            continue;
                        }
                        capabilities->deviceIO = boost::make_shared<DeviceIOCapabilities_s>();
                        capabilities->deviceIO->xAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                        capabilities->deviceIO->path = ParseUri(capabilities->deviceIO->xAddr);

                        boost::property_tree::ptree deviceIONode;
                        std::string deviceIOKey = "tds:Capabilities.tmd:Capabilities";
                        if (GetChildNode(itr->second, deviceIONode, deviceIOKey))
                        {
                            capabilities->deviceIO->videoSources = GetNodeIntValue(deviceIONode, "<xmlattr>.VideoSources");
                            capabilities->deviceIO->videoOutputs = GetNodeIntValue(deviceIONode, "<xmlattr>.VideoOutputs");
                            capabilities->deviceIO->audioSources = GetNodeIntValue(deviceIONode, "<xmlattr>.AudioSources");
                            capabilities->deviceIO->audioOutputs = GetNodeIntValue(deviceIONode, "<xmlattr>.AudioOutputs");
                            capabilities->deviceIO->relayOutputs = GetNodeIntValue(deviceIONode, "<xmlattr>.RelayOutputs");
                        }
                    }
                    else if (space == "http://www.onvif.org/ver20/analytics/wsdl")
                    {
                        if (capabilities->analytics != nullptr)
                        {
                            continue;
                        }
                        capabilities->analytics = boost::make_shared<AnalyticsCapabilities_s>();
                        capabilities->analytics->xAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                        capabilities->analytics->path = ParseUri(capabilities->analytics->xAddr);

                        boost::property_tree::ptree analyticsNode;
                        std::string analyticsKey = "tds:Capabilities.tan:Capabilities";
                        if (GetChildNode(itr->second, analyticsNode, analyticsKey))
                        {
                            capabilities->analytics->ruleSupport = GetNodeBoolValue(analyticsNode, "<xmlattr>.RuleSupport");
                            capabilities->analytics->analyticsModuleSupport = GetNodeBoolValue(analyticsNode, "<xmlattr>.AnalyticsModuleSupport");
                        }
                    }
                    else if (space == "http://www.onvif.org/ver10/recording/wsdl")
                    {
                        if (capabilities->recording != nullptr)
                        {
                            continue;
                        }
                        capabilities->recording = boost::make_shared<RecordingCapabilities_s>();
                        capabilities->recording->xAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                        capabilities->recording->path = ParseUri(capabilities->recording->xAddr);

                        boost::property_tree::ptree recordingNode;
                        std::string recordingKey = "tds:Capabilities.trc:Capabilities";
                        if (GetChildNode(itr->second, recordingNode, recordingKey))
                        {
                            capabilities->recording->receiverSource = GetNodeBoolValue(recordingNode, "<xmlattr>.ReceiverSource");
                            capabilities->recording->mediaProfileSource = GetNodeBoolValue(recordingNode, "<xmlattr>.MediaProfileSource");
                            capabilities->recording->dynamicRecordings = GetNodeBoolValue(recordingNode, "<xmlattr>.DynamicRecordings");
                            capabilities->recording->dynamicTracks = GetNodeBoolValue(recordingNode, "<xmlattr>.DynamicTracks");
                            capabilities->recording->maxStringLength = GetNodeIntValue(recordingNode, "<xmlattr>.MaxStringLength");
                        }
                    }
                    else if (space == "http://www.onvif.org/ver20/media/wsdl")
                    {
                        if (capabilities->media2 != nullptr)
                        {
                            continue;
                        }
                        capabilities->media2 = boost::make_shared<Media2Capabilities_s>();
                        capabilities->media2->xAddr = GetNodeStringValue(itr->second, "tds:XAddr");
                        capabilities->media2->path = ParseUri(capabilities->media2->xAddr);

                        boost::property_tree::ptree media2Node;
                        std::string media2Key = "tds:Capabilities.tr2:Capabilities";
                        if (GetChildNode(itr->second, media2Node, media2Key))
                        {
                            capabilities->media2->snapshotUri = GetNodeBoolValue(media2Node, "<xmlattr>.SnapshotUri");
                            capabilities->media2->rotation = GetNodeBoolValue(media2Node, "<xmlattr>.Rotation");
                            capabilities->media2->videoSourceMode = GetNodeBoolValue(media2Node, "<xmlattr>.VideoSourceMode");
                            capabilities->media2->osd = GetNodeBoolValue(media2Node, "<xmlattr>.OSD");
                            capabilities->media2->mask = GetNodeBoolValue(media2Node, "<xmlattr>.Mask");
                            capabilities->media2->sourceMask = GetNodeBoolValue(media2Node, "<xmlattr>.SourceMask");
                        }
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetCapabilitiesXml(const std::string &xmlObject, Capabilities_s *capabilities)
        {
            if (capabilities == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "capabilities is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                std::string rootKey = "env:Envelope.env:Body.tds:GetCapabilitiesResponse.tds:Capabilities";

                // parse analytics module
                boost::property_tree::ptree analytics;
                std::string analyticsKey = rootKey + ".tt:Analytics";
                if (capabilities->analytics == nullptr && GetChildNode(pt, analytics, analyticsKey))
                {
                    capabilities->analytics = boost::make_shared<AnalyticsCapabilities_s>();
                    capabilities->analytics->xAddr = GetNodeStringValue(analytics, "tt:XAddr");
                    capabilities->analytics->path = ParseUri(capabilities->analytics->xAddr);

                    capabilities->analytics->ruleSupport = GetNodeBoolValue(analytics, "tt:RuleSupport");
                    capabilities->analytics->analyticsModuleSupport = GetNodeBoolValue(analytics, "tt:AnalyticsModuleSupport");
                }

                // parse device module
                boost::property_tree::ptree device;
                std::string deviceKey = rootKey + ".tt:Device";
                if (capabilities->device == nullptr && GetChildNode(pt, device, deviceKey))
                {
                    capabilities->device = boost::make_shared<DeviceCapabilities_s>();
                    capabilities->device->xAddr = GetNodeStringValue(device, "tt:XAddr");
                    capabilities->device->path = ParseUri(capabilities->device->xAddr);

                    boost::property_tree::ptree network;
                    if (GetChildNode(device, network, "tt:Network"))
                    {
                        capabilities->device->network = boost::make_shared<NetworkCapabilities_s>();

                        capabilities->device->network->ipFilter = GetNodeBoolValue(network, "tt:IPFilter");
                        capabilities->device->network->zeroConfiguration = GetNodeBoolValue(network, "tt:ZeroConfiguration");
                        capabilities->device->network->ipVersion6 = GetNodeBoolValue(network, "tt:IPVersion6");
                        capabilities->device->network->dynDns = GetNodeBoolValue(network, "tt:DynDNS");
                    }

                    boost::property_tree::ptree system;
                    if (GetChildNode(device, system, "tt:System"))
                    {
                        capabilities->device->system = boost::make_shared<SystemCapabilities_s>();

                        capabilities->device->system->discoveryResolve = GetNodeBoolValue(system, "tt:DiscoveryResolve");
                        capabilities->device->system->discoveryBye = GetNodeBoolValue(system, "tt:DiscoveryBye");
                        capabilities->device->system->remoteDiscovery = GetNodeBoolValue(system, "tt:RemoteDiscovery");
                        capabilities->device->system->systemBackup = GetNodeBoolValue(system, "tt:SystemBackup");
                        capabilities->device->system->systemLogging = GetNodeBoolValue(system, "tt:SystemLogging");
                        capabilities->device->system->firmwareUpgrade = GetNodeBoolValue(system, "tt:FirmwareUpgrade");
                    }

                    boost::property_tree::ptree io;
                    if (GetChildNode(device, io, "tt:IO"))
                    {
                        capabilities->device->io = boost::make_shared<IoCapabilities_s>();

                        capabilities->device->io->inputConnectors = GetNodeIntValue(io, "tt:InputConnectors");
                        capabilities->device->io->relayOutputs = GetNodeIntValue(io, "tt:RelayOutputs");
                    }

                    boost::property_tree::ptree security;
                    if (GetChildNode(device, security, "tt:Security"))
                    {
                        capabilities->device->security = boost::make_shared<SecurityCapabilities_s>();

                        capabilities->device->security->tls1X002e1 = GetNodeBoolValue(security, "tt:TLS1.1");
                        capabilities->device->security->tls1X002e2 = GetNodeBoolValue(security, "tt:TLS1.2");
                        capabilities->device->security->onboardKeyGeneration = GetNodeBoolValue(security, "tt:OnboardKeyGeneration");
                        capabilities->device->security->accessPolicyConfig = GetNodeBoolValue(security, "tt:AccessPolicyConfig");
                        capabilities->device->security->xx002e509Token = GetNodeBoolValue(security, "tt:X.509Token");
                        capabilities->device->security->samlToken = GetNodeBoolValue(security, "tt:SAMLToken");
                        capabilities->device->security->kerberosToken = GetNodeBoolValue(security, "tt:KerberosToken");
                        capabilities->device->security->relToken = GetNodeBoolValue(security, "tt:RELToken");
                    }
                }

                boost::property_tree::ptree events;
                std::string eventsKey = rootKey + ".tt:Events";
                if (capabilities->events == nullptr && GetChildNode(pt, events, eventsKey))
                {
                    capabilities->events = boost::make_shared<EventCapabilities_s>();

                    capabilities->events->xAddr = GetNodeStringValue(events, "tt:XAddr");
                    capabilities->events->path = ParseUri(capabilities->events->xAddr);
                    capabilities->events->wsSubscriptionPolicySupport = GetNodeBoolValue(events, "tt:WSSubscriptionPolicySupport");
                    capabilities->events->wsPullPointSupport = GetNodeBoolValue(events, "tt:WSPullPointSupport");
                    capabilities->events->wsPausableSubscriptionMgrItfSupport = GetNodeBoolValue(events, "tt:WSPausableSubscriptionManagerInterfaceSupport");
                }

                boost::property_tree::ptree imaging;
                std::string imagingKey = rootKey + ".tt:Imaging";
                if (capabilities->imaging == nullptr && GetChildNode(pt, imaging, imagingKey))
                {
                    capabilities->imaging = boost::make_shared<ImagingCapabilities_s>();
                    capabilities->imaging->xAddr = GetNodeStringValue(imaging, "tt:XAddr");
                    capabilities->imaging->path = ParseUri(capabilities->imaging->xAddr);
                }

                boost::property_tree::ptree media;
                std::string mediaKey = rootKey + ".tt:Media";
                if (capabilities->media == nullptr && GetChildNode(pt, media, mediaKey))
                {
                    capabilities->media = boost::make_shared<MediaCapabilities_s>();
                    capabilities->media->xAddr = GetNodeStringValue(media, "tt:XAddr");
                    capabilities->media->path = ParseUri(capabilities->media->xAddr);

                    boost::property_tree::ptree streamingCapabilities;
                    if (GetChildNode(media, streamingCapabilities, "tt:StreamingCapabilities"))
                    {
                        capabilities->media->streamingCapabilities = boost::make_shared<StreamingCapabilities_s>();
                        capabilities->media->streamingCapabilities->rtpMulticast = GetNodeBoolValue(streamingCapabilities, "tt:RTPMulticast");
                        capabilities->media->streamingCapabilities->rtpUscoreTcp = GetNodeBoolValue(streamingCapabilities, "tt:RTP_TCP");
                        capabilities->media->streamingCapabilities->rtpUscoreRtspUscoreTcp = GetNodeBoolValue(streamingCapabilities, "tt:RTP_RTSP_TCP");
                    }
                }

                boost::property_tree::ptree ptz;
                std::string ptzKey = rootKey + ".tt:PTZ";
                if (capabilities->ptz == nullptr && GetChildNode(pt, ptz, ptzKey))
                {
                    capabilities->ptz = boost::make_shared<PtzCapabilities_s>();
                    capabilities->ptz->xAddr = GetNodeStringValue(ptz, "tt:XAddr");
                    capabilities->ptz->path = ParseUri(capabilities->ptz->xAddr);
                }

                boost::property_tree::ptree extension;
                std::string extensionKey = rootKey + ".tt:Extension";
                if (GetChildNode(pt, extension, extensionKey))
                {
                    boost::property_tree::ptree deviceIo;
                    std::string deviceIoKey = "tt:DeviceIO";
                    if (capabilities->deviceIO == nullptr && GetChildNode(extension, deviceIo, deviceIoKey))
                    {
                        capabilities->deviceIO = boost::make_shared<DeviceIOCapabilities_s>();
                        capabilities->deviceIO->xAddr = GetNodeStringValue(deviceIo, "tt:XAddr");
                        capabilities->deviceIO->path = ParseUri(capabilities->deviceIO->xAddr);
                        capabilities->deviceIO->videoSources = GetNodeIntValue(deviceIo, "tt:VideoSources");
                        capabilities->deviceIO->videoOutputs = GetNodeIntValue(deviceIo, "tt:VideoOutputs");
                        capabilities->deviceIO->audioSources = GetNodeIntValue(deviceIo, "tt:AudioSources");
                        capabilities->deviceIO->audioOutputs = GetNodeIntValue(deviceIo, "tt:AudioOutputs");
                        capabilities->deviceIO->relayOutputs = GetNodeIntValue(deviceIo, "tt:RelayOutputs");
                    }

                    boost::property_tree::ptree analyticsDevice;
                    std::string analyticsDeviceKey = "tt:AnalyticsDevice";
                    if (capabilities->analyticsDevice == nullptr && GetChildNode(extension, analyticsDevice, analyticsDeviceKey))
                    {
                        capabilities->analyticsDevice = boost::make_shared<AnalyticsDeviceCapabilities_s>();
                        capabilities->analyticsDevice->xAddr = GetNodeStringValue(analyticsDevice, "tt:XAddr");
                        capabilities->analyticsDevice->path = ParseUri(capabilities->analyticsDevice->xAddr);
                        capabilities->analyticsDevice->ruleSupport = GetNodeBoolValue(analyticsDevice, "tt:RuleSupport");
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetDeviceServiceCapabilitiesXml(const std::string &xmlObject, DeviceServiceCapabilities_s *sercap)
        {
            if (sercap == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "deviceServiceCapabilities is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                std::string rootKey = "env:Envelope.env:Body.tds:GetServiceCapabilitiesResponse.tds:Capabilities";
                boost::property_tree::ptree cap;
                if (!GetChildNode(pt, cap, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find Capabilities node!, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                // network
                sercap->network.ipFilter = GetNodeBoolValue(cap, "tds:Network.<xmlattr>.IPFilter");
                sercap->network.zeroConfiguration = GetNodeBoolValue(cap, "tds:Network.<xmlattr>.ZeroConfiguration");
                sercap->network.ipVersion6 = GetNodeBoolValue(cap, "tds:Network.<xmlattr>.IPVersion6");
                sercap->network.dynDNS = GetNodeBoolValue(cap, "tds:Network.<xmlattr>.DynDNS");
                sercap->network.dot11Configuration = GetNodeBoolValue(cap, "tds:Network.<xmlattr>.Dot11Configuration");
                sercap->network.hostnameFromDHCP = GetNodeBoolValue(cap, "tds:Network.<xmlattr>.HostnameFromDHCP");
                sercap->network.dhcpv6 = GetNodeBoolValue(cap, "tds:Network.<xmlattr>.DHCPv6");
                sercap->network.dot1XConfigurations = GetNodeIntValue(cap, "tds:Network.<xmlattr>.Dot1XConfigurations");
                sercap->network.ntp = GetNodeIntValue(cap, "tds:Network.<xmlattr>.NTP");

                // security
                sercap->security.tls1_x002e0 = GetNodeBoolValue(cap, "tds:Security.<xmlattr>.TLS1_0");
                sercap->security.tls1_x002e1 = GetNodeBoolValue(cap, "tds:Security.<xmlattr>.TLS1_1");
                sercap->security.tls1_x002e2 = GetNodeBoolValue(cap, "tds:Security.<xmlattr>.TLS1_2");
                sercap->security.onboardKeyGeneration = GetNodeBoolValue(cap, "tds:Security.<xmlattr>.OnboardKeyGeneration");
                sercap->security.accessPolicyConfig = GetNodeBoolValue(cap, "tds:Security.<xmlattr>.AccessPolicyConfig");
                sercap->security.defaultAccessPolicy = GetNodeBoolValue(cap, "tds:Security.<xmlattr>.DefaultAccessPolicy");
                sercap->security.dot1X = GetNodeBoolValue(cap, "tds:Security.<xmlattr>.Dot1X");
                sercap->security.remoteUserHandling = GetNodeIntValue(cap, "tds:Security.<xmlattr>.RemoteUserHandling");
                sercap->security.x_x002e509Token = GetNodeIntValue(cap, "tds:Security.<xmlattr>.X_509Token");
                sercap->security.samlToken = GetNodeIntValue(cap, "tds:Security.<xmlattr>.SAMLToken");
                sercap->security.kerberosToken = GetNodeIntValue(cap, "tds:Security.<xmlattr>.KerberosToken");
                sercap->security.usernameToken = GetNodeIntValue(cap, "tds:Security.<xmlattr>.UsernameToken");
                sercap->security.httpDigest = GetNodeIntValue(cap, "tds:Security.<xmlattr>.HttpDigest");
                sercap->security.relToken = GetNodeIntValue(cap, "tds:Security.<xmlattr>.RELToken");
                sercap->security.maxUsers = GetNodeIntValue(cap, "tds:Security.<xmlattr>.MaxUsers");
                sercap->security.maxUserNameLength = GetNodeIntValue(cap, "tds:Security.<xmlattr>.MaxUserNameLength");
                sercap->security.maxPasswordLength = GetNodeIntValue(cap, "tds:Security.<xmlattr>.MaxPasswordLength");

                // system
                sercap->system.discoveryResolve = GetNodeBoolValue(cap, "tds:System.<xmlattr>.DiscoveryResolve");
                sercap->system.discoveryBye = GetNodeBoolValue(cap, "tds:System.<xmlattr>.DiscoveryBye");
                sercap->system.remoteDiscovery = GetNodeBoolValue(cap, "tds:System.<xmlattr>.RemoteDiscovery");
                sercap->system.systemBackup = GetNodeBoolValue(cap, "tds:System.<xmlattr>.SystemBackup");
                sercap->system.systemLogging = GetNodeBoolValue(cap, "tds:System.<xmlattr>.SystemLogging");
                sercap->system.firmwareUpgrade = GetNodeBoolValue(cap, "tds:System.<xmlattr>.FirmwareUpgrade");
                sercap->system.httpFirmwareUpgrade = GetNodeBoolValue(cap, "tds:System.<xmlattr>.HttpFirmwareUpgrade");
                sercap->system.httpSystemBackup = GetNodeBoolValue(cap, "tds:System.<xmlattr>.HttpSystemBackup");
                sercap->system.httpSystemLogging = GetNodeBoolValue(cap, "tds:System.<xmlattr>.HttpSystemLogging");
                sercap->system.httpSupportInformation = GetNodeBoolValue(cap, "tds:System.<xmlattr>.HttpSupportInformation");
                sercap->system.storageConfiguration = GetNodeBoolValue(cap, "tds:System.<xmlattr>.StorageConfiguration");
                sercap->system.maxStorageConfigurations = GetNodeIntValue(cap, "tds:System.<xmlattr>.MaxStorageConfigurations");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetDeviceIOServiceCapabilitiesXml(const std::string &xmlObject, DeviceIOCapabilities_s *sercap)
        {
            if (sercap == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "deviceIOServiceCapabilities is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                std::string rootKey = "env:Envelope.env:Body.tmd:GetServiceCapabilitiesResponse";
                boost::property_tree::ptree cap;
                if (!GetChildNode(pt, cap, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find Capabilities node!, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                sercap->videoSources = GetNodeIntValue(cap, "tmd:Capabilities.<xmlattr>.VideoSources");
                sercap->videoOutputs = GetNodeIntValue(cap, "tmd:Capabilities.<xmlattr>.VideoOutputs");
                sercap->audioSources = GetNodeIntValue(cap, "tmd:Capabilities.<xmlattr>.AudioSources");
                sercap->audioOutputs = GetNodeIntValue(cap, "tmd:Capabilities.<xmlattr>.AudioOutputs");
                sercap->relayOutputs = GetNodeIntValue(cap, "tmd:Capabilities.<xmlattr>.RelayOutputs");
                sercap->digitalInputs = GetNodeIntValue(cap, "tmd:Capabilities.<xmlattr>.DigitalInputs");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetDeviceInformationXml(const std::string &xmlObject, DeviceInformation_s *deviceInformation)
        {
            if (deviceInformation == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "deviceInformation is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                std::string rootKey = "env:Envelope.env:Body.tds:GetDeviceInformationResponse";

                boost::property_tree::ptree deviceInformationRes;
                if (!GetChildNode(pt, deviceInformationRes, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find deviceInformationRes node!, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                deviceInformation->manufacturer = GetNodeStringValue(deviceInformationRes, "tds:Manufacturer");
                deviceInformation->model = GetNodeStringValue(deviceInformationRes, "tds:Model");
                deviceInformation->firmwareVersion = GetNodeStringValue(deviceInformationRes, "tds:FirmwareVersion");
                deviceInformation->serialNumber = GetNodeStringValue(deviceInformationRes, "tds:SerialNumber");
                deviceInformation->hardwareId = GetNodeStringValue(deviceInformationRes, "tds:HardwareId");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseSetNetworkInterfacesXml(const std::string &xmlObject, bool &reboot)
        {
            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                std::string rootKey = "env:Envelope.env:Body.tds:SetNetworkInterfacesResponse";
                reboot = GetNodeBoolValue(pt, "env:Envelope.env:Body.tds:SetNetworkInterfacesResponse.tds:RebootNeeded");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetNetworkInterfacesXml(const std::string &xmlObject, std::vector<NetworkInterface_s> *networkInterfaces)
        {
            if (networkInterfaces == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "networkInterfaces is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree networkInterfacesres;
                std::string rootKey = "env:Envelope.env:Body.tds:GetNetworkInterfacesResponse";
                if (!GetChildNode(pt, networkInterfacesres, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetNetworkInterfacesResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = networkInterfacesres.begin(); itr != networkInterfacesres.end(); itr++)
                {
                    NetworkInterface_s networkItf;
                    networkItf.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    networkItf.enabled = GetNodeBoolValue(itr->second, "tt:Enabled");

                    boost::property_tree::ptree info;
                    if (GetChildNode(itr->second, info, "tt:Info"))
                    {
                        networkItf.info = boost::make_shared<NetworkInterfaceInfo_s>();
                        networkItf.info->name = GetNodeStringValue(info, "tt:Name");
                        networkItf.info->hwAddress = GetNodeStringValue(info, "tt:HwAddress");
                        networkItf.info->mtu = GetNodeIntValue(info, "tt:MTU");
                    }

                    boost::property_tree::ptree link;
                    if (GetChildNode(itr->second, link, "tt:Link"))
                    {
                        networkItf.link = boost::make_shared<NetworkInterfaceLink_s>();
                        networkItf.link->interfaceType = GetNodeIntValue(link, "tt:InterfaceType");

                        networkItf.link->adminSettings.autoNegotiation = GetNodeBoolValue(link, "tt:AdminSettings.tt:AutoNegotiation");
                        networkItf.link->adminSettings.speed = GetNodeIntValue(link, "tt:AdminSettings.tt:Speed");
                        networkItf.link->adminSettings.duplex = StringToEnumDuplex(GetNodeStringValue(link, "tt:AdminSettings.tt:Duplex"));

                        networkItf.link->operSettings.autoNegotiation = GetNodeBoolValue(link, "tt:OperSettings.tt:AutoNegotiation");
                        networkItf.link->operSettings.speed = GetNodeIntValue(link, "tt:OperSettings.tt:Speed");
                        networkItf.link->operSettings.duplex = StringToEnumDuplex(GetNodeStringValue(link, "tt:OperSettings.tt:Duplex"));
                    }

                    boost::property_tree::ptree iPv4;
                    if (GetChildNode(itr->second, iPv4, "tt:IPv4"))
                    {
                        networkItf.iPv4 = boost::make_shared<IPv4NetworkInterface_s>();
                        networkItf.iPv4->enabled = GetNodeBoolValue(iPv4, "tt:Enabled");

                        boost::property_tree::ptree config;
                        if (!GetChildNode(iPv4, config, "tt:Config"))
                        {
                            ONVIF_CLIENT_PARSE_PRINT << "no find config node, xml : " << std::endl;
                            return -1;
                        }

                        for (boost::property_tree::ptree::iterator itr = config.begin(); itr != config.end(); itr++)
                        {
                            if (itr->first == "tt:DHCP")
                            {
                                networkItf.iPv4->config.dhcp = GetNodeBoolValue(itr->second, "");
                            }
                            else if (itr->first == "tt:LinkLocal")
                            {
                                networkItf.iPv4->config.linkLocal = boost::make_shared<PrefixedAddress_s>();
                                networkItf.iPv4->config.linkLocal->address = GetNodeStringValue(itr->second, "tt:Address");
                                networkItf.iPv4->config.linkLocal->prefixLength = GetNodeIntValue(itr->second, "tt:PrefixLength");
                            }
                            else if (itr->first == "tt:FromDHCP")
                            {
                                networkItf.iPv4->config.fromDHCP = boost::make_shared<PrefixedAddress_s>();
                                networkItf.iPv4->config.fromDHCP->address = GetNodeStringValue(itr->second, "tt:Address");
                                networkItf.iPv4->config.fromDHCP->prefixLength = GetNodeIntValue(itr->second, "tt:PrefixLength");
                            }
                            else if (itr->first == "tt:Manual")
                            {
                                PrefixedAddress_s prefixedAddress;
                                prefixedAddress.address = GetNodeStringValue(itr->second, "tt:Address");
                                prefixedAddress.prefixLength = GetNodeIntValue(itr->second, "tt:PrefixLength");
                                networkItf.iPv4->config.manual.push_back(prefixedAddress);
                            }
                        }

                        if (networkItf.iPv4->config.manual.size() > 0)
                        {
                            PrefixLengthToNetMask(networkItf.iPv4->config.netMaskAddr, networkItf.iPv4->config.manual[0].prefixLength);
                        }
                        else if (networkItf.iPv4->config.fromDHCP != nullptr)
                        {
                            PrefixLengthToNetMask(networkItf.iPv4->config.netMaskAddr, networkItf.iPv4->config.fromDHCP->prefixLength);
                        }
                    }

                    boost::property_tree::ptree iPv6;
                    if (GetChildNode(itr->second, iPv6, "tt:IPv6"))
                    {
                        networkItf.iPv6 = boost::make_shared<IPv6NetworkInterface_s>();
                        networkItf.iPv6->enabled = GetNodeBoolValue(iPv6, "tt:Enabled");

                        boost::property_tree::ptree config;
                        if (GetChildNode(iPv6, config, "tt:Config"))
                        {
                            networkItf.iPv6->config = boost::make_shared<IPv6Configuration_s>();
                            for (boost::property_tree::ptree::iterator itr = config.begin(); itr != config.end(); itr++)
                            {
                                if (itr->first == "tt:AcceptRouterAdvert")
                                {
                                    networkItf.iPv6->config->acceptRouterAdvert = GetNodeBoolValue(itr->second, "");
                                }
                                else if (itr->first == "tt:DHCP")
                                {
                                    networkItf.iPv6->config->dhcp = StringToEnumIPv6DHCPConfiguration(GetNodeStringValue(itr->second, ""));
                                }
                                else if (itr->first == "tt:Manual")
                                {
                                    PrefixedAddress_s prefixedAddress;
                                    prefixedAddress.address = GetNodeStringValue(itr->second, "tt:Address");
                                    prefixedAddress.prefixLength = GetNodeIntValue(itr->second, "tt:PrefixLength");
                                    networkItf.iPv6->config->manual.push_back(prefixedAddress);
                                }
                                else if (itr->first == "tt:LinkLocal")
                                {
                                    PrefixedAddress_s prefixedAddress;
                                    prefixedAddress.address = GetNodeStringValue(itr->second, "tt:Address");
                                    prefixedAddress.prefixLength = GetNodeIntValue(itr->second, "tt:PrefixLength");
                                    networkItf.iPv6->config->linkLocal.push_back(prefixedAddress);
                                }
                                else if (itr->first == "tt:FromDHCP")
                                {
                                    PrefixedAddress_s prefixedAddress;
                                    prefixedAddress.address = GetNodeStringValue(itr->second, "tt:Address");
                                    prefixedAddress.prefixLength = GetNodeIntValue(itr->second, "tt:PrefixLength");
                                    networkItf.iPv6->config->fromDHCP.push_back(prefixedAddress);
                                }
                                else if (itr->first == "tt:FromRA")
                                {
                                    PrefixedAddress_s prefixedAddress;
                                    prefixedAddress.address = GetNodeStringValue(itr->second, "tt:Address");
                                    prefixedAddress.prefixLength = GetNodeIntValue(itr->second, "tt:PrefixLength");
                                    networkItf.iPv6->config->fromRA.push_back(prefixedAddress);
                                }
                            }
                        }
                    }

                    networkInterfaces->push_back(networkItf);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetSystemDateAndTimeXml(const std::string &xmlObject, SystemDateTime_s *systemDateTime)
        {
            if (systemDateTime == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "systemDateTime is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree systemDateAndTime;
                std::string rootKey = "env:Envelope.env:Body.tds:GetSystemDateAndTimeResponse.tds:SystemDateAndTime";
                if (!GetChildNode(pt, systemDateAndTime, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find SystemDateAndTime node" << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = systemDateAndTime.begin(); itr != systemDateAndTime.end(); itr++)
                {
                    if (itr->first == "tt:DateTimeType")
                    {
                        systemDateTime->dateTimeType = StringToEnumDateTimeType(GetNodeStringValue(itr->second, ""));
                    }
                    else if (itr->first == "tt:DaylightSavings")
                    {
                        systemDateTime->daylightSavings = GetNodeBoolValue(itr->second, "");
                    }
                    else if (itr->first == "tt:TimeZone")
                    {
                        systemDateTime->timeZone = boost::make_shared<TimeZone_s>();
                        systemDateTime->timeZone->tz = GetNodeStringValue(itr->second, "tt:TZ");
                    }
                    else if (itr->first == "tt:UTCDateTime")
                    {
                        systemDateTime->utcDateTime = boost::make_shared<DateTime_s>();
                        systemDateTime->utcDateTime->time.hour = GetNodeIntValue(itr->second, "tt:Time.tt:Hour");
                        systemDateTime->utcDateTime->time.minute = GetNodeIntValue(itr->second, "tt:Time.tt:Minute");
                        systemDateTime->utcDateTime->time.second = GetNodeIntValue(itr->second, "tt:Time.tt:Second");

                        systemDateTime->utcDateTime->date.year = GetNodeIntValue(itr->second, "tt:Date.tt:Year");
                        systemDateTime->utcDateTime->date.month = GetNodeIntValue(itr->second, "tt:Date.tt:Month");
                        systemDateTime->utcDateTime->date.day = GetNodeIntValue(itr->second, "tt:Date.tt:Day");
                    }
                    else if (itr->first == "tt:LocalDateTime")
                    {
                        systemDateTime->localDateTime = boost::make_shared<DateTime_s>();
                        systemDateTime->localDateTime->time.hour = GetNodeIntValue(itr->second, "tt:Time.tt:Hour");
                        systemDateTime->localDateTime->time.minute = GetNodeIntValue(itr->second, "tt:Time.tt:Minute");
                        systemDateTime->localDateTime->time.second = GetNodeIntValue(itr->second, "tt:Time.tt:Second");

                        systemDateTime->localDateTime->date.year = GetNodeIntValue(itr->second, "tt:Date.tt:Year");
                        systemDateTime->localDateTime->date.month = GetNodeIntValue(itr->second, "tt:Date.tt:Month");
                        systemDateTime->localDateTime->date.day = GetNodeIntValue(itr->second, "tt:Date.tt:Day");
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetNetworkProtocolsXml(const std::string &xmlObject, std::vector<NetworkProtocol_s> *networkProtocols)
        {
            if (networkProtocols == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "networkProtocols is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getNetworkProtocolsResponse;
                std::string rootKey = "env:Envelope.env:Body.tds:GetNetworkProtocolsResponse";
                if (!GetChildNode(pt, getNetworkProtocolsResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find SystemDateAndTime node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getNetworkProtocolsResponse.begin(); itr != getNetworkProtocolsResponse.end(); itr++)
                {
                    NetworkProtocol_s networkProtocol;
                    networkProtocol.name = StringToEnumNetworkProtocolType(GetNodeStringValue(itr->second, "tt:Name"));
                    networkProtocol.enabled = GetNodeBoolValue(itr->second, "tt:Enabled");
                    int port = GetNodeIntValue(itr->second, "tt:Port");
                    networkProtocol.port.push_back(port);
                    networkProtocols->push_back(networkProtocol);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetUsersXml(const std::string &xmlObject, std::vector<UserInfo_s> *userInfos)
        {
            if (userInfos == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "userInfos is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }
            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree users;
                std::string rootKey = "env:Envelope.env:Body.tds:GetUsersResponse";
                if (!GetChildNode(pt, users, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find SystemDateAndTime node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = users.begin(); itr != users.end(); itr++)
                {
                    UserInfo_s userInfo;
                    userInfo.name = GetNodeStringValue(itr->second, "tt:Username");
                    userInfo.password = GetNodeStringValue(itr->second, "tt:Password");
                    userInfo.userLevel = StringToEnumUserLevel(GetNodeStringValue(itr->second, "tt:UserLevel"));
                    userInfos->push_back(userInfo);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetDnsXml(const std::string &xmlObject, DnsInformation_s *dnsInformation)
        {
            if (dnsInformation == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "dnsInformation is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }
            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree dnsInfo;
                std::string rootKey = "env:Envelope.env:Body.tds:GetDNSResponse.tds:DNSInformation";
                if (!GetChildNode(pt, dnsInfo, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find SystemDateAndTime node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = dnsInfo.begin(); itr != dnsInfo.end(); itr++)
                {
                    if (itr->first == "tt:FromDHCP")
                    {
                        dnsInformation->fromDhcp = GetNodeBoolValue(itr->second, "");
                    }
                    else if (itr->first == "tt:SearchDomain")
                    {
                        std::string searchDomain = GetNodeStringValue(itr->second, "");
                        dnsInformation->searchDomain.push_back(searchDomain);
                    }
                    else if (itr->first == "tt:DNSFromDHCP")
                    {
                        IpAddress_s ipAddress;
                        ipAddress.type = StringToEnumIpType(GetNodeStringValue(itr->second, "tt:Type"));
                        ipAddress.ipv4Address = GetNodeStringValue(itr->second, "tt:IPv4Address");
                        ipAddress.ipv6Address = GetNodeStringValue(itr->second, "tt:IPv6Address");
                        dnsInformation->dnsFromDhcp.push_back(ipAddress);
                    }
                    else if (itr->first == "tt:DNSManual")
                    {
                        IpAddress_s ipAddress;
                        ipAddress.type = StringToEnumIpType(GetNodeStringValue(itr->second, "tt:Type"));
                        ipAddress.ipv4Address = GetNodeStringValue(itr->second, "tt:IPv4Address");
                        ipAddress.ipv6Address = GetNodeStringValue(itr->second, "tt:IPv6Address");
                        dnsInformation->dnsManual.push_back(ipAddress);
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetDigitalInputsXml(const std::string &xmlObject, std::vector<DigitalInputs_s> *digitalInputs)
        {
            if (digitalInputs == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "relayOutputs is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree GetDigitalInputsNode;
                std::string rootKey = "env:Envelope.env:Body.tmd:GetDigitalInputsResponse";
                if (!GetChildNode(pt, GetDigitalInputsNode, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetDigitalInputsNode node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = GetDigitalInputsNode.begin(); itr != GetDigitalInputsNode.end(); itr++)
                {
                    DigitalInputs_s digitalInput;

                    digitalInput.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    digitalInput.state = StringToEnumAlarmIoState(GetNodeStringValue(itr->second, "<xmlattr>.IdleState"));

                    digitalInputs->push_back(digitalInput);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetRelayOutputsXml(const std::string &xmlObject, std::vector<RelayOutput_s> *relayOutputs)
        {
            if (relayOutputs == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "relayOutputs is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getRelayOutputsResponse;
                std::string rootKey = "env:Envelope.env:Body.tds:GetRelayOutputsResponse";
                if (!GetChildNode(pt, getRelayOutputsResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetRelayOutputsResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getRelayOutputsResponse.begin(); itr != getRelayOutputsResponse.end(); itr++)
                {
                    RelayOutput_s relayOutput;

                    relayOutput.relayOutputToken = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    relayOutput.relayOutputSettings.mode = StringToEnumRelayMode(GetNodeStringValue(itr->second, "tt:Properties.tt:Mode"));
                    relayOutput.relayOutputSettings.delayTime = GetNodeStringValue(itr->second, "tt:Properties.tt:DelayTime");
                    relayOutput.relayOutputSettings.idleState = StringToEnumAlarmIoState(GetNodeStringValue(itr->second, "tt:Properties.tt:IdleState"));

                    relayOutputs->push_back(relayOutput);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetNetworkDefaultGatewayXml(const std::string &xmlObject, NetworkDefaultGateway_s *networkDefaultGateway)
        {
            if (networkDefaultGateway == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "networkDefaultGateway is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree networkDefaultGatewayNode;
                std::string networkDefaultGatewayKey = "env:Envelope.env:Body.tds:GetNetworkDefaultGatewayResponse";
                if (!GetChildNode(pt, networkDefaultGatewayNode, networkDefaultGatewayKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetNetworkDefaultGatewayResponse, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = networkDefaultGatewayNode.begin(); itr != networkDefaultGatewayNode.end(); itr++)
                {
                    std::string ipv4Address = GetNodeStringValue(itr->second, "tt:IPv4Address");
                    if (!ipv4Address.empty())
                    {
                        networkDefaultGateway->ipv4Address.push_back(ipv4Address);
                    }

                    std::string ipv6Address = GetNodeStringValue(itr->second, "tt:IPv6Address");
                    if (!ipv6Address.empty())
                    {
                        networkDefaultGateway->ipv6Address.push_back(ipv6Address);
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseStartFirmwareUpgradeXml(const std::string &xmlObject, std::string *uri)
        {
            if (uri == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "uri is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                *(uri) = GetNodeStringValue(pt, "env:Envelope.env:Body.tds:StartFirmwareUpgradeResponse.tds:UploadUri");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaProfilesXml(const std::string &xmlObject, std::vector<Profile_s> *profiles)
        {
            if (profiles == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "profiles is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }
            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getProfilesResponse;
                std::string rootKey = "env:Envelope.env:Body.trt:GetProfilesResponse";
                if (!GetChildNode(pt, getProfilesResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find profiles node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getProfilesResponse.begin(); itr != getProfilesResponse.end(); itr++)
                {
                    Profile_s profile;
                    profile.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    profile.fixed = GetNodeBoolValue(itr->second, "<xmlattr>.fixed");
                    profile.name = GetNodeStringValue(itr->second, "tt:Name");

                    boost::property_tree::ptree vSrcConf;
                    if (GetChildNode(itr->second, vSrcConf, "tt:VideoSourceConfiguration"))
                    {
                        profile.vSrcConf = boost::make_shared<VideoSourceConf_s>();
                        profile.vSrcConf->token = GetNodeStringValue(vSrcConf, "<xmlattr>.token");
                        profile.vSrcConf->name = GetNodeStringValue(vSrcConf, "tt:Name");
                        profile.vSrcConf->sourceToken = GetNodeStringValue(vSrcConf, "tt:SourceToken");
                    }

                    boost::property_tree::ptree audioSourceConfiguration;
                    if (GetChildNode(itr->second, audioSourceConfiguration, "tt:AudioSourceConfiguration"))
                    {
                        profile.aSrcConf = boost::make_shared<AudioSourceConfiguration_s>();
                        profile.aSrcConf->token = GetNodeStringValue(audioSourceConfiguration, "<xmlattr>.token");
                        profile.aSrcConf->name = GetNodeStringValue(audioSourceConfiguration, "tt:Name");
                        profile.aSrcConf->sourceToken = GetNodeStringValue(audioSourceConfiguration, "tt:SourceToken");
                    }

                    boost::property_tree::ptree vEncConf;
                    if (GetChildNode(itr->second, vEncConf, "tt:VideoEncoderConfiguration"))
                    {
                        profile.vEncConf = boost::make_shared<VideoEncConf_s>();
                        profile.vEncConf->token = GetNodeStringValue(vEncConf, "<xmlattr>.token");
                        profile.vEncConf->name = GetNodeStringValue(vEncConf, "tt:Name");
                        profile.vEncConf->videoEncoding = StringToEnumVideoEncoding(GetNodeStringValue(vEncConf, "tt:Encoding"));
                    }

                    boost::property_tree::ptree aEncConf;
                    if (GetChildNode(itr->second, aEncConf, "tt:AudioEncoderConfiguration"))
                    {
                        profile.aEncConf = boost::make_shared<AudioEncConf_s>();
                        profile.aEncConf->token = GetNodeStringValue(aEncConf, "<xmlattr>.token");
                        profile.aEncConf->name = GetNodeStringValue(aEncConf, "tt:Name");
                        profile.aEncConf->encoding = StringToEnumAudioEncoding(GetNodeStringValue(aEncConf, "tt:Encoding"));
                    }

                    boost::property_tree::ptree vAnalConf;
                    if (GetChildNode(itr->second, vAnalConf, "tt:VideoAnalyticsConfiguration"))
                    {
                        profile.vAnalConf = boost::make_shared<VideoAnalyticsConfiguration_s>();
                        profile.vAnalConf->token = GetNodeStringValue(vAnalConf, "<xmlattr>.token");
                        profile.vAnalConf->name = GetNodeStringValue(vAnalConf, "tt:Name");
                    }

                    boost::property_tree::ptree ptzConfiguration;
                    if (GetChildNode(itr->second, ptzConfiguration, "tt:PTZConfiguration"))
                    {
                        profile.ptzConfiguration = boost::make_shared<PtzConfiguration_s>();
                        profile.ptzConfiguration->token = GetNodeStringValue(ptzConfiguration, "<xmlattr>.token");
                        profile.ptzConfiguration->name = GetNodeStringValue(ptzConfiguration, "tt:Name");
                    }

                    boost::property_tree::ptree metadataConfiguration;
                    if (GetChildNode(itr->second, metadataConfiguration, "tt:MetadataConfiguration"))
                    {
                        profile.metadataConfiguration = boost::make_shared<MetadataConfiguration_s>();
                        profile.metadataConfiguration->token = GetNodeStringValue(metadataConfiguration, "<xmlattr>.token");
                        profile.metadataConfiguration->name = GetNodeStringValue(metadataConfiguration, "tt:Name");
                    }

                    boost::property_tree::ptree profileExtension;
                    if (GetChildNode(itr->second, profileExtension, "tt:Extension"))
                    {
                        profile.profileExtension = boost::make_shared<ProfileExtension_s>();

                        boost::property_tree::ptree audioOutputConfiguration;
                        if (GetChildNode(profileExtension, audioOutputConfiguration, "tt:AudioOutputConfiguration"))
                        {
                            profile.profileExtension->audioOutputConfiguration = boost::make_shared<AudioOutputConfiguration_s>();
                            profile.profileExtension->audioOutputConfiguration->token = GetNodeStringValue(audioOutputConfiguration, "<xmlattr>.token");
                            profile.profileExtension->audioOutputConfiguration->name = GetNodeStringValue(audioOutputConfiguration, "tt:Name");
                        }

                        boost::property_tree::ptree audioDecoderConfiguration;
                        if (GetChildNode(profileExtension, audioDecoderConfiguration, "tt:AudioDecoderConfiguration"))
                        {
                            profile.profileExtension->audioDecoderConfiguration = boost::make_shared<AudioDecoderConfiguration_s>();
                            profile.profileExtension->audioDecoderConfiguration->token = GetNodeStringValue(audioDecoderConfiguration, "<xmlattr>.token");
                            profile.profileExtension->audioDecoderConfiguration->name = GetNodeStringValue(audioDecoderConfiguration, "tt:Name");
                        }
                    }

                    profiles->push_back(profile);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaServiceCapabilitiesXml(const std::string &xmlObject, MediaCapabilities_s *mediaCapabilities)
        {
            if (mediaCapabilities == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "mediaCapabilities is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                mediaCapabilities->snapshotUri = GetNodeBoolValue(pt, "env:Envelope.env:Body.trt:GetServiceCapabilitiesResponse.trt:Capabilities.<xmlattr>.SnapshotUri");
                mediaCapabilities->rotation = GetNodeBoolValue(pt, "env:Envelope.env:Body.trt:GetServiceCapabilitiesResponse.trt:Capabilities.<xmlattr>.Rotation");
                mediaCapabilities->videoSourceMode = GetNodeBoolValue(pt, "env:Envelope.env:Body.trt:GetServiceCapabilitiesResponse.trt:Capabilities.<xmlattr>.VideoSourceMode");
                mediaCapabilities->osd = GetNodeBoolValue(pt, "env:Envelope.env:Body.trt:GetServiceCapabilitiesResponse.trt:Capabilities.<xmlattr>.OSD");

                boost::property_tree::ptree streamingCapabilitiesNode;
                std::string streamingCapabilitiesKey = "env:Envelope.env:Body.trt:GetServiceCapabilitiesResponse.trt:Capabilities.trt:StreamingCapabilities";
                if (GetChildNode(pt, streamingCapabilitiesNode, streamingCapabilitiesKey))
                {
                    mediaCapabilities->streamingCapabilities = boost::make_shared<StreamingCapabilities_s>();
                    mediaCapabilities->streamingCapabilities->rtpMulticast = GetNodeBoolValue(streamingCapabilitiesNode, "<xmlattr>.RTPMulticast");
                    mediaCapabilities->streamingCapabilities->rtpUscoreTcp = GetNodeBoolValue(streamingCapabilitiesNode, "<xmlattr>.RTP_TCP");
                    mediaCapabilities->streamingCapabilities->rtpUscoreRtspUscoreTcp = GetNodeBoolValue(streamingCapabilitiesNode, "<xmlattr>.RTP_RTSP_TCP");
                    mediaCapabilities->streamingCapabilities->nonAggregateControl = GetNodeBoolValue(streamingCapabilitiesNode, "<xmlattr>.NonAggregateControl");
                    mediaCapabilities->streamingCapabilities->noRtspStreaming = GetNodeBoolValue(streamingCapabilitiesNode, "<xmlattr>.NoRTSPStreaming");
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetVideoSourcesXml(const std::string &xmlObject, std::vector<VideoSource_s> *videoSources)
        {
            if (videoSources == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "videoSources is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getVideoSourcesResponse;
                std::string rootKey = "env:Envelope.env:Body.trt:GetVideoSourcesResponse";
                if (!GetChildNode(pt, getVideoSourcesResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetVideoSourcesResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getVideoSourcesResponse.begin(); itr != getVideoSourcesResponse.end(); itr++)
                {
                    VideoSource_s videoSource;
                    videoSource.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    videoSources->push_back(videoSource);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaStreamUriXml(const std::string &xmlObject, std::string *url)
        {
            if (url == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "url is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                *(url) = GetNodeStringValue(pt, "env:Envelope.env:Body.trt:GetStreamUriResponse.trt:MediaUri.tt:Uri");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaVideoEncoderConfigurationXml(const std::string &xmlObject, VideoEncConf_s *vEncConf)
        {
            if (vEncConf == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "vEncConf is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree videoEncoderConfigurationNode;
                std::string rootKey = "env:Envelope.env:Body.trt:GetVideoEncoderConfigurationResponse.trt:Configuration";
                if (!GetChildNode(pt, videoEncoderConfigurationNode, rootKey))
                {
                    return PARSEXML_SUCCESS;
                }

                vEncConf->token = GetNodeStringValue(videoEncoderConfigurationNode, "<xmlattr>.token");
                vEncConf->name = GetNodeStringValue(videoEncoderConfigurationNode, "tt:Name");
                vEncConf->useCount = GetNodeIntValue(videoEncoderConfigurationNode, "tt:UseCount");
                vEncConf->guaranteedFrameRate = GetNodeBoolValue(videoEncoderConfigurationNode, "<xmlattr>.GuaranteedFrameRate");

                std::string videoEncoding = GetNodeStringValue(videoEncoderConfigurationNode, "tt:Encoding");
                vEncConf->videoEncoding = StringToEnumVideoEncoding(videoEncoding);

                vEncConf->resolution.width = GetNodeIntValue(videoEncoderConfigurationNode, "tt:Resolution.tt:Width");
                vEncConf->resolution.height = GetNodeIntValue(videoEncoderConfigurationNode, "tt:Resolution.tt:Height");

                float quality = StringToFloat(GetNodeStringValue(videoEncoderConfigurationNode, "tt:Quality"));
                vEncConf->quality = quality;

                boost::property_tree::ptree rateControl;
                std::string rateControlKey = "tt:RateControl";
                if (GetChildNode(videoEncoderConfigurationNode, rateControl, rateControlKey))
                {
                    vEncConf->rateControl = boost::make_shared<VideoRateControl_s>();
                    vEncConf->rateControl->frameRateLimit = GetNodeIntValue(rateControl, "tt:FrameRateLimit");
                    vEncConf->rateControl->encodingInterval = GetNodeIntValue(rateControl, "tt:EncodingInterval");
                    vEncConf->rateControl->bitrateLimit = GetNodeIntValue(rateControl, "tt:BitrateLimit");
                }

                boost::property_tree::ptree h264;
                std::string h264Key = "tt:H264";
                if (GetChildNode(videoEncoderConfigurationNode, h264, h264Key))
                {
                    vEncConf->h264 = boost::make_shared<H264Configuration_s>();
                    vEncConf->h264->govLength = GetNodeIntValue(h264, "tt:GovLength");

                    std::string h264Profile = GetNodeStringValue(h264, "tt:H264Profile");
                    vEncConf->h264->h264Profile = StringToEnumH264Profile(h264Profile);
                }

                boost::property_tree::ptree mpeg4;
                std::string mpeg4Key = "tt:MPEG4";
                if (GetChildNode(videoEncoderConfigurationNode, mpeg4, mpeg4Key))
                {
                    vEncConf->mpeg4 = boost::make_shared<Mpeg4Configuration_s>();
                    vEncConf->mpeg4->govLength = GetNodeIntValue(mpeg4, "tt:GovLength");

                    std::string mpeg4Profile = GetNodeStringValue(mpeg4, "tt:Mpeg4Profile");
                    vEncConf->mpeg4->mpeg4Profile = StringToEnumMpeg4Profile(mpeg4Profile);
                }

                boost::property_tree::ptree multicast;
                if (GetChildNode(videoEncoderConfigurationNode, multicast, "tt:Multicast"))
                {
                    vEncConf->multicast = boost::make_shared<MulticastConfiguration_s>();
                    vEncConf->multicast->port = GetNodeIntValue(multicast, "tt:Port");
                    vEncConf->multicast->ttl = GetNodeIntValue(multicast, "tt:TTL");
                    vEncConf->multicast->autoStart = GetNodeBoolValue(multicast, "tt:AutoStart");

                    vEncConf->multicast->address.type = StringToEnumIpType(GetNodeStringValue(multicast, "tt:Address.tt:Type"));
                    vEncConf->multicast->address.ipv4Address = GetNodeStringValue(multicast, "tt:Address.tt:IPv4Address");
                    vEncConf->multicast->address.ipv6Address = GetNodeStringValue(multicast, "tt:Address.tt:IPv6Address");
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaVideoEncoderConfigurationsXml(const std::string &xmlObject, std::vector<VideoEncConf_s> *videoEncoderConfigurations)
        {
            if (videoEncoderConfigurations == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "videoEncoderConfigurations is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getVideoEncoderConfigurationsResponse;
                std::string rootKey = "env:Envelope.env:Body.trt:GetVideoEncoderConfigurationsResponse";
                if (!GetChildNode(pt, getVideoEncoderConfigurationsResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetVideoEncoderConfigurationsResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getVideoEncoderConfigurationsResponse.begin(); itr != getVideoEncoderConfigurationsResponse.end(); itr++)
                {
                    VideoEncConf_s vEncConf;

                    vEncConf.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    vEncConf.name = GetNodeStringValue(itr->second, "tt:Name");
                    vEncConf.useCount = GetNodeIntValue(itr->second, "tt:UseCount");
                    vEncConf.guaranteedFrameRate = GetNodeBoolValue(itr->second, "<xmlattr>.GuaranteedFrameRate");

                    std::string videoEncoding = GetNodeStringValue(itr->second, "tt:Encoding");
                    vEncConf.videoEncoding = StringToEnumVideoEncoding(videoEncoding);

                    vEncConf.resolution.width = GetNodeIntValue(itr->second, "tt:Resolution.tt:Width");
                    vEncConf.resolution.height = GetNodeIntValue(itr->second, "tt:Resolution.tt:Height");

                    float quality = StringToFloat(GetNodeStringValue(itr->second, "tt:Quality"));
                    vEncConf.quality = quality;

                    boost::property_tree::ptree rateControl;
                    std::string rateControlKey = "tt:RateControl";
                    if (GetChildNode(itr->second, rateControl, rateControlKey))
                    {
                        vEncConf.rateControl = boost::make_shared<VideoRateControl_s>();
                        vEncConf.rateControl->frameRateLimit = GetNodeIntValue(rateControl, "tt:FrameRateLimit");
                        vEncConf.rateControl->encodingInterval = GetNodeIntValue(rateControl, "tt:EncodingInterval");
                        vEncConf.rateControl->bitrateLimit = GetNodeIntValue(rateControl, "tt:BitrateLimit");
                    }

                    boost::property_tree::ptree h264;
                    std::string h264Key = "tt:H264";
                    if (GetChildNode(itr->second, h264, h264Key))
                    {
                        vEncConf.h264 = boost::make_shared<H264Configuration_s>();
                        vEncConf.h264->govLength = GetNodeIntValue(h264, "tt:GovLength");

                        std::string h264Profile = GetNodeStringValue(h264, "tt:H264Profile");
                        vEncConf.h264->h264Profile = StringToEnumH264Profile(h264Profile);
                    }

                    boost::property_tree::ptree mpeg4;
                    std::string mpeg4Key = "tt:MPEG4";
                    if (GetChildNode(itr->second, mpeg4, mpeg4Key))
                    {
                        vEncConf.mpeg4 = boost::make_shared<Mpeg4Configuration_s>();
                        vEncConf.mpeg4->govLength = GetNodeIntValue(mpeg4, "tt:GovLength");

                        std::string mpeg4Profile = GetNodeStringValue(mpeg4, "tt:Mpeg4Profile");
                        vEncConf.mpeg4->mpeg4Profile = StringToEnumMpeg4Profile(mpeg4Profile);
                    }

                    boost::property_tree::ptree multicast;
                    if (GetChildNode(itr->second, multicast, "tt:Multicast"))
                    {
                        vEncConf.multicast = boost::make_shared<MulticastConfiguration_s>();
                        vEncConf.multicast->port = GetNodeIntValue(multicast, "tt:Port");
                        vEncConf.multicast->ttl = GetNodeIntValue(multicast, "tt:TTL");
                        vEncConf.multicast->autoStart = GetNodeBoolValue(multicast, "tt:AutoStart");

                        vEncConf.multicast->address.type = StringToEnumIpType(GetNodeStringValue(multicast, "tt:Address.tt:Type"));
                        vEncConf.multicast->address.ipv4Address = GetNodeStringValue(multicast, "tt:Address.tt:IPv4Address");
                        vEncConf.multicast->address.ipv6Address = GetNodeStringValue(multicast, "tt:Address.tt:IPv6Address");
                    }

                    videoEncoderConfigurations->push_back(vEncConf);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaAudioEncoderConfigurationXml(const std::string &xmlObject, AudioEncConf_s *aEncConf)
        {
            if (aEncConf == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "aEncConf is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                aEncConf->token = GetNodeStringValue(pt, "env:Envelope.env:Body.trt:GetAudioEncoderConfigurationResponse.trt:Configuration.<xmlattr>.token");
                aEncConf->name = GetNodeStringValue(pt, "env:Envelope.env:Body.trt:GetAudioEncoderConfigurationResponse.trt:Configuration.tt:Name");
                std::string encoding = GetNodeStringValue(pt, "env:Envelope.env:Body.trt:GetAudioEncoderConfigurationResponse.trt:Configuration.tt:Encoding");
                aEncConf->encoding = StringToEnumAudioEncoding(encoding);
                aEncConf->bitrate = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetAudioEncoderConfigurationResponse.trt:Configuration.tt:Bitrate");
                aEncConf->sampleRate = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetAudioEncoderConfigurationResponse.trt:Configuration.tt:SampleRate");

                boost::property_tree::ptree multicast;
                if (GetChildNode(pt, multicast, "env:Envelope.env:Body.trt:GetAudioEncoderConfigurationResponse.tt:Multicast"))
                {
                    aEncConf->multicast = boost::make_shared<MulticastConfiguration_s>();
                    aEncConf->multicast->port = GetNodeIntValue(multicast, "tt:Port");
                    aEncConf->multicast->ttl = GetNodeIntValue(multicast, "tt:TTL");
                    aEncConf->multicast->autoStart = GetNodeBoolValue(multicast, "tt:AutoStart");

                    aEncConf->multicast->address.type = StringToEnumIpType(GetNodeStringValue(multicast, "tt:Address.tt:Type"));
                    aEncConf->multicast->address.ipv4Address = GetNodeStringValue(multicast, "tt:Address.tt:IPv4Address");
                    aEncConf->multicast->address.ipv6Address = GetNodeStringValue(multicast, "tt:Address.tt:IPv6Address");
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaAudioEncoderConfigurationsXml(const std::string &xmlObject, std::vector<AudioEncConf_s> *audioEncoderConfigurations)
        {
            if (audioEncoderConfigurations == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "audioEncoderConfigurations is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getAudioEncoderConfigurationsResponse;
                std::string rootKey = "env:Envelope.env:Body.trt:GetAudioEncoderConfigurationsResponse";
                if (!GetChildNode(pt, getAudioEncoderConfigurationsResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetAudioEncoderConfigurationsResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getAudioEncoderConfigurationsResponse.begin(); itr != getAudioEncoderConfigurationsResponse.end(); itr++)
                {
                    AudioEncConf_s aEncConf;

                    aEncConf.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    aEncConf.name = GetNodeStringValue(itr->second, "tt:Name");
                    std::string encoding = GetNodeStringValue(itr->second, "tt:Encoding");
                    aEncConf.encoding = StringToEnumAudioEncoding(encoding);
                    aEncConf.bitrate = GetNodeIntValue(itr->second, "tt:Bitrate");
                    aEncConf.sampleRate = GetNodeIntValue(itr->second, "tt:SampleRate");

                    boost::property_tree::ptree multicast;
                    if (GetChildNode(itr->second, multicast, "tt:Multicast"))
                    {
                        aEncConf.multicast = boost::make_shared<MulticastConfiguration_s>();
                        aEncConf.multicast->port = GetNodeIntValue(multicast, "tt:Port");
                        aEncConf.multicast->ttl = GetNodeIntValue(multicast, "tt:TTL");
                        aEncConf.multicast->autoStart = GetNodeBoolValue(multicast, "tt:AutoStart");

                        aEncConf.multicast->address.type = StringToEnumIpType(GetNodeStringValue(multicast, "tt:Address.tt:Type"));
                        aEncConf.multicast->address.ipv4Address = GetNodeStringValue(multicast, "tt:Address.tt:IPv4Address");
                        aEncConf.multicast->address.ipv6Address = GetNodeStringValue(multicast, "tt:Address.tt:IPv6Address");
                    }

                    audioEncoderConfigurations->push_back(aEncConf);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaVideoEncOptnsXml(const std::string &xmlObject, VideoEncOpts_s *videoEncOpts)
        {
            if (videoEncOpts == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "videoEncOpts is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                // videoEncOpts->guaranteedFrameRateSupported = GetNodeBoolValue(pt, "env:Envelope.env:Body.trt:GetVideoEncoderConfigurationOptionsResponse.trt:Options.<xmlattr>.GuaranteedFrameRateSupported");
                videoEncOpts->qualityRange.min = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetVideoEncoderConfigurationOptionsResponse.trt:Options.tt:QualityRange.tt:Min");
                videoEncOpts->qualityRange.max = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetVideoEncoderConfigurationOptionsResponse.trt:Options.tt:QualityRange.tt:Max");

                boost::property_tree::ptree jpeg;
                std::string jpegKey = "env:Envelope.env:Body.trt:GetVideoEncoderConfigurationOptionsResponse.trt:Options.tt:JPEG";
                if (GetChildNode(pt, jpeg, jpegKey))
                {
                    videoEncOpts->jpeg = boost::make_shared<JpegOptions_s>();

                    for (boost::property_tree::ptree::iterator itr = jpeg.begin(); itr != jpeg.end(); itr++)
                    {
                        if (itr->first == "tt:ResolutionsAvailable")
                        {
                            Resolution_s resolution;
                            resolution.width = GetNodeIntValue(itr->second, "tt:Width");
                            resolution.height = GetNodeIntValue(itr->second, "tt:Height");
                            videoEncOpts->jpeg->resolutions.push_back(resolution);
                        }
                        else if (itr->first == "tt:FrameRateRange")
                        {
                            videoEncOpts->jpeg->frameRateRange.min = GetNodeIntValue(itr->second, "tt:Min");
                            videoEncOpts->jpeg->frameRateRange.max = GetNodeIntValue(itr->second, "tt:Max");
                        }
                        else if (itr->first == "tt:EncodingIntervalRange")
                        {
                            videoEncOpts->jpeg->encodingIntervalRange.min = GetNodeIntValue(itr->second, "tt:Min");
                            videoEncOpts->jpeg->encodingIntervalRange.max = GetNodeIntValue(itr->second, "tt:Max");
                        }
                    }
                }

                boost::property_tree::ptree mpeg4;
                std::string mpeg4Key = "env:Envelope.env:Body.trt:GetVideoEncoderConfigurationOptionsResponse.trt:Options.tt:JPEG";
                if (GetChildNode(pt, mpeg4, mpeg4Key))
                {
                    videoEncOpts->mpeg4 = boost::make_shared<Mpeg4Options_s>();

                    for (boost::property_tree::ptree::iterator itr = mpeg4.begin(); itr != mpeg4.end(); itr++)
                    {
                        if (itr->first == "tt:ResolutionsAvailable")
                        {
                            Resolution_s resolution;
                            resolution.width = GetNodeIntValue(itr->second, "tt:Width");
                            resolution.height = GetNodeIntValue(itr->second, "tt:Height");
                            videoEncOpts->mpeg4->resolutions.push_back(resolution);
                        }
                        else if (itr->first == "tt:FrameRateRange")
                        {
                            videoEncOpts->mpeg4->frameRateRange.min = GetNodeIntValue(itr->second, "tt:Min");
                            videoEncOpts->mpeg4->frameRateRange.max = GetNodeIntValue(itr->second, "tt:Max");
                        }
                        else if (itr->first == "tt:EncodingIntervalRange")
                        {
                            videoEncOpts->mpeg4->encodingIntervalRange.min = GetNodeIntValue(itr->second, "tt:Min");
                            videoEncOpts->mpeg4->encodingIntervalRange.max = GetNodeIntValue(itr->second, "tt:Max");
                        }
                        else if (itr->first == "tt:GovLengthRange")
                        {
                            videoEncOpts->mpeg4->govLengthRange.min = GetNodeIntValue(itr->second, "tt:Min");
                            videoEncOpts->mpeg4->govLengthRange.max = GetNodeIntValue(itr->second, "tt:Max");
                        }
                        else if (itr->first == "tt:Mpeg4ProfilesSupported")
                        {
                            enum Mpeg4Profile_e profile = StringToEnumMpeg4Profile(GetNodeStringValue(itr->second, ""));
                            videoEncOpts->mpeg4->mpeg4ProfilesSupported.push_back(profile);
                        }
                    }
                }

                boost::property_tree::ptree h264;
                std::string h264Key = "env:Envelope.env:Body.trt:GetVideoEncoderConfigurationOptionsResponse.trt:Options.tt:H264";
                if (GetChildNode(pt, h264, h264Key))
                {
                    videoEncOpts->h264 = boost::make_shared<H264Options_s>();

                    for (boost::property_tree::ptree::iterator itr = h264.begin(); itr != h264.end(); itr++)
                    {
                        if (itr->first == "tt:ResolutionsAvailable")
                        {
                            Resolution_s resolution;
                            resolution.width = GetNodeIntValue(itr->second, "tt:Width");
                            resolution.height = GetNodeIntValue(itr->second, "tt:Height");
                            videoEncOpts->h264->resolutions.push_back(resolution);
                        }
                        else if (itr->first == "tt:FrameRateRange")
                        {
                            videoEncOpts->h264->frameRateRange.min = GetNodeIntValue(itr->second, "tt:Min");
                            videoEncOpts->h264->frameRateRange.max = GetNodeIntValue(itr->second, "tt:Max");
                        }
                        else if (itr->first == "tt:EncodingIntervalRange")
                        {
                            videoEncOpts->h264->encodingIntervalRange.min = GetNodeIntValue(itr->second, "tt:Min");
                            videoEncOpts->h264->encodingIntervalRange.max = GetNodeIntValue(itr->second, "tt:Max");
                        }
                        else if (itr->first == "tt:GovLengthRange")
                        {
                            videoEncOpts->h264->govLengthRange.min = GetNodeIntValue(itr->second, "tt:Min");
                            videoEncOpts->h264->govLengthRange.max = GetNodeIntValue(itr->second, "tt:Max");
                        }
                        else if (itr->first == "tt:H264ProfilesSupported")
                        {
                            enum H264Profile_e profile = StringToEnumH264Profile(GetNodeStringValue(itr->second, ""));
                            videoEncOpts->h264->h264ProfilesSupported.push_back(profile);
                        }
                    }
                }

                boost::property_tree::ptree extensionH264;
                std::string extensionKey = "env:Envelope.env:Body.trt:GetVideoEncoderConfigurationOptionsResponse.trt:Options.tt:Extension.tt:H264";
                if (GetChildNode(pt, extensionH264, extensionKey))
                {
                    videoEncOpts->extension = boost::make_shared<VideoEncOptsExtension_s>();
                    videoEncOpts->extension->h264 = boost::make_shared<H264Options2_s>();

                    videoEncOpts->extension->h264->bitrateRange.min = GetNodeIntValue(extensionH264, "tt:BitrateRange.tt:Min");
                    videoEncOpts->extension->h264->bitrateRange.max = GetNodeIntValue(extensionH264, "tt:BitrateRange.tt:Max");
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaAudioEncoderConfigurationOptionsXml(const std::string &xmlObject, std::vector<AudioEncoderConfigurationOption_s> *audioEncoderConfigurationOptions)
        {
            if (audioEncoderConfigurationOptions == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "audioEncoderConfigurationOptions is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree options;
                std::string rootKey = "env:Envelope.env:Body.trt:GetAudioEncoderConfigurationOptionsResponse";
                if (!GetChildNode(pt, options, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetAudioEncoderConfigurationOptionsResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = options.begin(); itr != options.end(); itr++)
                {
                    AudioEncoderConfigurationOption_s option;
                    option.encoding = StringToEnumAudioEncoding(GetNodeStringValue(itr->second, "tt:Encoding"));

                    boost::property_tree::ptree bitrateList;
                    std::string bitrateListKey = "tt:BitrateList";
                    if (GetChildNode(itr->second, bitrateList, bitrateListKey))
                    {
                        for (boost::property_tree::ptree::iterator it = bitrateList.begin(); it != bitrateList.end(); it++)
                        {
                            int items = GetNodeIntValue(it->second, "");
                            option.bitrateList.push_back(items);
                        }
                    }

                    boost::property_tree::ptree sampleRateList;
                    std::string sampleRateListKey = "tt:SampleRateList";
                    if (GetChildNode(itr->second, sampleRateList, sampleRateListKey))
                    {
                        for (boost::property_tree::ptree::iterator it = sampleRateList.begin(); it != sampleRateList.end(); it++)
                        {
                            int items = GetNodeIntValue(it->second, "");
                            option.sampleRateList.push_back(items);
                        }
                    }

                    audioEncoderConfigurationOptions->push_back(option);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetVideoSourceConfigurationOptionsXml(const std::string &xmlObject, VideoSourceConfigurationOptions_s *videoSourceConfigurationOptions)
        {
            if (videoSourceConfigurationOptions == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "videoSourceConfigurationOptions is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                videoSourceConfigurationOptions->boundsRange.xRange.min = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetVideoSourceConfigurationOptionsResponse.trt:Options.tt:BoundsRange.tt:XRange.tt:Min");
                videoSourceConfigurationOptions->boundsRange.xRange.max = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetVideoSourceConfigurationOptionsResponse.trt:Options.tt:BoundsRange.tt:XRange.tt:Max");

                videoSourceConfigurationOptions->boundsRange.yRange.min = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetVideoSourceConfigurationOptionsResponse.trt:Options.tt:BoundsRange.tt:YRange.tt:Min");
                videoSourceConfigurationOptions->boundsRange.yRange.max = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetVideoSourceConfigurationOptionsResponse.trt:Options.tt:BoundsRange.tt:YRange.tt:Max");

                videoSourceConfigurationOptions->boundsRange.widthRange.min = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetVideoSourceConfigurationOptionsResponse.trt:Options.tt:BoundsRange.tt:WidthRange.tt:Min");
                videoSourceConfigurationOptions->boundsRange.widthRange.max = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetVideoSourceConfigurationOptionsResponse.trt:Options.tt:BoundsRange.tt:WidthRange.tt:Max");

                videoSourceConfigurationOptions->boundsRange.heightRange.min = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetVideoSourceConfigurationOptionsResponse.trt:Options.tt:BoundsRange.tt:HeightRange.tt:Min");
                videoSourceConfigurationOptions->boundsRange.heightRange.max = GetNodeIntValue(pt, "env:Envelope.env:Body.trt:GetVideoSourceConfigurationOptionsResponse.trt:Options.tt:BoundsRange.tt:HeightRange.tt:Max");

                boost::property_tree::ptree videoSourceTokensAvailable;
                std::string rootKey = "env:Envelope.env:Body.trt:GetVideoSourceConfigurationOptionsResponse.trt:Options.tt:VideoSourceTokensAvailable";
                if (GetChildNode(pt, videoSourceTokensAvailable, rootKey))
                {
                    for (boost::property_tree::ptree::iterator itr = videoSourceTokensAvailable.begin(); itr != videoSourceTokensAvailable.end(); itr++)
                    {
                        std::string token = GetNodeStringValue(itr->second, "");
                        videoSourceConfigurationOptions->videoSourceTokensAvailable.push_back(token);
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaVideoSourceConfigurationsXml(const std::string &xmlObject, std::vector<VideoSourceConf_s> *videoSourceConfigurations)
        {
            if (videoSourceConfigurations == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "videoSourceConfigurations is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getVideoSourceConfigurationsResponse;
                std::string rootKey = "env:Envelope.env:Body.trt:GetVideoSourceConfigurationsResponse";
                if (!GetChildNode(pt, getVideoSourceConfigurationsResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetVideoSourceConfigurationsResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getVideoSourceConfigurationsResponse.begin(); itr != getVideoSourceConfigurationsResponse.end(); itr++)
                {
                    VideoSourceConf_s vSrcConf;
                    vSrcConf.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    vSrcConf.name = GetNodeStringValue(itr->second, "tt:Name");
                    vSrcConf.sourceToken = GetNodeStringValue(itr->second, "tt:SourceToken");
                    vSrcConf.useCount = GetNodeIntValue(itr->second, "tt:UseCount");

                    vSrcConf.bounds.x = GetNodeIntValue(itr->second, "tt:Bounds.<xmlattr>.x");
                    vSrcConf.bounds.y = GetNodeIntValue(itr->second, "tt:Bounds.<xmlattr>.y");
                    vSrcConf.bounds.width = GetNodeIntValue(itr->second, "tt:Bounds.<xmlattr>.width");
                    vSrcConf.bounds.height = GetNodeIntValue(itr->second, "tt:Bounds.<xmlattr>.height");

                    videoSourceConfigurations->push_back(vSrcConf);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetOSDsXml(const std::string &xmlObject, std::vector<OsdConfiguration_s> *osdConfigurations)
        {
            if (osdConfigurations == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "osdConfigurations is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getOSDsResponse;
                std::string rootKey = "env:Envelope.env:Body.trt:GetOSDsResponse";
                if (!GetChildNode(pt, getOSDsResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetOSDsResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getOSDsResponse.begin(); itr != getOSDsResponse.end(); itr++)
                {
                    OsdConfiguration_s osdConfiguration;
                    osdConfiguration.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    osdConfiguration.vSourceConfToken = GetNodeStringValue(itr->second, "tt:VideoSourceConfigurationToken");
                    osdConfiguration.type = StringToEnumOSDType(GetNodeStringValue(itr->second, "tt:Type"));

                    boost::property_tree::ptree position;
                    std::string positionKey = "tt:Position";
                    if (GetChildNode(itr->second, position, positionKey))
                    {
                        osdConfiguration.position.type = GetNodeStringValue(position, "tt:Type");
                        for (boost::property_tree::ptree::iterator it = position.begin(); it != position.end(); it++)
                        {
                            if (it->first != "tt:Pos")
                            {
                                continue;
                            }

                            Position_s position;

                            float x = StringToFloat(GetNodeStringValue(it->second, "<xmlattr>.x"));
                            float y = StringToFloat(GetNodeStringValue(it->second, "<xmlattr>.y"));

                            position.x = x;
                            position.y = y;

                            osdConfiguration.position.pos.push_back(position);
                        }
                    }

                    boost::property_tree::ptree textString;
                    std::string textStringKey = "tt:TextString";
                    if (GetChildNode(itr->second, textString, textStringKey))
                    {
                        osdConfiguration.textString = boost::make_shared<OsdTextConfiguration_s>();
                        osdConfiguration.textString->isPersistentText = GetNodeBoolValue(textString, "tt:IsPersistentText");
                        osdConfiguration.textString->type = GetNodeStringValue(textString, "tt:Type");
                        osdConfiguration.textString->dateFormat = GetNodeStringValue(textString, "tt:DateFormat");
                        osdConfiguration.textString->timeFormat = GetNodeStringValue(textString, "tt:TimeFormat");
                        osdConfiguration.textString->plainText = GetNodeStringValue(textString, "tt:PlainText");
                        osdConfiguration.textString->fontSize = GetNodeIntValue(textString, "tt:FontSize");

                        boost::property_tree::ptree fontColor;
                        std::string fontColorKey = "tt:FontColor";
                        if (GetChildNode(textString, fontColor, fontColorKey))
                        {
                            osdConfiguration.textString->fontColor = boost::make_shared<OsdColor_s>();
                            osdConfiguration.textString->fontColor->transparent = GetNodeIntValue(fontColor, "<xmlattr>.Transparent");

                            float x = StringToFloat(GetNodeStringValue(fontColor, "tt:Color.<xmlattr>.X"));
                            osdConfiguration.textString->fontColor->x = x;

                            float y = StringToFloat(GetNodeStringValue(fontColor, "tt:Color.<xmlattr>.Y"));
                            osdConfiguration.textString->fontColor->y = y;

                            float z = StringToFloat(GetNodeStringValue(fontColor, "tt:Color.<xmlattr>.Z"));
                            osdConfiguration.textString->fontColor->z = z;
                        }

                        boost::property_tree::ptree backgroundColor;
                        std::string backgroundColorKey = "tt:BackgroundColor";
                        if (GetChildNode(textString, backgroundColor, backgroundColorKey))
                        {
                            osdConfiguration.textString->backgroundColor = boost::make_shared<OsdColor_s>();
                            osdConfiguration.textString->backgroundColor->transparent = GetNodeIntValue(backgroundColor, "<xmlattr>.Transparent");

                            float x = StringToFloat(GetNodeStringValue(backgroundColor, "tt:Color.<xmlattr>.X"));
                            osdConfiguration.textString->backgroundColor->x = x;

                            float y = StringToFloat(GetNodeStringValue(backgroundColor, "tt:Color.<xmlattr>.Y"));
                            osdConfiguration.textString->backgroundColor->y = y;

                            float z = StringToFloat(GetNodeStringValue(backgroundColor, "tt:Color.<xmlattr>.Z"));
                            osdConfiguration.textString->backgroundColor->z = z;
                        }
                    }

                    boost::property_tree::ptree image;
                    std::string imageKey = "tt:Image";
                    if (GetChildNode(itr->second, image, imageKey))
                    {
                        osdConfiguration.image = boost::make_shared<OsdImgConfiguration_s>();
                        osdConfiguration.image->imgPath = GetNodeStringValue(image, "tt:ImgPath");
                    }

                    osdConfigurations->push_back(osdConfiguration);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetOSDOptionsXml(const std::string &xmlObject, OsdConfigurationOptions_s *osdConfigurationOptions)
        {
            if (osdConfigurationOptions == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "osdConfigurationOptions is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree osdOptions;
                std::string rootKey = "env:Envelope.env:Body.trt:GetOSDOptionsResponse.trt:OSDOptions";
                if (!GetChildNode(pt, osdOptions, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find OSDOptions node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = osdOptions.begin(); itr != osdOptions.end(); itr++)
                {
                    if (itr->first == "tt:MaximumNumberOfOSDs")
                    {
                        osdConfigurationOptions->maximumNumberOfOSDs.total = GetNodeIntValue(itr->second, "<xmlattr>.Total");
                        osdConfigurationOptions->maximumNumberOfOSDs.image = GetNodeIntValue(itr->second, "<xmlattr>.Image");
                        osdConfigurationOptions->maximumNumberOfOSDs.plainText = GetNodeIntValue(itr->second, "<xmlattr>.PlainText");
                        osdConfigurationOptions->maximumNumberOfOSDs.date = GetNodeIntValue(itr->second, "<xmlattr>.Date");
                        osdConfigurationOptions->maximumNumberOfOSDs.time = GetNodeIntValue(itr->second, "<xmlattr>.Time");
                        osdConfigurationOptions->maximumNumberOfOSDs.dateAndTime = GetNodeIntValue(itr->second, "<xmlattr>.DateAndTime");
                    }
                    else if (itr->first == "tt:Type")
                    {
                        OsdType_e type = StringToEnumOSDType(GetNodeStringValue(itr->second, ""));
                        osdConfigurationOptions->types.push_back(type);
                    }
                    else if (itr->first == "tt:PositionOption")
                    {
                        std::string positionOption = GetNodeStringValue(itr->second, "");
                        osdConfigurationOptions->positionOptions.push_back(positionOption);
                    }
                    else if (itr->first == "tt:TextOption")
                    {
                        osdConfigurationOptions->textOption = boost::make_shared<OsdTextOptions_s>();
                        for (boost::property_tree::ptree::iterator it = itr->second.begin(); it != itr->second.end(); it++)
                        {
                            if (it->first == "tt:Type")
                            {
                                std::string type = GetNodeStringValue(it->second, "");
                                osdConfigurationOptions->textOption->types.push_back(type);
                            }
                            else if (it->first == "tt:FontSizeRange")
                            {
                                osdConfigurationOptions->textOption->fontSizeRange = boost::make_shared<IntRange_s>();
                                osdConfigurationOptions->textOption->fontSizeRange->min = GetNodeIntValue(it->second, "tt:Min");
                                osdConfigurationOptions->textOption->fontSizeRange->max = GetNodeIntValue(it->second, "tt:Max");
                            }
                            else if (it->first == "tt:DateFormat")
                            {
                                std::string dateFormat = GetNodeStringValue(it->second, "");
                                osdConfigurationOptions->textOption->dateFormat.push_back(dateFormat);
                            }
                            else if (it->first == "tt:TimeFormat")
                            {
                                std::string timeFormat = GetNodeStringValue(it->second, "");
                                osdConfigurationOptions->textOption->timeFormat.push_back(timeFormat);
                            }
                            else if (it->first == "tt:FontColor")
                            {
                                osdConfigurationOptions->textOption->fontColor = boost::make_shared<OsdColorOptions_s>();

                                boost::property_tree::ptree color;
                                std::string colorKey = "tt:Color";
                                if (GetChildNode(it->second, color, colorKey))
                                {
                                    osdConfigurationOptions->textOption->fontColor->color = boost::make_shared<ColorOptions_s>();
                                    for (boost::property_tree::ptree::iterator colorItr = color.begin(); colorItr != color.end(); colorItr++)
                                    {
                                        if (colorItr->first == "tt:ColorList")
                                        {
                                            Color_s colorList;

                                            float x = StringToFloat(GetNodeStringValue(colorItr->second, "<xmlattr>.X"));
                                            colorList.x = x;
                                            float y = StringToFloat(GetNodeStringValue(colorItr->second, "<xmlattr>.Y"));
                                            colorList.y = y;
                                            float z = StringToFloat(GetNodeStringValue(colorItr->second, "<xmlattr>.Z"));
                                            colorList.z = z;

                                            osdConfigurationOptions->textOption->fontColor->color->colorList.push_back(colorList);
                                        }
                                        else if (colorItr->first == "tt:ColorspaceRange")
                                        {
                                            ColorspaceRange_s colorspaceRange;
                                            colorspaceRange.colorspace = GetNodeStringValue(colorItr->second, "tt:Colorspace");

                                            float xMin = StringToFloat(GetNodeStringValue(colorItr->second, "tt:X.tt:Min"));
                                            float xMax = StringToFloat(GetNodeStringValue(colorItr->second, "tt:X.tt:Max"));
                                            colorspaceRange.x.min = xMin;
                                            colorspaceRange.x.max = xMax;

                                            float yMin = StringToFloat(GetNodeStringValue(colorItr->second, "tt:Y.tt:Min"));
                                            float yMax = StringToFloat(GetNodeStringValue(colorItr->second, "tt:Y.tt:Max"));
                                            colorspaceRange.y.min = yMin;
                                            colorspaceRange.y.max = yMax;

                                            float zMin = StringToFloat(GetNodeStringValue(colorItr->second, "tt:Z.tt:Min"));
                                            float zMax = StringToFloat(GetNodeStringValue(colorItr->second, "tt:Z.tt:Max"));
                                            colorspaceRange.z.min = zMin;
                                            colorspaceRange.z.max = zMax;

                                            osdConfigurationOptions->textOption->fontColor->color->colorspaceRange.push_back(colorspaceRange);
                                        }
                                    }
                                }

                                boost::property_tree::ptree transparent;
                                std::string transparentKey = "tt:Transparent";
                                if (GetChildNode(it->second, transparent, transparentKey))
                                {
                                    osdConfigurationOptions->textOption->fontColor->transparent = boost::make_shared<IntRange_s>();
                                    osdConfigurationOptions->textOption->fontColor->transparent->min = GetNodeIntValue(transparent, "tt:Min");
                                    osdConfigurationOptions->textOption->fontColor->transparent->max = GetNodeIntValue(transparent, "tt:Max");
                                }
                            }
                            else if (it->first == "tt:BackgroundColor")
                            {
                                osdConfigurationOptions->textOption->backgroundColor = boost::make_shared<OsdColorOptions_s>();

                                boost::property_tree::ptree color;
                                std::string colorKey = "tt:Color";
                                if (GetChildNode(it->second, color, colorKey))
                                {
                                    osdConfigurationOptions->textOption->backgroundColor->color = boost::make_shared<ColorOptions_s>();
                                    for (boost::property_tree::ptree::iterator colorItr = color.begin(); colorItr != color.end(); colorItr++)
                                    {
                                        if (colorItr->first == "tt:ColorList")
                                        {
                                            Color_s colorList;

                                            float x = StringToFloat(GetNodeStringValue(colorItr->second, "<xmlattr>.X"));
                                            colorList.x = x;
                                            float y = StringToFloat(GetNodeStringValue(colorItr->second, "<xmlattr>.Y"));
                                            colorList.y = y;
                                            float z = StringToFloat(GetNodeStringValue(colorItr->second, "<xmlattr>.Z"));
                                            colorList.z = z;

                                            osdConfigurationOptions->textOption->backgroundColor->color->colorList.push_back(colorList);
                                        }
                                        else if (colorItr->first == "tt:ColorspaceRange")
                                        {
                                            ColorspaceRange_s colorspaceRange;
                                            colorspaceRange.colorspace = GetNodeStringValue(colorItr->second, "tt:Colorspace");

                                            float xMin = StringToFloat(GetNodeStringValue(colorItr->second, "tt:X.tt:Min"));
                                            float xMax = StringToFloat(GetNodeStringValue(colorItr->second, "tt:X.tt:Max"));
                                            colorspaceRange.x.min = xMin;
                                            colorspaceRange.x.max = xMax;

                                            float yMin = StringToFloat(GetNodeStringValue(colorItr->second, "tt:Y.tt:Min"));
                                            float yMax = StringToFloat(GetNodeStringValue(colorItr->second, "tt:Y.tt:Max"));
                                            colorspaceRange.y.min = yMin;
                                            colorspaceRange.y.max = yMax;

                                            float zMin = StringToFloat(GetNodeStringValue(colorItr->second, "tt:Z.tt:Min"));
                                            float zMax = StringToFloat(GetNodeStringValue(colorItr->second, "tt:Z.tt:Max"));
                                            colorspaceRange.z.min = zMin;
                                            colorspaceRange.z.max = zMax;

                                            osdConfigurationOptions->textOption->backgroundColor->color->colorspaceRange.push_back(colorspaceRange);
                                        }
                                    }
                                }

                                boost::property_tree::ptree transparent;
                                std::string transparentKey = "tt:Transparent";
                                if (GetChildNode(it->second, transparent, transparentKey))
                                {
                                    osdConfigurationOptions->textOption->backgroundColor->transparent = boost::make_shared<IntRange_s>();
                                    osdConfigurationOptions->textOption->backgroundColor->transparent->min = GetNodeIntValue(transparent, "tt:Min");
                                    osdConfigurationOptions->textOption->backgroundColor->transparent->max = GetNodeIntValue(transparent, "tt:Max");
                                }
                            }
                        }
                    }
                    else if (itr->first == "tt:ImageOption")
                    {
                        osdConfigurationOptions->imageOption = boost::make_shared<OsdImgOptions_s>();
                        osdConfigurationOptions->imageOption->formatsSupported = GetNodeStringValue(itr->second, "<xmlattr>.FormatsSupported");
                        osdConfigurationOptions->imageOption->maxSize = GetNodeIntValue(itr->second, "<xmlattr>.MaxSize");
                        osdConfigurationOptions->imageOption->maxWidth = GetNodeIntValue(itr->second, "<xmlattr>.MaxWidth");
                        osdConfigurationOptions->imageOption->maxHeight = GetNodeIntValue(itr->second, "<xmlattr>.MaxHeight");

                        for (boost::property_tree::ptree::iterator it = itr->second.begin(); it != itr->second.end(); it++)
                        {
                            if (it->first != "tt:ImagePath")
                            {
                                continue;
                            }
                            std::string imagePath = GetNodeStringValue(itr->second, "tt:ImagePath");
                            osdConfigurationOptions->imageOption->imagePath.push_back(imagePath);
                        }
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMediaSnapshotUriXml(const std::string &xmlObject, std::string *uri)
        {
            if (uri == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "uri is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);
                *uri = GetNodeStringValue(pt, "env:Envelope.env:Body.trt:GetSnapshotUriResponse.trt:MediaUri.tt:Uri");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMedia2ProfilesXml(const std::string &xmlObject, std::vector<Profile_s> *profiles)
        {
            if (profiles == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "profiles is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getProfilesResponse;
                std::string rootKey = "env:Envelope.env:Body.tr2:GetProfilesResponse";
                if (!GetChildNode(pt, getProfilesResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find profiles node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getProfilesResponse.begin(); itr != getProfilesResponse.end(); itr++)
                {
                    Profile_s profile;
                    profile.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    profile.fixed = GetNodeBoolValue(itr->second, "<xmlattr>.fixed");
                    profile.name = GetNodeStringValue(itr->second, "tr2:Name");

                    boost::property_tree::ptree configurations;
                    if (GetChildNode(itr->second, configurations, "tr2:Configurations"))
                    {
                        boost::property_tree::ptree vSrcConf;
                        if (GetChildNode(configurations, vSrcConf, "tr2:VideoSource"))
                        {
                            profile.vSrcConf = boost::make_shared<VideoSourceConf_s>();
                            profile.vSrcConf->token = GetNodeStringValue(vSrcConf, "<xmlattr>.token");
                            profile.vSrcConf->name = GetNodeStringValue(vSrcConf, "tt:Name");
                            profile.vSrcConf->sourceToken = GetNodeStringValue(vSrcConf, "tt:SourceToken");
                        }

                        boost::property_tree::ptree audioSourceConfiguration;
                        if (GetChildNode(configurations, audioSourceConfiguration, "tr2:AudioSource"))
                        {
                            profile.aSrcConf = boost::make_shared<AudioSourceConfiguration_s>();
                            profile.aSrcConf->token = GetNodeStringValue(audioSourceConfiguration, "<xmlattr>.token");
                            profile.aSrcConf->name = GetNodeStringValue(audioSourceConfiguration, "tt:Name");
                            profile.aSrcConf->sourceToken = GetNodeStringValue(audioSourceConfiguration, "tt:SourceToken");
                        }

                        boost::property_tree::ptree vEncConf;
                        if (GetChildNode(configurations, vEncConf, "tr2:VideoEncoder"))
                        {
                            profile.vEncConf = boost::make_shared<VideoEncConf_s>();
                            profile.vEncConf->token = GetNodeStringValue(vEncConf, "<xmlattr>.token");
                            profile.vEncConf->name = GetNodeStringValue(vEncConf, "tt:Name");
                            profile.vEncConf->videoEncoding = StringToEnumVideoEncoding(GetNodeStringValue(vEncConf, "tt:Encoding"));
                        }

                        boost::property_tree::ptree aEncConf;
                        if (GetChildNode(configurations, aEncConf, "tr2:AudioEncoder"))
                        {
                            profile.aEncConf = boost::make_shared<AudioEncConf_s>();
                            profile.aEncConf->token = GetNodeStringValue(aEncConf, "<xmlattr>.token");
                            profile.aEncConf->name = GetNodeStringValue(aEncConf, "tt:Name");
                            profile.aEncConf->encoding = StringToEnumAudioEncoding(GetNodeStringValue(aEncConf, "tt:Encoding"));
                        }

                        boost::property_tree::ptree vAnalConf;
                        if (GetChildNode(configurations, vAnalConf, "tr2:Analytics"))
                        {
                            profile.vAnalConf = boost::make_shared<VideoAnalyticsConfiguration_s>();
                            profile.vAnalConf->token = GetNodeStringValue(vAnalConf, "<xmlattr>.token");
                            profile.vAnalConf->name = GetNodeStringValue(vAnalConf, "tt:Name");
                        }

                        boost::property_tree::ptree ptzConfiguration;
                        if (GetChildNode(configurations, ptzConfiguration, "tr2:PTZ"))
                        {
                            profile.ptzConfiguration = boost::make_shared<PtzConfiguration_s>();
                            profile.ptzConfiguration->token = GetNodeStringValue(ptzConfiguration, "<xmlattr>.token");
                            profile.ptzConfiguration->name = GetNodeStringValue(ptzConfiguration, "tt:Name");
                        }

                        boost::property_tree::ptree metadataConfiguration;
                        if (GetChildNode(configurations, metadataConfiguration, "tr2:Metadata"))
                        {
                            profile.metadataConfiguration = boost::make_shared<MetadataConfiguration_s>();
                            profile.metadataConfiguration->token = GetNodeStringValue(metadataConfiguration, "<xmlattr>.token");
                            profile.metadataConfiguration->name = GetNodeStringValue(metadataConfiguration, "tt:Name");
                        }

                        boost::property_tree::ptree audioOutputConfiguration;
                        if (GetChildNode(configurations, audioOutputConfiguration, "tr2:AudioOutput"))
                        {
                            profile.profileExtension = boost::make_shared<ProfileExtension_s>();
                            profile.profileExtension->audioOutputConfiguration = boost::make_shared<AudioOutputConfiguration_s>();
                            profile.profileExtension->audioOutputConfiguration->token = GetNodeStringValue(audioOutputConfiguration, "<xmlattr>.token");
                            profile.profileExtension->audioOutputConfiguration->name = GetNodeStringValue(audioOutputConfiguration, "tt:Name");
                        }

                        boost::property_tree::ptree audioDecoderConfiguration;
                        if (GetChildNode(configurations, audioDecoderConfiguration, "tr2:AudioDecoder"))
                        {
                            if (profile.profileExtension == nullptr)
                            {
                                profile.profileExtension = boost::make_shared<ProfileExtension_s>();
                            }

                            profile.profileExtension->audioDecoderConfiguration = boost::make_shared<AudioDecoderConfiguration_s>();
                            profile.profileExtension->audioDecoderConfiguration->token = GetNodeStringValue(audioDecoderConfiguration, "<xmlattr>.token");
                            profile.profileExtension->audioDecoderConfiguration->name = GetNodeStringValue(audioDecoderConfiguration, "tt:Name");
                        }
                    }

                    profiles->push_back(profile);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMedia2ServiceCapabilitiesXml(const std::string &xmlObject, Media2Capabilities_s *media2Capabilities)
        {
            if (media2Capabilities == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "media2Capabilities is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                media2Capabilities->snapshotUri = GetNodeBoolValue(pt, "env:Envelope.env:Body.tr2:GetServiceCapabilitiesResponse.tr2:Capabilities.<xmlattr>.SnapshotUri");
                media2Capabilities->rotation = GetNodeBoolValue(pt, "env:Envelope.env:Body.tr2:GetServiceCapabilitiesResponse.tr2:Capabilities.<xmlattr>.Rotation");
                media2Capabilities->videoSourceMode = GetNodeBoolValue(pt, "env:Envelope.env:Body.tr2:GetServiceCapabilitiesResponse.tr2:Capabilities.<xmlattr>.VideoSourceMode");
                media2Capabilities->osd = GetNodeBoolValue(pt, "env:Envelope.env:Body.tr2:GetServiceCapabilitiesResponse.tr2:Capabilities.<xmlattr>.OSD");
                media2Capabilities->mask = GetNodeBoolValue(pt, "env:Envelope.env:Body.tr2:GetServiceCapabilitiesResponse.tr2:Capabilities.<xmlattr>.Mask");
                media2Capabilities->sourceMask = GetNodeBoolValue(pt, "env:Envelope.env:Body.tr2:GetServiceCapabilitiesResponse.tr2:Capabilities.<xmlattr>.SourceMask");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMedia2VideoEncConfsXml(const std::string &xmlObject, std::vector<VideoEnc2Conf_s> *vEncVec)
        {
            if (vEncVec == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "vEncVec is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getVideoEncoderConfigurationsResponse;
                std::string rootKey = "env:Envelope.env:Body.tr2:GetVideoEncoderConfigurationsResponse";
                if (!GetChildNode(pt, getVideoEncoderConfigurationsResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetVideoEncoderConfigurationsResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getVideoEncoderConfigurationsResponse.begin(); itr != getVideoEncoderConfigurationsResponse.end(); itr++)
                {
                    VideoEnc2Conf_s videoEncoder2Configuration;
                    videoEncoder2Configuration.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    videoEncoder2Configuration.govLength = GetNodeIntValue(itr->second, "<xmlattr>.GovLength");
                    videoEncoder2Configuration.profile = GetNodeStringValue(itr->second, "<xmlattr>.Profile");

                    videoEncoder2Configuration.name = GetNodeStringValue(itr->second, "tt:Name");
                    videoEncoder2Configuration.encoding = GetNodeStringValue(itr->second, "tt:Encoding");

                    float quality = StringToFloat(GetNodeStringValue(itr->second, "tt:Quality"));
                    videoEncoder2Configuration.quality = quality;
                    videoEncoder2Configuration.useCount = GetNodeIntValue(itr->second, "tt:UseCount");

                    videoEncoder2Configuration.resolution.width = GetNodeIntValue(itr->second, "tt:Resolution.tt:Width");
                    videoEncoder2Configuration.resolution.height = GetNodeIntValue(itr->second, "tt:Resolution.tt:Height");

                    boost::property_tree::ptree rateControl;
                    if (GetChildNode(itr->second, rateControl, "tt:RateControl"))
                    {
                        videoEncoder2Configuration.rateControl = boost::make_shared<VideoRateControl2_s>();
                        videoEncoder2Configuration.rateControl->constantBitRate = GetNodeBoolValue(rateControl, "<xmlattr>.ConstantBitRate");
                        float frameRateLimit = StringToFloat(GetNodeStringValue(rateControl, "tt:FrameRateLimit"));
                        videoEncoder2Configuration.rateControl->frameRateLimit = frameRateLimit;
                        videoEncoder2Configuration.rateControl->bitrateLimit = GetNodeIntValue(rateControl, "tt:BitrateLimit");
                    }

                    boost::property_tree::ptree multicast;
                    if (GetChildNode(itr->second, multicast, "tt:Multicast"))
                    {
                        videoEncoder2Configuration.multicast = boost::make_shared<MulticastConfiguration_s>();
                        videoEncoder2Configuration.multicast->port = GetNodeIntValue(multicast, "tt:Port");
                        videoEncoder2Configuration.multicast->ttl = GetNodeIntValue(multicast, "tt:TTL");
                        videoEncoder2Configuration.multicast->autoStart = GetNodeBoolValue(multicast, "tt:AutoStart");

                        videoEncoder2Configuration.multicast->address.type = StringToEnumIpType(GetNodeStringValue(multicast, "tt:Address.tt:Type"));
                        videoEncoder2Configuration.multicast->address.ipv4Address = GetNodeStringValue(multicast, "tt:Address.tt:IPv4Address");
                        videoEncoder2Configuration.multicast->address.ipv6Address = GetNodeStringValue(multicast, "tt:Address.tt:IPv6Address");
                    }

                    vEncVec->push_back(videoEncoder2Configuration);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMedia2AudioEncoderConfigurationsXml(const std::string &xmlObject, std::vector<AudioEncoder2Configuration_s> *audioEncoder2Configurations)
        {
            if (audioEncoder2Configurations == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "audioEncoder2Configurations is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getAudioEncoderConfigurationsResponse;
                std::string rootKey = "env:Envelope.env:Body.tr2:GetAudioEncoderConfigurationsResponse";
                if (!GetChildNode(pt, getAudioEncoderConfigurationsResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetAudioEncoderConfigurationsResponse node" << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getAudioEncoderConfigurationsResponse.begin(); itr != getAudioEncoderConfigurationsResponse.end(); itr++)
                {
                    AudioEncoder2Configuration_s audioEncoder2Configuration;

                    audioEncoder2Configuration.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    audioEncoder2Configuration.name = GetNodeStringValue(itr->second, "tt:Name");
                    audioEncoder2Configuration.encoding = GetNodeStringValue(itr->second, "tt:Encoding");
                    audioEncoder2Configuration.bitrate = GetNodeIntValue(itr->second, "tt:Bitrate");
                    audioEncoder2Configuration.sampleRate = GetNodeIntValue(itr->second, "tt:SampleRate");

                    audioEncoder2Configurations->push_back(audioEncoder2Configuration);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseCreateMaskXml(const std::string &xmlObject, std::string *maskToken)
        {
            if (maskToken == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "maskToken is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                *maskToken = "env:Envelope.env:Body.tr2:CreateMaskResponse.tr2:Token";
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMasksXml(const std::string &xmlObject, std::vector<Mask_s> *masks)
        {
            if (masks == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "masks is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree MasksNode;
                std::string rootKey = "env:Envelope.env:Body.tr2:GetMasksResponse";
                if (!GetChildNode(pt, MasksNode, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find Masks node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator masksItr = MasksNode.begin(); masksItr != MasksNode.end(); masksItr++)
                {

                    Mask_s mask;
                    mask.enabled = GetNodeBoolValue(masksItr->second, "tr2:Enabled");
                    mask.token = GetNodeStringValue(masksItr->second, "<xmlattr>.token");
                    mask.confToken = GetNodeStringValue(masksItr->second, "tr2:ConfigurationToken");
                    mask.type = GetNodeStringValue(masksItr->second, "tr2:Type");

                    boost::property_tree::ptree colorNode;
                    std::string colorKey = "tr2:Color";
                    if (GetChildNode(masksItr->second, colorNode, colorKey))
                    {
                        mask.color = boost::make_shared<Color_s>();

                        float x = StringToFloat(GetNodeStringValue(colorNode, "<xmlattr>.X"));
                        float y = StringToFloat(GetNodeStringValue(colorNode, "<xmlattr>.Y"));
                        float z = StringToFloat(GetNodeStringValue(colorNode, "<xmlattr>.Z"));

                        mask.color->x = x;
                        mask.color->y = y;
                        mask.color->z = z;

                        mask.color->colorspace = GetNodeStringValue(colorNode, "<xmlattr>.Colorspace");
                    }

                    boost::property_tree::ptree polygonNode;
                    if (GetChildNode(masksItr->second, polygonNode, "tr2:Polygon") || GetChildNode(masksItr->second, polygonNode, "tt:Polygon"))
                    {
                        for (boost::property_tree::ptree::iterator itr = polygonNode.begin(); itr != polygonNode.end(); itr++)
                        {
                            Position_s position;
                            float x = StringToFloat(GetNodeStringValue(itr->second, "<xmlattr>.x"));
                            float y = StringToFloat(GetNodeStringValue(itr->second, "<xmlattr>.y"));

                            position.x = x;
                            position.y = y;
                            mask.polygon.push_back(position);
                        }
                    }
                    masks->push_back(mask);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMaskOptionsXml(const std::string &xmlObject, MaskOptions_s *maskOptions)
        {
            if (maskOptions == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "maskOptions is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                maskOptions->maxMasks = GetNodeIntValue(pt, "env:Envelope.env:Body.tr2:GetMaskOptionsResponse.tr2:Options.tr2:MaxMasks");
                maskOptions->maxPoints = GetNodeIntValue(pt, "env:Envelope.env:Body.tr2:GetMaskOptionsResponse.tr2:Options.tr2:MaxPoints");
                maskOptions->rectangleOnly = GetNodeBoolValue(pt, "env:Envelope.env:Body.tr2:GetMaskOptionsResponse.tr2:Options.<xmlattr>.RectangleOnly");
                maskOptions->singleColorOnly = GetNodeBoolValue(pt, "env:Envelope.env:Body.tr2:GetMaskOptionsResponse.tr2:Options.<xmlattr>.SingleColorOnly");

                boost::property_tree::ptree options;
                std::string rootKey = "env:Envelope.env:Body.tr2:GetMaskOptionsResponse.tr2:Options";
                if (!GetChildNode(pt, options, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find options node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = options.begin(); itr != options.end(); itr++)
                {
                    if (itr->first == "tr2:Types")
                    {
                        std::string type = GetNodeStringValue(itr->second, "");
                        maskOptions->types.push_back(type);
                    }
                    else if (itr->first == "tr2:Color")
                    {
                        for (boost::property_tree::ptree::iterator color = itr->second.begin(); color != itr->second.end(); color++)
                        {
                            if (color->first == "tt:ColorList")
                            {
                                Color_s colorList;

                                float x = StringToFloat(GetNodeStringValue(color->second, "<xmlattr>.X"));
                                float y = StringToFloat(GetNodeStringValue(color->second, "<xmlattr>.Y"));
                                float z = StringToFloat(GetNodeStringValue(color->second, "<xmlattr>.Z"));

                                colorList.x = x;
                                colorList.y = y;
                                colorList.z = z;

                                colorList.colorspace = GetNodeStringValue(color->second, "<xmlattr>.Colorspace");
                                maskOptions->color.colorList.push_back(colorList);
                            }
                            else if (color->first == "tt:ColorspaceRange")
                            {
                                ColorspaceRange_s colorspaceRange;
                                colorspaceRange.colorspace = GetNodeStringValue(color->second, "tt:Colorspace");

                                float xMin = StringToFloat(GetNodeStringValue(color->second, "tt:X.tt:Min"));
                                float xMax = StringToFloat(GetNodeStringValue(color->second, "tt:X.tt:Max"));
                                colorspaceRange.x.min = xMin;
                                colorspaceRange.x.max = xMax;

                                float yMin = StringToFloat(GetNodeStringValue(color->second, "tt:Y.tt:Min"));
                                float yMax = StringToFloat(GetNodeStringValue(color->second, "tt:Y.tt:Max"));
                                colorspaceRange.y.min = yMin;
                                colorspaceRange.y.max = yMax;

                                float zMin = StringToFloat(GetNodeStringValue(color->second, "tt:Z.tt:Min"));
                                float zMax = StringToFloat(GetNodeStringValue(color->second, "tt:Z.tt:Max"));
                                colorspaceRange.z.min = zMin;
                                colorspaceRange.z.max = zMax;

                                maskOptions->color.colorspaceRange.push_back(colorspaceRange);
                            }
                        }
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMedia2StreamUriXml(const std::string &xmlObject, std::string *uri)
        {
            if (uri == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "uri is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                *uri = GetNodeStringValue(pt, "env:Envelope.env:Body.tr2:GetStreamUriResponse.tr2:Uri");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMedia2SnapshotUriXml(const std::string &xmlObject, std::string *uri)
        {
            if (uri == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "uri is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                *uri = GetNodeStringValue(pt, "env:Envelope.env:Body.tr2:GetSnapshotUriResponse.tr2:Uri");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMedia2VideoEncoderConfigurationOptionsXml(const std::string &xmlObject, std::vector<VideoEnc2CfgOpts_s> *videoEncoder2ConfigurationOptions)
        {
            if (videoEncoder2ConfigurationOptions == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "videoEncoder2ConfigurationOptions is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree options;
                std::string rootKey = "env:Envelope.env:Body.tr2:GetVideoEncoderConfigurationOptionsResponse";
                if (!GetChildNode(pt, options, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find options node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = options.begin(); itr != options.end(); itr++)
                {
                    VideoEnc2CfgOpts_s vEncCfgOptions;

                    vEncCfgOptions.encoding = GetNodeStringValue(itr->second, "tt:Encoding");

                    float qualityRangeMin = StringToFloat(GetNodeStringValue(itr->second, "tt:QualityRange.tt:Min"));
                    float qualityRangeMax = StringToFloat(GetNodeStringValue(itr->second, "tt:QualityRange.tt:Max"));
                    vEncCfgOptions.qualityRange.min = qualityRangeMin;
                    vEncCfgOptions.qualityRange.max = qualityRangeMax;

                    for (boost::property_tree::ptree::iterator resolutionsItr = itr->second.begin(); resolutionsItr != itr->second.end(); resolutionsItr++)
                    {
                        if (resolutionsItr->first != "tt:ResolutionsAvailable")
                        {
                            continue;
                        }

                        Resolution_s resolution;
                        resolution.width = GetNodeIntValue(resolutionsItr->second, "tt:Width");
                        resolution.height = GetNodeIntValue(resolutionsItr->second, "tt:Height");

                        vEncCfgOptions.resolutions.push_back(resolution);
                    }

                    vEncCfgOptions.bitrateRange.min = GetNodeIntValue(itr->second, "tt:BitrateRange.tt:Min");
                    vEncCfgOptions.bitrateRange.max = GetNodeIntValue(itr->second, "tt:BitrateRange.tt:Max");

                    std::string govLengthRange = GetNodeStringValue(itr->second, "<xmlattr>.GovLengthRange");
                    if (!govLengthRange.empty())
                    {
                        std::vector<std::string> vec;
                        boost::split(vec, govLengthRange, boost::is_any_of(" "));
                        for (std::size_t i = 0; i < vec.size(); i++)
                        {
                            if (vec[i].empty())
                            {
                                continue;
                            }
                            int govLength = std::stoi(vec[i]);
                            vEncCfgOptions.govLengthRange.push_back(govLength);
                        }
                    }

                    std::string frameRatesSupported = GetNodeStringValue(itr->second, "<xmlattr>.FrameRatesSupported");
                    if (!frameRatesSupported.empty())
                    {
                        std::vector<std::string> vec;
                        boost::split(vec, frameRatesSupported, boost::is_any_of(" "));
                        for (std::size_t i = 0; i < vec.size(); i++)
                        {
                            if (vec[i].empty())
                            {
                                continue;
                            }
                            float frameRate = StringToFloat(vec[i]);
                            vEncCfgOptions.frameRatesSupported.push_back(frameRate);
                        }
                    }

                    std::string profilesSupported = GetNodeStringValue(itr->second, "<xmlattr>.ProfilesSupported");
                    if (!profilesSupported.empty())
                    {
                        boost::split(vEncCfgOptions.profilesSupported, profilesSupported, boost::is_any_of(" "));
                    }

                    vEncCfgOptions.constantBitRateSupported = GetNodeBoolValue(itr->second, "<xmlattr>.ConstantBitRateSupported");
                    // vEncCfgOptions.guaranteedFrameRateSupported = GetNodeBoolValue(itr->second, "<xmlattr>.GuaranteedFrameRateSupported");

                    videoEncoder2ConfigurationOptions->push_back(vEncCfgOptions);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMedia2AudioEncoderConfigurationOptionsXml(const std::string &xmlObject, std::vector<AudioEncoder2ConfigurationOption_s> *audioEnc2ConfOps)
        {
            if (audioEnc2ConfOps == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "audioEnc2ConfOps is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree options;
                std::string rootKey = "env:Envelope.env:Body.tr2:GetAudioEncoderConfigurationOptionsResponse";
                if (!GetChildNode(pt, options, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetAudioEncoderConfigurationOptionsResponse node" << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = options.begin(); itr != options.end(); itr++)
                {
                    AudioEncoder2ConfigurationOption_s option;
                    option.encoding = GetNodeStringValue(itr->second, "tt:Encoding");

                    boost::property_tree::ptree bitrateList;
                    std::string bitrateListKey = "tt:BitrateList";
                    if (GetChildNode(itr->second, bitrateList, bitrateListKey))
                    {
                        for (boost::property_tree::ptree::iterator it = bitrateList.begin(); it != bitrateList.end(); it++)
                        {
                            int items = GetNodeIntValue(it->second, "");
                            option.bitrateList.push_back(items);
                        }
                    }

                    boost::property_tree::ptree sampleRateList;
                    std::string sampleRateListKey = "tt:SampleRateList";
                    if (GetChildNode(itr->second, sampleRateList, sampleRateListKey))
                    {
                        for (boost::property_tree::ptree::iterator it = sampleRateList.begin(); it != sampleRateList.end(); it++)
                        {
                            int items = GetNodeIntValue(it->second, "");
                            option.sampleRateList.push_back(items);
                        }
                    }

                    audioEnc2ConfOps->push_back(option);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetNodesXml(const std::string &xmlObject, std::vector<PTZNode_s> *ptzNodes)
        {
            if (ptzNodes == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "ptzNodes is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree GetNodesPt;
                std::string rootKey = "env:Envelope.env:Body.tptz:GetNodesResponse";
                if (!GetChildNode(pt, GetNodesPt, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetNodesResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = GetNodesPt.begin(); itr != GetNodesPt.end(); itr++)
                {
                    PTZNode_s ptzNode;
                    ptzNode.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    ptzNode.name = GetNodeStringValue(itr->second, "tt:Name");
                    ptzNode.maxNumberOfPresets = GetNodeIntValue(itr->second, "tt:MaximumNumberOfPresets");
                    ptzNode.homeSupported = GetNodeBoolValue(itr->second, "tt:HomeSupported");

                    for (boost::property_tree::ptree::iterator itrNode = itr->second.begin(); itrNode != itr->second.end(); itrNode++)
                    {
                        if (itrNode->first == "tt:AuxiliaryCommands")
                        {
                            std::string aux = GetNodeStringValue(itrNode->second, "");
                            ptzNode.auxiliaryCommands.push_back(aux);
                        }
                    }

                    ptzNodes->push_back(ptzNode);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetPresetsXml(const std::string &xmlObject, std::vector<PtzPreset_s> *ptzPresets)
        {
            if (ptzPresets == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "ptzPresets is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getPresetsResponse;
                std::string rootKey = "env:Envelope.env:Body.tptz:GetPresetsResponse";
                if (!GetChildNode(pt, getPresetsResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetPresetsResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getPresetsResponse.begin(); itr != getPresetsResponse.end(); itr++)
                {
                    PtzPreset_s ptzPreset;
                    ptzPreset.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    ptzPreset.name = GetNodeStringValue(itr->second, "tt:Name");

                    boost::property_tree::ptree ptzVector;
                    std::string ptzKey = "tt:PTZVector";
                    if (GetChildNode(itr->second, ptzVector, ptzKey))
                    {
                        ptzPreset.ptzPosition = boost::make_shared<PtzVector_s>();

                        boost::property_tree::ptree panTilt;
                        std::string panTiltKey = "tt:PanTilt";
                        if (GetChildNode(ptzVector, panTilt, panTiltKey))
                        {
                            ptzPreset.ptzPosition->panTilt = boost::make_shared<Vector2D_s>();

                            float x = StringToFloat(GetNodeStringValue(panTilt, "<xmlattr>.x"));
                            float y = StringToFloat(GetNodeStringValue(panTilt, "<xmlattr>.y"));
                            ptzPreset.ptzPosition->panTilt->x = x;
                            ptzPreset.ptzPosition->panTilt->y = y;
                        }

                        boost::property_tree::ptree zoom;
                        std::string zoomKey = "tt:Zoom";
                        if (GetChildNode(ptzVector, zoom, zoomKey))
                        {
                            ptzPreset.ptzPosition->zoom = boost::make_shared<Vector1D_s>();

                            float x = StringToFloat(GetNodeStringValue(zoom, "<xmlattr>.x"));
                            ptzPreset.ptzPosition->zoom->x = x;
                            ptzPreset.ptzPosition->zoom->space = GetNodeStringValue(zoom, "<xmlattr>.space");
                        }
                    }

                    ptzPresets->push_back(ptzPreset);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseSetPresetXml(const std::string &xmlObject, std::string *presetToken)
        {
            if (presetToken == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "presetToken is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                *presetToken = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:SetPresetResponse.tptz:PresetToken");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseCreatePresetTourXml(const std::string &xmlObject, std::string *presetTourToken)
        {
            if (presetTourToken == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "presetTourToken is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                *presetTourToken = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:CreatePresetTour.tptz:PresetTourToken");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetPtzConfigurationsXml(const std::string &xmlObject, std::vector<PtzConfiguration_s> *ptzConfigurations)
        {
            if (ptzConfigurations == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "ptzConfigurations is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getConfigurationResponse;
                std::string rootKey = "env:Envelope.env:Body.tptz:GetConfigurationResponse";
                if (!GetChildNode(pt, getConfigurationResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetConfigurationResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getConfigurationResponse.begin(); itr != getConfigurationResponse.end(); itr++)
                {
                    PtzConfiguration_s ptzConfiguration;
                    ptzConfiguration.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    ptzConfiguration.name = GetNodeStringValue(itr->second, "tt:Name");
                    ptzConfiguration.useCount = GetNodeIntValue(itr->second, "tt:UseCount");
                    ptzConfiguration.nodeToken = GetNodeStringValue(itr->second, "tt:NodeToken");
                    ptzConfiguration.absPantTiltPosSpace = GetNodeStringValue(itr->second, "tt:DefaultAbsolutePantTiltPositionSpace");
                    ptzConfiguration.absZoomPosSpace = GetNodeStringValue(itr->second, "tt:DefaultAbsoluteZoomPositionSpace");
                    ptzConfiguration.relativePanTiltTransSpace = GetNodeStringValue(itr->second, "tt:DefaultRelativePanTiltTranslationSpace");
                    ptzConfiguration.relativeZoomTransSpace = GetNodeStringValue(itr->second, "tt:DefaultRelativeZoomTranslationSpace");
                    ptzConfiguration.continuousPanTiltVelocitySpace = GetNodeStringValue(itr->second, "tt:DefaultContinuousPanTiltVelocitySpace");
                    ptzConfiguration.continuousZoomVelocitySpace = GetNodeStringValue(itr->second, "tt:DefaultContinuousZoomVelocitySpace");
                    ptzConfiguration.defaultPTZTimeout = GetNodeStringValue(itr->second, "tt:DefaultPTZTimeout");

                    boost::property_tree::ptree defaultPTZSpeed;
                    std::string defaultPTZSpeedKey = "tt:DefaultPTZSpeed";
                    if (GetChildNode(itr->second, defaultPTZSpeed, defaultPTZSpeedKey))
                    {
                        ptzConfiguration.defaultPTZSpeed = boost::make_shared<PtzVector_s>();
                        boost::property_tree::ptree panTilt;
                        std::string panTiltKey = "tt:PanTilt";
                        if (GetChildNode(defaultPTZSpeed, panTilt, panTiltKey))
                        {
                            ptzConfiguration.defaultPTZSpeed->panTilt = boost::make_shared<Vector2D_s>();

                            float x = StringToFloat(GetNodeStringValue(panTilt, "<xmlattr>.x"));
                            float y = StringToFloat(GetNodeStringValue(panTilt, "<xmlattr>.y"));
                            ptzConfiguration.defaultPTZSpeed->panTilt->x = x;
                            ptzConfiguration.defaultPTZSpeed->panTilt->y = y;
                        }

                        boost::property_tree::ptree zoom;
                        std::string zoomKey = "tt:Zoom";
                        if (GetChildNode(defaultPTZSpeed, zoom, zoomKey))
                        {
                            ptzConfiguration.defaultPTZSpeed->zoom = boost::make_shared<Vector1D_s>();

                            float x = StringToFloat(GetNodeStringValue(zoom, "<xmlattr>.x"));
                            ptzConfiguration.defaultPTZSpeed->zoom->x = x;
                            ptzConfiguration.defaultPTZSpeed->zoom->space = GetNodeStringValue(zoom, "<xmlattr>.space");
                        }
                    }

                    ptzConfigurations->push_back(ptzConfiguration);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetPtzConfigurationXml(const std::string &xmlObject, PtzConfiguration_s *ptzConfiguration)
        {
            if (ptzConfiguration == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "ptzConfiguration is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                ptzConfiguration->token = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.<xmlattr>.token");
                ptzConfiguration->name = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:Name");
                ptzConfiguration->useCount = GetNodeIntValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:UseCount");
                ptzConfiguration->nodeToken = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:NodeToken");
                ptzConfiguration->absPantTiltPosSpace = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:DefaultAbsolutePantTiltPositionSpace");
                ptzConfiguration->absZoomPosSpace = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:DefaultAbsoluteZoomPositionSpace");
                ptzConfiguration->relativePanTiltTransSpace = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:DefaultRelativePanTiltTranslationSpace");
                ptzConfiguration->relativeZoomTransSpace = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:DefaultRelativeZoomTranslationSpace");
                ptzConfiguration->continuousPanTiltVelocitySpace = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:DefaultContinuousPanTiltVelocitySpace");
                ptzConfiguration->continuousZoomVelocitySpace = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:DefaultContinuousZoomVelocitySpace");
                ptzConfiguration->defaultPTZTimeout = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:DefaultPTZTimeout");

                boost::property_tree::ptree defaultPTZSpeed;
                std::string defaultPTZSpeedKey = "env:Envelope.env:Body.tptz:GetConfigurationResponse.tptz:PTZConfiguration.tt:DefaultPTZSpeed";
                if (GetChildNode(pt, defaultPTZSpeed, defaultPTZSpeedKey))
                {
                    ptzConfiguration->defaultPTZSpeed = boost::make_shared<PtzVector_s>();
                    boost::property_tree::ptree panTilt;
                    std::string panTiltKey = "tt:PanTilt";
                    if (GetChildNode(defaultPTZSpeed, panTilt, panTiltKey))
                    {
                        ptzConfiguration->defaultPTZSpeed->panTilt = boost::make_shared<Vector2D_s>();

                        float x = StringToFloat(GetNodeStringValue(panTilt, "<xmlattr>.x"));
                        float y = StringToFloat(GetNodeStringValue(panTilt, "<xmlattr>.y"));
                        ptzConfiguration->defaultPTZSpeed->panTilt->x = x;
                        ptzConfiguration->defaultPTZSpeed->panTilt->y = y;
                    }

                    boost::property_tree::ptree zoom;
                    std::string zoomKey = "tt:Zoom";
                    if (GetChildNode(defaultPTZSpeed, zoom, zoomKey))
                    {
                        ptzConfiguration->defaultPTZSpeed->zoom = boost::make_shared<Vector1D_s>();

                        float x = StringToFloat(GetNodeStringValue(zoom, "<xmlattr>.x"));
                        ptzConfiguration->defaultPTZSpeed->zoom->x = x;
                        ptzConfiguration->defaultPTZSpeed->zoom->space = GetNodeStringValue(zoom, "<xmlattr>.space");
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetPresetToursXml(const std::string &xmlObject, std::vector<PresetTour_s> *presetTours)
        {
            if (presetTours == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "presetTours is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getPresetToursResponse;
                std::string rootKey = "env:Envelope.env:Body.tptz:GetPresetToursResponse";
                if (!GetChildNode(pt, getPresetToursResponse, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetPresetToursResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getPresetToursResponse.begin(); itr != getPresetToursResponse.end(); itr++)
                {
                    PresetTour_s presetTour;
                    presetTour.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
                    presetTour.name = GetNodeStringValue(itr->second, "tt:Name");
                    presetTour.autoStart = GetNodeBoolValue(itr->second, "tt:AutoStart");
                    std::string state = GetNodeStringValue(itr->second, "tt:Status.tt:State");
                    presetTour.status.state = StringToPtzPresetTourState(state);

                    for (boost::property_tree::ptree::iterator tourSpotItr = itr->second.begin(); tourSpotItr != itr->second.end(); tourSpotItr++)
                    {
                        if (tourSpotItr->first != "tt:TourSpot")
                        {
                            continue;
                        }
                        PtzPresetTourSpot_s tourSpot;

                        tourSpot.stayTime = GetNodeStringValue(tourSpotItr->second, "tt:StayTime");

                        boost::property_tree::ptree speed;
                        std::string speedKey = "tt:Speed";
                        if (GetChildNode(tourSpotItr->second, speed, speedKey))
                        {
                            tourSpot.speed = boost::make_shared<PtzVector_s>();

                            boost::property_tree::ptree panTilt;
                            std::string panTiltKey = "tt:PanTilt";
                            if (GetChildNode(speed, panTilt, panTiltKey))
                            {
                                tourSpot.speed->panTilt = boost::make_shared<Vector2D_s>();

                                float x = StringToFloat(GetNodeStringValue(panTilt, "<xmlattr>.x"));
                                float y = StringToFloat(GetNodeStringValue(panTilt, "<xmlattr>.y"));
                                tourSpot.speed->panTilt->x = x;
                                tourSpot.speed->panTilt->y = y;
                            }

                            boost::property_tree::ptree zoom;
                            std::string zoomKey = "tt:Zoom";
                            if (GetChildNode(speed, zoom, zoomKey))
                            {
                                tourSpot.speed->zoom = boost::make_shared<Vector1D_s>();

                                float x = StringToFloat(GetNodeStringValue(zoom, "<xmlattr>.x"));
                                tourSpot.speed->zoom->x = x;
                                tourSpot.speed->zoom->space = GetNodeStringValue(zoom, "<xmlattr>.space");
                            }
                        }

                        presetTour.tourSpot.push_back(tourSpot);
                    }

                    presetTours->push_back(presetTour);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseSendAuxiliaryCommandXml(const std::string &xmlObject, std::string *auxiliaryData)
        {
            if (auxiliaryData == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "auxiliaryData is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                *auxiliaryData = GetNodeStringValue(pt, "env:Envelope.env:Body.tptz:SendAuxiliaryCommandResponse.tptz:AuxiliaryData");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetImagingSettingsXml(const std::string &xmlObject, ImagingSettings20_s *imagingSettings20)
        {
            if (imagingSettings20 == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "imagingSettings20 is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree imagingSettingsNode;
                std::string rootKey = "env:Envelope.env:Body.timg:GetImagingSettingsResponse.timg:ImagingSettings";
                if (!GetChildNode(pt, imagingSettingsNode, rootKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find ImagingSettings node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                boost::property_tree::ptree backlightCompensationNode;
                std::string backlightCompensationKey = "tt:BacklightCompensation";
                if (GetChildNode(imagingSettingsNode, backlightCompensationNode, backlightCompensationKey))
                {
                    imagingSettings20->backlightCompensation = boost::make_shared<BacklightCompensation20_s>();

                    imagingSettings20->backlightCompensation->level = -1;
                    std::string level = GetNodeStringValue(backlightCompensationNode, "tt:Level");
                    if (!level.empty())
                    {
                        imagingSettings20->backlightCompensation->level = StringToFloat(level);
                    }

                    imagingSettings20->backlightCompensation->mode = StringToBacklightCompensationMode(GetNodeStringValue(backlightCompensationNode, "tt:Mode"));
                }

                imagingSettings20->brightness = -1;
                std::string brightness = GetNodeStringValue(imagingSettingsNode, "tt:Brightness");
                if (!brightness.empty())
                {
                    imagingSettings20->brightness = StringToFloat(brightness);
                }

                imagingSettings20->colorSaturation = -1;
                std::string colorSaturation = GetNodeStringValue(imagingSettingsNode, "tt:ColorSaturation");
                if (!colorSaturation.empty())
                {
                    imagingSettings20->colorSaturation = StringToFloat(colorSaturation);
                }

                imagingSettings20->contrast = -1;
                std::string contrast = GetNodeStringValue(imagingSettingsNode, "tt:Contrast");
                if (!contrast.empty())
                {
                    imagingSettings20->contrast = StringToFloat(contrast);
                }

                imagingSettings20->sharpness = -1;
                std::string sharpness = GetNodeStringValue(imagingSettingsNode, "tt:Sharpness");
                if (!sharpness.empty())
                {
                    imagingSettings20->sharpness = StringToFloat(sharpness);
                }

                boost::property_tree::ptree exposureNode;
                std::string exposureKey = "tt:Exposure";
                if (GetChildNode(imagingSettingsNode, exposureNode, exposureKey))
                {
                    imagingSettings20->exposure = boost::make_shared<Exposure20_s>();
                    imagingSettings20->exposure->mode = StringToExposureMode(GetNodeStringValue(exposureNode, "tt:Mode"));

                    imagingSettings20->exposure->priority = ExposurePriorityInvalid;
                    std::string priority = GetNodeStringValue(exposureNode, "tt:Priority");
                    if (!priority.empty())
                    {
                        imagingSettings20->exposure->priority = StringToExposurePriority(priority);
                    }

                    boost::property_tree::ptree windowNode;
                    std::string windowKey = "tt:Window";
                    if (GetChildNode(imagingSettingsNode, windowNode, windowKey))
                    {
                        imagingSettings20->exposure->window = boost::make_shared<Rectangle_s>();

                        imagingSettings20->exposure->window->bottom = -1;
                        std::string bottom = GetNodeStringValue(windowNode, "<xmlattr>.bottom");
                        if (!bottom.empty())
                        {
                            imagingSettings20->exposure->window->bottom = StringToFloat(bottom);
                        }

                        imagingSettings20->exposure->window->top = -1;
                        std::string top = GetNodeStringValue(windowNode, "<xmlattr>.top");
                        if (!top.empty())
                        {
                            imagingSettings20->exposure->window->top = StringToFloat(top);
                        }

                        imagingSettings20->exposure->window->right = -1;
                        std::string right = GetNodeStringValue(windowNode, "<xmlattr>.right");
                        if (!right.empty())
                        {
                            imagingSettings20->exposure->window->right = StringToFloat(right);
                        }

                        imagingSettings20->exposure->window->left = -1;
                        std::string left = GetNodeStringValue(windowNode, "<xmlattr>.left");
                        if (!left.empty())
                        {
                            imagingSettings20->exposure->window->left = StringToFloat(left);
                        }
                    }

                    imagingSettings20->exposure->minExposureTime = -1;
                    std::string minExposureTime = GetNodeStringValue(exposureNode, "tt:MinExposureTime");
                    if (!minExposureTime.empty())
                    {
                        imagingSettings20->exposure->minExposureTime = StringToFloat(minExposureTime);
                    }

                    imagingSettings20->exposure->maxExposureTime = -1;
                    std::string maxExposureTime = GetNodeStringValue(exposureNode, "tt:MaxExposureTime");
                    if (!maxExposureTime.empty())
                    {
                        imagingSettings20->exposure->maxExposureTime = StringToFloat(maxExposureTime);
                    }

                    imagingSettings20->exposure->minGain = -1;
                    std::string minGain = GetNodeStringValue(exposureNode, "tt:MinGain");
                    if (!minGain.empty())
                    {
                        imagingSettings20->exposure->minGain = StringToFloat(minGain);
                    }

                    imagingSettings20->exposure->maxGain = -1;
                    std::string maxGain = GetNodeStringValue(exposureNode, "tt:MaxGain");
                    if (!maxGain.empty())
                    {
                        imagingSettings20->exposure->maxGain = StringToFloat(maxGain);
                    }

                    imagingSettings20->exposure->minIris = -1;
                    std::string minIris = GetNodeStringValue(exposureNode, "tt:MinIris");
                    if (!minIris.empty())
                    {
                        imagingSettings20->exposure->minIris = StringToFloat(minIris);
                    }

                    imagingSettings20->exposure->maxIris = -1;
                    std::string maxIris = GetNodeStringValue(exposureNode, "tt:MaxIris");
                    if (!maxIris.empty())
                    {
                        imagingSettings20->exposure->maxIris = StringToFloat(maxIris);
                    }

                    imagingSettings20->exposure->exposureTime = -1;
                    std::string exposureTime = GetNodeStringValue(exposureNode, "tt:ExposureTime");
                    if (!exposureTime.empty())
                    {
                        imagingSettings20->exposure->exposureTime = StringToFloat(exposureTime);
                    }
                    imagingSettings20->exposure->gain = -1;
                    std::string gain = GetNodeStringValue(exposureNode, "tt:Gain");
                    if (!gain.empty())
                    {
                        imagingSettings20->exposure->gain = StringToFloat(gain);
                    }
                    imagingSettings20->exposure->iris = -1;
                    std::string iris = GetNodeStringValue(exposureNode, "tt:Iris");
                    if (!iris.empty())
                    {
                        imagingSettings20->exposure->iris = StringToFloat(iris);
                    }
                }

                boost::property_tree::ptree focusNode;
                std::string focusKey = "tt:Focus";
                if (GetChildNode(imagingSettingsNode, focusNode, focusKey))
                {
                    imagingSettings20->focus = boost::make_shared<FocusConfiguration20_s>();
                    imagingSettings20->focus->autoFocusMode = StringToAutoFocusMode(GetNodeStringValue(focusNode, "tt:AutoFocusMode"));

                    imagingSettings20->focus->defaultSpeed = -1;
                    std::string defaultSpeed = GetNodeStringValue(focusNode, "tt:DefaultSpeed");
                    if (!defaultSpeed.empty())
                    {
                        imagingSettings20->focus->defaultSpeed = StringToFloat(defaultSpeed);
                    }
                    imagingSettings20->focus->nearLimit = -1;
                    std::string nearLimit = GetNodeStringValue(focusNode, "tt:NearLimit");
                    if (!nearLimit.empty())
                    {
                        imagingSettings20->focus->nearLimit = StringToFloat(nearLimit);
                    }
                    imagingSettings20->focus->farLimit = -1;
                    std::string farLimit = GetNodeStringValue(focusNode, "tt:FarLimit");
                    if (!farLimit.empty())
                    {
                        imagingSettings20->focus->farLimit = StringToFloat(farLimit);
                    }

                    imagingSettings20->focus->afMode = GetNodeStringValue(focusNode, "<xmlattr>.AFMode");
                }

                imagingSettings20->irCutFilter = IrCutFilterModeInvalid;
                std::string irCutFilter = GetNodeStringValue(imagingSettingsNode, "tt:IrCutFilter");
                if (!irCutFilter.empty())
                {
                    imagingSettings20->irCutFilter = StringToIrCutFilterMode(irCutFilter);
                }

                boost::property_tree::ptree wideDynamicRangeNode;
                std::string wideDynamicRangeKey = "tt:WideDynamicRange";
                if (GetChildNode(imagingSettingsNode, wideDynamicRangeNode, wideDynamicRangeKey))
                {
                    imagingSettings20->wideDynamicRange = boost::make_shared<WideDynamicRange20_s>();

                    imagingSettings20->wideDynamicRange->mode = StringToWideDynamicMode(GetNodeStringValue(wideDynamicRangeNode, "tt:Mode"));
                    imagingSettings20->wideDynamicRange->level = -1;
                    std::string level = GetNodeStringValue(wideDynamicRangeNode, "tt:Level");
                    if (!level.empty())
                    {
                        imagingSettings20->wideDynamicRange->level = StringToFloat(level);
                    }
                }

                boost::property_tree::ptree whiteBalanceNode;
                std::string whiteBalanceKey = "tt:WhiteBalance";
                if (GetChildNode(imagingSettingsNode, whiteBalanceNode, whiteBalanceKey))
                {
                    imagingSettings20->whiteBalance = boost::make_shared<WhiteBalance20_s>();

                    imagingSettings20->whiteBalance->mode = StringToWhiteBalanceMode(GetNodeStringValue(whiteBalanceNode, "tt:Mode"));

                    imagingSettings20->whiteBalance->crGain = -1;
                    std::string crGain = GetNodeStringValue(whiteBalanceNode, "tt:CrGain");
                    if (!crGain.empty())
                    {
                        imagingSettings20->whiteBalance->crGain = StringToFloat(crGain);
                    }
                    imagingSettings20->whiteBalance->cbGain = -1;
                    std::string cbGain = GetNodeStringValue(whiteBalanceNode, "tt:CbGain");
                    if (!cbGain.empty())
                    {
                        imagingSettings20->whiteBalance->cbGain = StringToFloat(cbGain);
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetMoveOptionsXml(const std::string &xmlObject, MoveOptions20_s *moveOptions20)
        {
            if (moveOptions20 == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "moveOptions20 is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree moveOptionsNode;
                std::string moveOptionsKey = "env:Envelope.env:Body.timg:GetMoveOptionsResponse.timg:MoveOptions";
                if (!GetChildNode(pt, moveOptionsNode, moveOptionsKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find MoveOptions node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                boost::property_tree::ptree absoluteNode;
                std::string absoluteKey = "tt:Absolute";
                if (GetChildNode(moveOptionsNode, absoluteNode, absoluteKey))
                {
                    moveOptions20->absolute = boost::make_shared<AbsoluteFocusOptions_s>();
                    float max = StringToFloat(GetNodeStringValue(absoluteNode, "tt:Position.tt:Max"));
                    float min = StringToFloat(GetNodeStringValue(absoluteNode, "tt:Position.tt:Min"));
                    moveOptions20->absolute->position.max = max;
                    moveOptions20->absolute->position.min = min;

                    boost::property_tree::ptree speedNode;
                    std::string speedKey = "tt:Speed";
                    if (GetChildNode(absoluteNode, speedNode, speedKey))
                    {
                        moveOptions20->absolute->speed = boost::make_shared<FloatRange_s>();
                        float max = StringToFloat(GetNodeStringValue(speedNode, "tt:Max"));
                        float min = StringToFloat(GetNodeStringValue(speedNode, "tt:Min"));
                        moveOptions20->absolute->speed->max = max;
                        moveOptions20->absolute->speed->min = min;
                    }
                }

                boost::property_tree::ptree relativeNode;
                std::string relativeKey = "tt:Relative";
                if (GetChildNode(moveOptionsNode, relativeNode, relativeKey))
                {
                    moveOptions20->relative = boost::make_shared<RelativeFocusOptions20_s>();
                    float max = StringToFloat(GetNodeStringValue(relativeNode, "tt:Distance.tt:Max"));
                    float min = StringToFloat(GetNodeStringValue(relativeNode, "tt:Distance.tt:Min"));
                    moveOptions20->relative->distance.max = max;
                    moveOptions20->relative->distance.min = min;

                    boost::property_tree::ptree speedNode;
                    std::string speedKey = "tt:Speed";
                    if (GetChildNode(relativeNode, speedNode, speedKey))
                    {
                        moveOptions20->relative->speed = boost::make_shared<FloatRange_s>();
                        float max = StringToFloat(GetNodeStringValue(speedNode, "tt:Max"));
                        float min = StringToFloat(GetNodeStringValue(speedNode, "tt:Min"));
                        moveOptions20->relative->speed->max = max;
                        moveOptions20->relative->speed->min = min;
                    }
                }

                boost::property_tree::ptree continuousNode;
                std::string continuousKey = "tt:Continuous";
                if (GetChildNode(moveOptionsNode, continuousNode, continuousKey))
                {
                    moveOptions20->continuous = boost::make_shared<ContinuousFocusOptions_s>();
                    float max = StringToFloat(GetNodeStringValue(continuousNode, "tt:Speed.tt:Max"));
                    float min = StringToFloat(GetNodeStringValue(continuousNode, "tt:Speed.tt:Min"));

                    moveOptions20->continuous->speed.max = max;
                    moveOptions20->continuous->speed.min = min;
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetOptionsXml(const std::string &xmlObject, ImagingOptions20_s *imagingOptions20)
        {
            if (imagingOptions20 == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "imagingOptions20 is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree imagingOptions20Node;
                std::string imagingOptions20Key = "env:Envelope.env:Body.timg:GetOptionsResponse.timg:ImagingOptions";
                if (!GetChildNode(pt, imagingOptions20Node, imagingOptions20Key))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find ImagingOptions node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                boost::property_tree::ptree backlightCompensationNode;
                std::string backlightCompensationKey = "tt:BacklightCompensation";
                if (GetChildNode(imagingOptions20Node, backlightCompensationNode, backlightCompensationKey))
                {
                    imagingOptions20->backlightCompensation = boost::make_shared<BacklightCompensationOptions20_s>();
                    for (boost::property_tree::ptree::iterator itr = backlightCompensationNode.begin(); itr != backlightCompensationNode.end(); itr++)
                    {
                        if (itr->first == "tt:Mode")
                        {
                            BacklightCompensationMode_e mode = StringToBacklightCompensationMode(GetNodeStringValue(itr->second, ""));
                            imagingOptions20->backlightCompensation->mode.push_back(mode);
                        }
                        else if (itr->first == "tt:Level")
                        {
                            imagingOptions20->backlightCompensation->level = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->backlightCompensation->level->max = max;
                            imagingOptions20->backlightCompensation->level->min = min;
                        }
                    }
                }

                boost::property_tree::ptree brightnessNode;
                std::string brightnessKey = "tt:Brightness";
                if (GetChildNode(imagingOptions20Node, brightnessNode, brightnessKey))
                {
                    imagingOptions20->brightness = boost::make_shared<FloatRange_s>();
                    float max = StringToFloat(GetNodeStringValue(brightnessNode, "tt:Max"));
                    float min = StringToFloat(GetNodeStringValue(brightnessNode, "tt:Min"));

                    imagingOptions20->brightness->max = max;
                    imagingOptions20->brightness->min = min;
                }

                boost::property_tree::ptree colorSaturationNode;
                std::string colorSaturationKey = "tt:ColorSaturation";
                if (GetChildNode(imagingOptions20Node, colorSaturationNode, colorSaturationKey))
                {
                    imagingOptions20->colorSaturation = boost::make_shared<FloatRange_s>();
                    float max = StringToFloat(GetNodeStringValue(colorSaturationNode, "tt:Max"));
                    float min = StringToFloat(GetNodeStringValue(colorSaturationNode, "tt:Min"));

                    imagingOptions20->colorSaturation->max = max;
                    imagingOptions20->colorSaturation->min = min;
                }

                boost::property_tree::ptree contrastNode;
                std::string contrastKey = "tt:Contrast";
                if (GetChildNode(imagingOptions20Node, contrastNode, contrastKey))
                {
                    imagingOptions20->contrast = boost::make_shared<FloatRange_s>();
                    float max = StringToFloat(GetNodeStringValue(contrastNode, "tt:Max"));
                    float min = StringToFloat(GetNodeStringValue(contrastNode, "tt:Min"));

                    imagingOptions20->contrast->max = max;
                    imagingOptions20->contrast->min = min;
                }

                boost::property_tree::ptree exposureNode;
                std::string exposureKey = "tt:Exposure";
                if (GetChildNode(imagingOptions20Node, exposureNode, exposureKey))
                {
                    imagingOptions20->exposure = boost::make_shared<ExposureOptions20_s>();

                    for (boost::property_tree::ptree::iterator itr = exposureNode.begin(); itr != exposureNode.end(); itr++)
                    {
                        if (itr->first == "tt:Mode")
                        {
                            ExposureMode_e mode = StringToExposureMode(GetNodeStringValue(itr->second, ""));
                            imagingOptions20->exposure->mode.push_back(mode);
                        }
                        else if (itr->first == "tt:Priority")
                        {
                            ExposurePriority_e priority = StringToExposurePriority(GetNodeStringValue(itr->second, ""));
                            imagingOptions20->exposure->priority.push_back(priority);
                        }
                        else if (itr->first == "tt:MinExposureTime")
                        {
                            imagingOptions20->exposure->minExposureTime = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->exposure->minExposureTime->max = max;
                            imagingOptions20->exposure->minExposureTime->min = min;
                        }
                        else if (itr->first == "tt:MaxExposureTime")
                        {
                            imagingOptions20->exposure->maxExposureTime = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->exposure->maxExposureTime->max = max;
                            imagingOptions20->exposure->maxExposureTime->min = min;
                        }
                        else if (itr->first == "tt:MinGain")
                        {
                            imagingOptions20->exposure->minGain = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->exposure->minGain->max = max;
                            imagingOptions20->exposure->minGain->min = min;
                        }
                        else if (itr->first == "tt:MaxGain")
                        {
                            imagingOptions20->exposure->maxGain = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->exposure->maxGain->max = max;
                            imagingOptions20->exposure->maxGain->min = min;
                        }
                        else if (itr->first == "tt:MinIris")
                        {
                            imagingOptions20->exposure->minIris = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->exposure->minIris->max = max;
                            imagingOptions20->exposure->minIris->min = min;
                        }
                        else if (itr->first == "tt:MaxIris")
                        {
                            imagingOptions20->exposure->maxIris = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->exposure->maxIris->max = max;
                            imagingOptions20->exposure->maxIris->min = min;
                        }
                        else if (itr->first == "tt:ExposureTime")
                        {
                            imagingOptions20->exposure->exposureTime = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->exposure->exposureTime->max = max;
                            imagingOptions20->exposure->exposureTime->min = min;
                        }
                        else if (itr->first == "tt:Gain")
                        {
                            imagingOptions20->exposure->gain = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->exposure->gain->max = max;
                            imagingOptions20->exposure->gain->min = min;
                        }
                        else if (itr->first == "tt:Iris")
                        {
                            imagingOptions20->exposure->iris = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->exposure->iris->max = max;
                            imagingOptions20->exposure->iris->min = min;
                        }
                    }
                }

                boost::property_tree::ptree focusNode;
                std::string focusKey = "tt:Focus";
                if (GetChildNode(imagingOptions20Node, focusNode, focusKey))
                {
                    imagingOptions20->focus = boost::make_shared<FocusOptions20_s>();

                    for (boost::property_tree::ptree::iterator itr = focusNode.begin(); itr != focusNode.end(); itr++)
                    {
                        if (itr->first == "tt:AutoFocusModes")
                        {
                            AutoFocusMode_e autoFocusModes = StringToAutoFocusMode(GetNodeStringValue(itr->second, ""));
                            imagingOptions20->focus->autoFocusModes.push_back(autoFocusModes);
                        }
                        else if (itr->first == "tt:DefaultSpeed")
                        {
                            imagingOptions20->focus->defaultSpeed = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->focus->defaultSpeed->max = max;
                            imagingOptions20->focus->defaultSpeed->min = min;
                        }
                        else if (itr->first == "tt:NearLimit")
                        {
                            imagingOptions20->focus->nearLimit = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->focus->nearLimit->max = max;
                            imagingOptions20->focus->nearLimit->min = min;
                        }
                        else if (itr->first == "tt:FarLimit")
                        {
                            imagingOptions20->focus->farLimit = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->focus->farLimit->max = max;
                            imagingOptions20->focus->farLimit->min = min;
                        }
                    }
                }

                boost::property_tree::ptree sharpnessNode;
                std::string sharpnessKey = "tt:Sharpness";
                if (GetChildNode(imagingOptions20Node, sharpnessNode, sharpnessKey))
                {
                    imagingOptions20->sharpness = boost::make_shared<FloatRange_s>();

                    float max = StringToFloat(GetNodeStringValue(sharpnessNode, "tt:Max"));
                    float min = StringToFloat(GetNodeStringValue(sharpnessNode, "tt:Min"));

                    imagingOptions20->sharpness->max = max;
                    imagingOptions20->sharpness->min = min;
                }

                boost::property_tree::ptree wideDynamicRangeNode;
                std::string wideDynamicRangeKey = "tt:WideDynamicRange";
                if (GetChildNode(imagingOptions20Node, wideDynamicRangeNode, wideDynamicRangeKey))
                {
                    imagingOptions20->wideDynamicRange = boost::make_shared<WideDynamicRangeOptions20_s>();

                    for (boost::property_tree::ptree::iterator itr = wideDynamicRangeNode.begin(); itr != wideDynamicRangeNode.end(); itr++)
                    {
                        if (itr->first == "tt:Mode")
                        {
                            WideDynamicMode_e mode = StringToWideDynamicMode(GetNodeStringValue(itr->second, ""));
                            imagingOptions20->wideDynamicRange->mode.push_back(mode);
                        }
                        else if (itr->first == "tt:Level")
                        {
                            imagingOptions20->wideDynamicRange->level = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->wideDynamicRange->level->max = max;
                            imagingOptions20->wideDynamicRange->level->min = min;
                        }
                    }
                }

                boost::property_tree::ptree whiteBalanceNode;
                std::string whiteBalanceKey = "tt:WhiteBalance";
                if (GetChildNode(imagingOptions20Node, whiteBalanceNode, whiteBalanceKey))
                {
                    imagingOptions20->whiteBalance = boost::make_shared<WhiteBalanceOptions20_s>();
                    for (boost::property_tree::ptree::iterator itr = whiteBalanceNode.begin(); itr != whiteBalanceNode.end(); itr++)
                    {
                        if (itr->first == "tt:Mode")
                        {
                            WhiteBalanceMode_e mode = StringToWhiteBalanceMode(GetNodeStringValue(itr->second, ""));
                            imagingOptions20->whiteBalance->mode.push_back(mode);
                        }
                        else if (itr->first == "tt:YrGain")
                        {
                            imagingOptions20->whiteBalance->yrGain = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->whiteBalance->yrGain->max = max;
                            imagingOptions20->whiteBalance->yrGain->min = min;
                        }
                        else if (itr->first == "tt:YbGain")
                        {
                            imagingOptions20->whiteBalance->ybGain = boost::make_shared<FloatRange_s>();
                            float max = StringToFloat(GetNodeStringValue(itr->second, "tt:Max"));
                            float min = StringToFloat(GetNodeStringValue(itr->second, "tt:Min"));

                            imagingOptions20->whiteBalance->ybGain->max = max;
                            imagingOptions20->whiteBalance->ybGain->min = min;
                        }
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetRulesXml(const std::string &xmlObject, std::vector<Config_s> *rules)
        {
            if (rules == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "rules is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getRulesResponseNode;
                std::string getRulesResponseKey = "env:Envelope.env:Body.tan:GetRulesResponse";
                if (!GetChildNode(pt, getRulesResponseNode, getRulesResponseKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetRulesResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getRulesResponseNode.begin(); itr != getRulesResponseNode.end(); itr++)
                {
                    Config_s config;
                    config.name = GetNodeStringValue(itr->second, "<xmlattr>.Name");
                    config.type = GetNodeStringValue(itr->second, "<xmlattr>.Type");

                    boost::property_tree::ptree parametersNode;
                    std::string parametersKey = "tt:Parameters";
                    if (GetChildNode(itr->second, parametersNode, parametersKey))
                    {
                        for (boost::property_tree::ptree::iterator parametersItr = parametersNode.begin(); parametersItr != parametersNode.end(); parametersItr++)
                        {
                            if (parametersItr->first == "tt:SimpleItem")
                            {
                                ItemListSimpleItem_s simpleItem;
                                simpleItem.name = GetNodeStringValue(parametersItr->second, "<xmlattr>.Name");
                                simpleItem.value = GetNodeStringValue(parametersItr->second, "<xmlattr>.Value");

                                if ("ActiveCells" == simpleItem.name)
                                {
                                    char temp[256] = {0};
                                    int retLen = base64_64_to_bits(temp, simpleItem.value.c_str());

                                    if (retLen > 0 && retLen < 256)
                                        tiff6_unPackBits(temp, retLen, simpleItem.ActiveCells, 256);
                                }

                                config.parameters.simpleItem.push_back(simpleItem);
                            }
                            else if (parametersItr->first == "tt:ElementItem")
                            {
                                ItemListElementItem_s elementItem;
                                elementItem.name = GetNodeStringValue(parametersItr->second, "<xmlattr>.Name");
                                config.parameters.elementItem.push_back(elementItem);
                            }
                        }
                    }

                    rules->push_back(config);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetAnalyticsModulesXml(const std::string &xmlObject, std::vector<Config_s> *analyticsModules)
        {
            if (analyticsModules == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "analyticsModules is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getAnalyticsModulesResponseNode;
                std::string getAnalyticsModulesResponseKey = "env:Envelope.env:Body.tan:GetAnalyticsModulesResponse";
                if (!GetChildNode(pt, getAnalyticsModulesResponseNode, getAnalyticsModulesResponseKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetAnalyticsModulesResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = getAnalyticsModulesResponseNode.begin(); itr != getAnalyticsModulesResponseNode.end(); itr++)
                {
                    Config_s config;
                    config.name = GetNodeStringValue(itr->second, "<xmlattr>.Name");
                    config.type = GetNodeStringValue(itr->second, "<xmlattr>.Type");

                    boost::property_tree::ptree parametersNode;
                    std::string parametersKey = "tt:Parameters";
                    if (GetChildNode(itr->second, parametersNode, parametersKey))
                    {
                        for (boost::property_tree::ptree::iterator parametersItr = parametersNode.begin(); parametersItr != parametersNode.end(); parametersItr++)
                        {
                            if (parametersItr->first == "tt:SimpleItem")
                            {
                                ItemListSimpleItem_s simpleItem;
                                simpleItem.name = GetNodeStringValue(parametersItr->second, "<xmlattr>.Name");
                                simpleItem.value = GetNodeStringValue(parametersItr->second, "<xmlattr>.Value");
                                config.parameters.simpleItem.push_back(simpleItem);
                            }
                            else if (parametersItr->first == "tt:ElementItem")
                            {
                                ItemListElementItem_s elementItem;
                                elementItem.name = GetNodeStringValue(parametersItr->second, "<xmlattr>.Name");
                                if (config.type == "tt:CellMotionEngine")
                                {
                                    elementItem.columns = GetNodeIntValue(parametersItr->second, "tt:CellLayout.<xmlattr>.Columns");
                                    elementItem.rows = GetNodeIntValue(parametersItr->second, "tt:CellLayout.<xmlattr>.Rows");

                                    config.columns = elementItem.columns;
                                    config.rows = elementItem.rows;
                                }

                                config.parameters.elementItem.push_back(elementItem);
                            }
                        }
                    }

                    analyticsModules->push_back(config);
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int GetSupportedRules(const std::string &xmlObject, SupportedRules_s *supportedRules)
        {
            if (supportedRules == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "supportedRules is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree supportedRulesNode;
                std::string supportedRulesKey = "env:Envelope.env:Body.tan:GetSupportedRulesResponse.tan:SupportedRules";
                if (!GetChildNode(pt, supportedRulesNode, supportedRulesKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetSupportedRulesResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                supportedRules->limit = GetNodeIntValue(supportedRulesNode, "<xmlattr>.Limit");

                for (boost::property_tree::ptree::iterator itr = supportedRulesNode.begin(); itr != supportedRulesNode.end(); itr++)
                {
                    if (itr->first == "tt:RuleContentSchemaLocation")
                    {
                        std::string ruleContentSchemaLocation = GetNodeStringValue(itr->second, "");
                        supportedRules->ruleContentSchemaLocation.push_back(ruleContentSchemaLocation);
                    }
                    else if (itr->first == "tt:RuleDescription")
                    {
                        ConfigDescription_s ruleDescription;

                        ruleDescription.name = GetNodeBoolValue(itr->second, "<xmlattr>.Name");
                        ruleDescription.fixed = GetNodeBoolValue(itr->second, "<xmlattr>.fixed");
                        ruleDescription.maxInstances = GetNodeStringValue(itr->second, "<xmlattr>.maxInstances");

                        boost::property_tree::ptree parametersNode;
                        std::string parametersKey = "tt:Parameters";
                        if (GetChildNode(itr->second, parametersNode, parametersKey))
                        {
                            for (boost::property_tree::ptree::iterator parametersItr = itr->second.begin(); parametersItr != itr->second.end(); parametersItr++)
                            {
                                if (parametersItr->first == "tt:SimpleItemDescription")
                                {
                                    ItemListDescriSimpleItem_s simpleItemDescription;
                                    simpleItemDescription.name = GetNodeStringValue(parametersItr->second, "<xmlattr>.Name");
                                    simpleItemDescription.type = GetNodeStringValue(parametersItr->second, "<xmlattr>.Type");
                                    ruleDescription.parameters.simpleItem.push_back(simpleItemDescription);
                                }
                                else if (parametersItr->first == "tt:ElementItemDescription")
                                {
                                    ItemListDescriElementItem_s elementItemDescription;
                                    elementItemDescription.name = GetNodeStringValue(parametersItr->second, "<xmlattr>.Name");
                                    elementItemDescription.type = GetNodeStringValue(parametersItr->second, "<xmlattr>.Type");
                                    ruleDescription.parameters.elementItem.push_back(elementItemDescription);
                                }
                            }
                        }

                        supportedRules->ruleDescription.push_back(ruleDescription);
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetEventPropertiesXml(const std::string &xmlObject, GetEventPropertiesResponse_s *eventProperties)
        {
            if (eventProperties == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "eventProperties is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree getEventPropertiesResponseNode;
                std::string getEventPropertiesResponseKey = "env:Envelope.env:Body.tev:GetEventPropertiesResponse";
                if (!GetChildNode(pt, getEventPropertiesResponseNode, getEventPropertiesResponseKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find GetEventPropertiesResponse node" << std::endl;
                    return PARSEXML_ERROR;
                }

                eventProperties->fixedTopicSet = GetNodeBoolValue(getEventPropertiesResponseNode, "wsnt:FixedTopicSet", true);

                for (boost::property_tree::ptree::iterator itr = getEventPropertiesResponseNode.begin(); itr != getEventPropertiesResponseNode.end(); itr++)
                {
                    if (itr->first == "tev:TopicNamespaceLocation")
                    {
                        std::string topicNamespaceLocation = GetNodeStringValue(itr->second, "");
                        eventProperties->topicNamespaceLocation.push_back(topicNamespaceLocation);
                    }
                    else if (itr->first == "wsnt:TopicExpressionDialect")
                    {
                        std::string topicExpressionDialect = GetNodeStringValue(itr->second, "");
                        eventProperties->topicExpressionDialect.push_back(topicExpressionDialect);
                    }
                    else if (itr->first == "tev:MessageContentFilterDialect")
                    {
                        std::string messageContentFilterDialect = GetNodeStringValue(itr->second, "");
                        eventProperties->messageContentFilterDialect.push_back(messageContentFilterDialect);
                    }
                    else if (itr->first == "tev:ProducerPropertiesFilterDialect")
                    {
                        std::string producerPropertiesFilterDialect = GetNodeStringValue(itr->second, "");
                        eventProperties->producerPropertiesFilterDialect.push_back(producerPropertiesFilterDialect);
                    }
                    else if (itr->first == "tev:MessageContentSchemaLocation")
                    {
                        std::string messageContentSchemaLocation = GetNodeStringValue(itr->second, "");
                        eventProperties->messageContentSchemaLocation.push_back(messageContentSchemaLocation);
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseCreatePullPointSubscriptionXml(const std::string &xmlObject, PullPointSubscriptionInfo_s *pullInfo)
        {
            if (pullInfo == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "pullInfo is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                pullInfo->address = GetNodeStringValue(pt, "env:Envelope.env:Body.tev:CreatePullPointSubscriptionResponse.tev:SubscriptionReference.wsa:Address");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParsePullMessagesXml(const std::string &xmlObject, PullMessagesResponse_s *messages)
        {
            if (messages == nullptr || xmlObject.empty())
            {
                // ONVIF_CLIENT_PARSE_PRINT << "messages is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree pullMessagesResponseNode;
                std::string pullMessagesResponseKey = "env:Envelope.env:Body.tev:PullMessagesResponse";
                if (!GetChildNode(pt, pullMessagesResponseNode, pullMessagesResponseKey))
                {
                    // ONVIF_CLIENT_PARSE_PRINT << "no find PullMessagesResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = pullMessagesResponseNode.begin(); itr != pullMessagesResponseNode.end(); itr++)
                {
                    if (itr->first == "wsnt:NotificationMessage")
                    {
                        NotificationMessageHolderType_s notificationMessage;
                        std::string topic = GetNodeStringValue(itr->second, "wsnt:Topic");
                        if (!topic.empty())
                        {
                            notificationMessage.topic = boost::make_shared<TopicExpressionType_s>();
                            notificationMessage.topic->any = topic;
                            notificationMessage.topic->dialect = GetNodeStringValue(itr->second, "wsnt:Topic.<xmlattr>.Dialect");
                        }

                        boost::property_tree::ptree messagesNode;
                        if (GetChildNode(itr->second, messagesNode, "wsnt:Message"))
                        {
                            std::ostringstream stream;
                            boost::property_tree::write_xml(stream, messagesNode);
                            notificationMessage.message = stream.str();
                            // std::string name = GetNodeStringValue(messagesNode, "tt:Message.tt:Data.tt:SimpleItem.<xmlattr>.Name");
                            // std::string value = GetNodeStringValue(messagesNode, "tt:Message.tt:Data.tt:SimpleItem.<xmlattr>.Value");
                            // ONVIF_CLIENT_PARSE_PRINT << "Name : " << name << ", Value : " << value << std::endl;
                        }

                        messages->notificationMessage.push_back(notificationMessage);
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseNotifyXml(const std::string &xmlObject, PullMessagesResponse_s *messages)
        {
            if (messages == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "messages is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree notifyNode;
                std::string notifyKey = "env:Envelope.env:Body.wsnt:Notify";
                if (!GetChildNode(pt, notifyNode, notifyKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find Notify node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                for (boost::property_tree::ptree::iterator itr = notifyNode.begin(); itr != notifyNode.end(); itr++)
                {
                    if (itr->first == "wsnt:NotificationMessage")
                    {
                        NotificationMessageHolderType_s notificationMessage;
                        std::string topic = GetNodeStringValue(itr->second, "wsnt:Topic");
                        if (!topic.empty())
                        {
                            notificationMessage.topic = boost::make_shared<TopicExpressionType_s>();
                            notificationMessage.topic->any = topic;
                            notificationMessage.topic->dialect = GetNodeStringValue(itr->second, "wsnt:Topic.<xmlattr>.Dialect");
                        }

                        boost::property_tree::ptree messagesNode;
                        if (GetChildNode(itr->second, messagesNode, "wsnt:Message"))
                        {
                            std::ostringstream stream;
                            boost::property_tree::write_xml(stream, messagesNode);
                            notificationMessage.message = stream.str();
                            // std::string name = GetNodeStringValue(messagesNode, "tt:Message.tt:Data.tt:SimpleItem.<xmlattr>.Name");
                            // std::string value = GetNodeStringValue(messagesNode, "tt:Message.tt:Data.tt:SimpleItem.<xmlattr>.Value");
                            // ONVIF_CLIENT_PARSE_PRINT << "Name : " << name << ", Value : " << value << std::endl;
                        }

                        messages->notificationMessage.push_back(notificationMessage);
                    }
                }
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseGetEventServiceCapabilitiesXml(const std::string &xmlObject, EventCapabilities_s *eventCapabilities)
        {
            if (eventCapabilities == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "eventCapabilities is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                boost::property_tree::ptree eventCapabilitiesNode;
                std::string eventCapabilitiesKey = "env:Envelope.env:Body.tev:GetServiceCapabilitiesResponse";
                if (!GetChildNode(pt, eventCapabilitiesNode, eventCapabilitiesKey))
                {
                    ONVIF_CLIENT_PARSE_PRINT << "no find PullMessagesResponse node, xml : " << xmlObject << std::endl;
                    return PARSEXML_ERROR;
                }

                eventCapabilities->wsSubscriptionPolicySupport = GetNodeBoolValue(eventCapabilitiesNode, "tev:Capabilities.<xmlattr>.WSSubscriptionPolicySupport");
                eventCapabilities->wsPullPointSupport = GetNodeBoolValue(eventCapabilitiesNode, "tev:Capabilities.<xmlattr>.WSPullPointSupport");
                eventCapabilities->wsPausableSubscriptionMgrItfSupport = GetNodeBoolValue(eventCapabilitiesNode, "tev:Capabilities.<xmlattr>.WSPausableSubscriptionManagerInterfaceSupport");
                eventCapabilities->maxNotificationProducers = GetNodeIntValue(eventCapabilitiesNode, "tev:Capabilities.<xmlattr>.MaxNotificationProducers");
                eventCapabilities->maxPullPoints = GetNodeIntValue(eventCapabilitiesNode, "tev:Capabilities.<xmlattr>.MaxPullPoints");
                eventCapabilities->persistentNotificationStorage = GetNodeBoolValue(eventCapabilitiesNode, "tev:Capabilities.<xmlattr>.PersistentNotificationStorage");
                eventCapabilities->eventBrokerProtocols = GetNodeStringValue(eventCapabilitiesNode, "tev:Capabilities.<xmlattr>.EventBrokerProtocols");
                eventCapabilities->maxEventBrokers = GetNodeIntValue(eventCapabilitiesNode, "tev:Capabilities.<xmlattr>.MaxEventBrokers");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }

        int ParseSubscribeXml(const std::string &xmlObject, std::string *url)
        {
            if (url == nullptr)
            {
                ONVIF_CLIENT_PARSE_PRINT << "pullInfo is null" << std::endl;
                return PARSEXML_PARM_ERROR;
            }

            try
            {
                boost::property_tree::ptree pt;
                std::istringstream xmlStream;
                xmlStream.str(xmlObject);
                boost::property_tree::read_xml(xmlStream, pt);

                *url = GetNodeStringValue(pt, "env:Envelope.env:Body.wsnt:SubscribeResponse.wsnt:SubscriptionReference.wsa:Address");
            }
            catch (boost::property_tree::ptree_error err)
            {
                ONVIF_CLIENT_PARSE_PRINT << err.what() << std::endl;
                return PARSEXML_EXCEPTION_ERROR;
            }

            return PARSEXML_SUCCESS;
        }
    }
}
