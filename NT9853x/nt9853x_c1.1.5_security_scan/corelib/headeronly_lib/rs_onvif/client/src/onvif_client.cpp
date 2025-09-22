#include "onvif_client.h"
#include "udp_multicast.h"
#include "generate_xml.h"
#include "parse_xml.h"
// #include "event_server.h"
#include "network.h"
#include "http_session.h"

#define ONVIF_CLIENT_PRINT (std::cerr << "[2024.11.18][onvif_client][" << __FUNCTION__ << "][" << __LINE__ << "] ")

namespace onvif
{
    namespace client
    {
        static void ParseUri(const std::string &uri, std::string &path, uint16_t &port, bool &https)
        {
            std::string portStr;
            std::string prefixStr = "://";
            https = false;

            std::size_t httpPos = uri.find(prefixStr);
            if (httpPos == std::string::npos)
            {
                ONVIF_CLIENT_PRINT << "no find http, uri : " << uri << std::endl;
                httpPos = 0;
            }
            else
            {
                if (uri.find("http://") == std::string::npos)
                {
                    https = true;
                }
                httpPos += prefixStr.size();
            }

            if (https)
            {
                portStr = "443";
            }
            else
            {
                portStr = "80";
            }

            std::size_t pathPos = uri.find("/", httpPos);
            if (pathPos == std::string::npos)
            {
                pathPos = uri.size();
            }

            path = uri.substr(pathPos);
            if (pathPos <= httpPos)
            {
                return;
            }
            std::string temp = uri.substr(httpPos, pathPos - httpPos);
            std::size_t portPos = temp.find("]");
            if (portPos == std::string::npos)
            {
                portPos = 0;
            }

            portPos = temp.find(":", portPos);
            if (portPos == std::string::npos)
            {
                portPos = temp.size();
            }
            else
            {
                portStr = temp.substr(portPos + 1);
            }

            port = std::atoi(portStr.c_str());
        }

        static void StartHttp(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &body, const std::string &path, bool getInfo = true)
        {
            HttpClientParm_s httpParm;

            httpParm.ip = dev.ip;
            httpParm.port = dev.port;
            httpParm.path = path;
            httpParm.https = dev.https;

            httpParm.getInfo = getInfo;
            httpParm.body = body;
            httpParm.user = dev.user;
            httpParm.passwd = dev.passwd;
            httpParm.timeout = dev.timeout;
            httpParm.callback = onvifParm.callback;
            httpParm.parm = onvifParm.parm;
            httpParm.arg = onvifParm.arg;
            httpParm.filePath = onvifParm.filePath;
            // std::cout << "body : " << httpParm.body << std::endl;

            // Launch the asynchronous operation
            std::shared_ptr<HttpClient>
                session = std::make_shared<HttpClient>(httpParm);

            session->Start();
        }

        static void StartHttp(const std::string &uri, const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &body, bool getInfo = false, std::string method = std::string())
        {
            HttpClientParm_s httpParm;
            ParseUri(uri, httpParm.path, httpParm.port, httpParm.https);
            httpParm.ip = dev.ip;

            httpParm.getInfo = getInfo;
            httpParm.body = body;
            httpParm.user = dev.user;
            httpParm.passwd = dev.passwd;
            if (onvifParm.timeout > 0)
                httpParm.timeout = onvifParm.timeout;
            else
                httpParm.timeout = dev.timeout;
            httpParm.callback = onvifParm.callback;
            httpParm.parm = onvifParm.parm;
            httpParm.arg = onvifParm.arg;
            httpParm.filePath = onvifParm.filePath;
            httpParm.method = method;

            // std::cout << "body : " << httpParm.body << std::endl;
            // Launch the asynchronous operation
            std::shared_ptr<HttpClient>
                session = std::make_shared<HttpClient>(httpParm);

            session->Start();
        }

        int Discovery(const UdpMulticastInfo_s &udpInfo)
        {
            UdpMulticastParm_s parm;
            parm.timeout = udpInfo.timeout;
            parm.listenIp = udpInfo.listenIp;
            parm.multicastIp = udpInfo.multicastIp;
            parm.port = udpInfo.port;
            parm.callback = udpInfo.callback;
            parm.body = GenerateDiscoveryXml();
            std::shared_ptr<onvif::client::UdpMulticast> mult = std::make_shared<onvif::client::UdpMulticast>(parm);

            return mult->Start();
        }

        int GetServices(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool includeCapability, std::string path)
        {
            if (dev.ip.empty())
            {
                ONVIF_CLIENT_PRINT << "ip is null " << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetServicesXml(includeCapability);
            StartHttp(dev, onvifParm, body, path);
            return ONVIF_SUCCESS;
        }

        int GetCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm, std::string path)
        {
            if (dev.ip.empty())
            {
                ONVIF_CLIENT_PRINT << "ip is null " << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "GetCapabilities");
            StartHttp(dev, onvifParm, body, path);
            return ONVIF_SUCCESS;
        }

        int SystemReboot(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "SystemReboot");
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path);

            return ONVIF_SUCCESS;
        }

        int GetDeviceInformation(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "GetDeviceInformation");
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path);

            return ONVIF_SUCCESS;
        }

        int GetDeviceServiceCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "GetServiceCapabilities");
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path);

            return ONVIF_SUCCESS;
        }

        int GetNetworkInterfaces(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "GetNetworkInterfaces");
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path);

            return ONVIF_SUCCESS;
        }

        int SetNetworkInterfaces(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const NetworkInterfacesReq_s &networkInterfacesReq)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (networkInterfacesReq.interfaceToken.empty())
            {
                ONVIF_CLIENT_PRINT << "networkInterfacesReq parm error! " << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetNetworkInterfacesXml(dev, networkInterfacesReq);
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path);

            return ONVIF_SUCCESS;
        }

        int GetSystemDateAndTime(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            std::string path;
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                path = "/onvif/device_service";
            }
            else
            {
                path = dev.capabilities.device->path;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "GetSystemDateAndTime");
            StartHttp(dev, onvifParm, body, path);

            return ONVIF_SUCCESS;
        }

        int GetNetworkProtocols(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            std::string path;
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                path = "/onvif/device_service";
            }
            else
            {
                path = dev.capabilities.device->path;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "GetNetworkProtocols");
            // std::cout << "body : " << body << std::endl;
            StartHttp(dev, onvifParm, body, path);

            return ONVIF_SUCCESS;
        }

        int SetNetworkProtocols(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<NetworkProtocol_s> &networkProtocols)
        {
            std::string path;
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                path = "/onvif/device_service";
            }
            else
            {
                path = dev.capabilities.device->path;
            }

            if (networkProtocols.size() < 1)
            {
                ONVIF_CLIENT_PRINT << "network protocol parm error!" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetNetworkProtocolsXml(dev, networkProtocols);
            StartHttp(dev, onvifParm, body, path, false);

            return ONVIF_SUCCESS;
        }

        int CreateUsers(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<UserInfo_s> &userInfos)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (userInfos.size() < 1)
            {
                ONVIF_CLIENT_PRINT << "userInfos is null!" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateOperateUsersXml(dev, userInfos, "CreateUsers");
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path, false);

            return ONVIF_SUCCESS;
        }

        int GetUsers(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "GetUsers");
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path);

            return ONVIF_SUCCESS;
        }

        int SetUser(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<UserInfo_s> &userInfos)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (userInfos.size() < 1)
            {
                ONVIF_CLIENT_PRINT << "userInfos is null!" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateOperateUsersXml(dev, userInfos, "SetUser");
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path, false);

            return ONVIF_SUCCESS;
        }

        int DeleteUsers(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<std::string> &users)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (users.size() < 1)
            {
                ONVIF_CLIENT_PRINT << "users is null!" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeleteUsersXml(dev, users);
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path, false);

            return ONVIF_SUCCESS;
        }

        int GetNetworkDefaultGateway(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "GetNetworkDefaultGateway");
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path);

            return ONVIF_SUCCESS;
        }

        int SetNetworkDefaultGateway(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const NetworkDefaultGateway_s &networkDefaultGateway)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetNetworkDefaultGatewayXml(dev, networkDefaultGateway);
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path, false);

            return ONVIF_SUCCESS;
        }

        int GetDNS(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "GetDNS");
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path);

            return ONVIF_SUCCESS;
        }

        int SetDNS(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const DnsInformation_s &dnsInformation)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetDnsXml(dev, dnsInformation);
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path, false);

            return ONVIF_SUCCESS;
        }

        int SetSystemDateAndTime(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const SystemDateTime_s &systemDateTime)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetSystemDateAndTimeXml(dev, systemDateTime);
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path, false);

            return ONVIF_SUCCESS;
        }

        int SetSystemFactoryDefault(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const enum FactoryDefaultType_e &factoryDefault)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetSystemFactoryDefaultXml(dev, factoryDefault);
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path, false);

            return ONVIF_SUCCESS;
        }

        int StartFirmwareUpgrade(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.device == nullptr || dev.capabilities.device->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "device addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceGeneralXml(dev, "StartFirmwareUpgrade");
            StartHttp(dev, onvifParm, body, dev.capabilities.device->path);

            return ONVIF_SUCCESS;
        }

        int ProcessStartFirmwareUpgradeHttpMsg(const DevInfo_s &dev, OnvifParm_s &onvifParm, const std::string &url)
        {
            if (url.empty())
            {
                ONVIF_CLIENT_PRINT << " url is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            ONVIF_ProcessStartFirmwareUpgradeHttpMsg(dev, onvifParm.filePath, url);
            return ONVIF_SUCCESS;
        }

        int GetDeviceIOServiceCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.deviceIO == nullptr || dev.capabilities.deviceIO->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "deviceIO addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceIoGeneralXml(dev, "GetServiceCapabilities");
            StartHttp(dev, onvifParm, body, dev.capabilities.deviceIO->path);

            return ONVIF_SUCCESS;
        }

        int GetDigitalInputs(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.deviceIO == nullptr || dev.capabilities.deviceIO->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "deviceIO addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceIoGeneralXml(dev, "GetDigitalInputs");
            StartHttp(dev, onvifParm, body, dev.capabilities.deviceIO->path);

            return ONVIF_SUCCESS;
        }

        int SetDigitalInputConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<DigitalInputs_s> &conf)
        {
            if (dev.capabilities.deviceIO == nullptr || dev.capabilities.deviceIO->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "deviceIO addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetDigitalInputConfigurationsXml(dev, conf);
            StartHttp(dev, onvifParm, body, dev.capabilities.deviceIO->path, false);
            return ONVIF_SUCCESS;
        }

        int GetRelayOutputs(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.deviceIO == nullptr || dev.capabilities.deviceIO->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "deviceIO addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeviceIoGeneralXml(dev, "GetRelayOutputs");
            StartHttp(dev, onvifParm, body, dev.capabilities.deviceIO->path);

            return ONVIF_SUCCESS;
        }

        int SetRelayOutputState(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const SetRelayOutputState_s &relayOutputState)
        {
            if (dev.capabilities.deviceIO == nullptr || dev.capabilities.deviceIO->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "deviceIO addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetRelayOutputStateXml(dev, relayOutputState);
            StartHttp(dev, onvifParm, body, dev.capabilities.deviceIO->path, false);

            return ONVIF_SUCCESS;
        }

        int SetRelayOutputSettings(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const RelayOutput_s &relayOutput)
        {
            if (dev.capabilities.deviceIO == nullptr || dev.capabilities.deviceIO->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "deviceIO addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (relayOutput.relayOutputToken.empty())
            {
                ONVIF_CLIENT_PRINT << "relayOutputToken is null!" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetRelayOutputSettingsXml(dev, relayOutput);
            StartHttp(dev, onvifParm, body, dev.capabilities.deviceIO->path, false);

            return ONVIF_SUCCESS;
        }

        int GetMediaProfiles(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateMediaGeneralXml(dev, "GetProfiles");
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetMediaServiceCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateMediaGeneralXml(dev, "GetServiceCapabilities");
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetVideoSources(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateMediaGeneralXml(dev, "GetVideoSources");
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetMediaStreamUri(const DevInfo_s &dev, GetStreamUri_s getStreamUri, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            getStreamUri.token = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateGetMediaStreamUriXml(dev, getStreamUri);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetMediaVideoEncoderConfiguration(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vEncConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "The channel have not video configuration, profile token :" << dev.profiles[onvifParm.profileIndex].token << std::endl;
                return ONVIF_PARM_ERROR;
            }

            // ONVIF_CLIENT_PRINT << "video token : " << dev.profiles[onvifParm.profileIndex].vEncConf->token << std::endl;
            std::string body = GenerateGetMediaVideoEncConfXml(dev, dev.profiles[onvifParm.profileIndex].vEncConf->token);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetMediaVideoEncoderConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetMediaVideoEncConfsXml(dev);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int SetMediaVideoEncConf(const DevInfo_s &dev, const OnvifParm_s &onvifParm, VideoEncConf_s vEncConf)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            unsigned int index = onvifParm.profileIndex;
            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "no find profile, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[index].vEncConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "vEncConf is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            vEncConf.token = dev.profiles[index].vEncConf->token;

            std::string body = GenerateSetMediaVideoEncConfXml(dev, vEncConf);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path, false);

            return ONVIF_SUCCESS;
        }

        int GetMediaAudioEncConf(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            unsigned int index = onvifParm.profileIndex;
            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "no find profile, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[index].vEncConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "vEncConf is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[index].vEncConf->token;

            std::string body = GenerateGetMediaAudioEncConfXml(dev, token);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetMediaAudioEncoderConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateMediaGeneralXml(dev, "GetAudioEncoderConfigurations");
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int SetMediaAudioEncoderConfiguration(const DevInfo_s &dev, const OnvifParm_s &onvifParm, AudioEncConf_s aEncConf)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            unsigned int index = onvifParm.profileIndex;
            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "no find profile, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[index].aEncConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "aEncConf is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            aEncConf.token = dev.profiles[index].aEncConf->token;

            std::string body = GenerateSetMediaAudioEncConfXml(dev, aEncConf);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path, false);

            return ONVIF_SUCCESS;
        }

        int GetMediaVideoEncOpts(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            unsigned int index = onvifParm.profileIndex;
            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "no find profile, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            EncoderConfigurations_s tokenInfo;
            tokenInfo.profileToken = dev.profiles[index].token;
            if (dev.profiles[index].vEncConf != nullptr)
            {
                tokenInfo.confToken = dev.profiles[index].vEncConf->token;
            }

            std::string body = GenerateGetMediaVideoEncConfOptsXml(dev, tokenInfo);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetMediaAudioEncConfOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            unsigned int index = onvifParm.profileIndex;
            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "no find profile, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            EncoderConfigurations_s tokenInfo;
            tokenInfo.profileToken = dev.profiles[index].token;
            if (dev.profiles[index].aEncConf != nullptr)
            {
                tokenInfo.confToken = dev.profiles[index].aEncConf->token;
            }

            std::string body = GenerateGetMediaAudioEncConfOptionsXml(dev, tokenInfo);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetVideoSourceConfigurationOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            unsigned int index = onvifParm.profileIndex;
            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "no find profile, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            EncoderConfigurations_s tokenInfo;
            tokenInfo.profileToken = dev.profiles[index].token;
            if (dev.profiles[index].vSrcConf != nullptr)
            {
                tokenInfo.confToken = dev.profiles[index].vSrcConf->token;
            }

            std::string body = GenerateGetVideoSourceConfOptsXml(dev, tokenInfo);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetMediaVideoSourceConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateMediaGeneralXml(dev, "GetVideoSourceConfigurations");
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int SetMediaVideoSourceConfiguration(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const VideoSourceConf_s &vSrcConf)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetMediaVideoSourceConfigurationXml(dev, vSrcConf);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path, false);

            return ONVIF_SUCCESS;
        }

        int CreateOSD(const DevInfo_s &dev, const OnvifParm_s &onvifParm, OsdConfiguration_s osdConf)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            unsigned int index = onvifParm.profileIndex;
            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "no find profile, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[index].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "no find video source token, index : " << index << std::endl;
                return ONVIF_PARM_ERROR;
            }

            osdConf.vSourceConfToken = dev.profiles[index].vSrcConf->token;

            std::string body = GenerateCreateOSDXml(dev, osdConf, "CreateOSD");
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetOSD(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &osdToken)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (osdToken.empty())
            {
                ONVIF_CLIENT_PRINT << "osdToken is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetOSDXml(dev, osdToken);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetOSDs(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool tokenFlag)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string videoSourceToken;
            if (tokenFlag && onvifParm.profileIndex < dev.profiles.size())
            {
                if (dev.profiles[onvifParm.profileIndex].vSrcConf != nullptr)
                {
                    videoSourceToken = dev.profiles[onvifParm.profileIndex].vSrcConf->token;
                }
            }

            // ONVIF_CLIENT_PRINT << "osd videoSourceToken : " << videoSourceToken << std::endl;

            std::string body = GenerateGetOSDsXml(dev, videoSourceToken);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int SetOSD(const DevInfo_s &dev, const OnvifParm_s &onvifParm, OsdConfiguration_s osdConf)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            unsigned int index = onvifParm.profileIndex;
            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "no find profile, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[index].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "no find video source token, index : " << index << std::endl;
                return ONVIF_PARM_ERROR;
            }

            osdConf.vSourceConfToken = dev.profiles[index].vSrcConf->token;

            std::string body = GenerateCreateOSDXml(dev, osdConf, "SetOSD");
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int DeleteOSD(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &token)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (token.empty())
            {
                ONVIF_CLIENT_PRINT << "token is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeleteOSDXml(dev, token);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetOSDOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token;
            if (dev.profiles[onvifParm.profileIndex].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "profile index error, token is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            token = dev.profiles[onvifParm.profileIndex].vSrcConf->token;
            if (token.empty())
            {
                ONVIF_CLIENT_PRINT << "videoSource token is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetOSDOptionsXml(dev, token);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int GetMediaSnapshotUri(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetMediaSnapshotUriXml(dev, dev.profiles[onvifParm.profileIndex].token);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path);

            return ONVIF_SUCCESS;
        }

        int SetMediaSynchronizationPoint(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media == nullptr || dev.capabilities.media->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetMediaSynchronizationPointXml(dev, dev.profiles[onvifParm.profileIndex].token);
            StartHttp(dev, onvifParm, body, dev.capabilities.media->path, false);

            return ONVIF_SUCCESS;
        }

        int GetMedia2VideoEncConfs(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool indexFlag)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            EncoderConfigurations_s tokenInfo;
            if (indexFlag)
            {
                if (onvifParm.profileIndex >= dev.profiles.size())
                {
                    ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                    return ONVIF_PARM_ERROR;
                }

                tokenInfo.profileToken = dev.profiles[onvifParm.profileIndex].token;
                if (dev.profiles[onvifParm.profileIndex].vEncConf != nullptr)
                {
                    tokenInfo.confToken = dev.profiles[onvifParm.profileIndex].vEncConf->token;
                }
            }

            std::string body = GenerateGetMedia2VideoEncConfsXml(dev, tokenInfo);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int SetMedia2VideoEncConf(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const VideoEnc2Conf_s &vEncConf)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (vEncConf.token.empty())
            {
                ONVIF_CLIENT_PRINT << "Invaild parameter!" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetMedia2VideoEncConfXml(dev, vEncConf);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path, false);

            return ONVIF_SUCCESS;
        }

        int GetMedia2VideoEncConfOpts(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            EncoderConfigurations_s tokenInfo;
            tokenInfo.profileToken = dev.profiles[onvifParm.profileIndex].token;
            if (dev.profiles[onvifParm.profileIndex].vEncConf != nullptr)
            {
                tokenInfo.confToken = dev.profiles[onvifParm.profileIndex].vEncConf->token;
            }

            std::string body = GenerateGetMedia2VideoEncConfOptsXml(dev, tokenInfo);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int GetMedia2AudioEncConfOpts(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            EncoderConfigurations_s tokenInfo;
            tokenInfo.profileToken = dev.profiles[onvifParm.profileIndex].token;
            if (dev.profiles[onvifParm.profileIndex].aEncConf != nullptr)
            {
                tokenInfo.confToken = dev.profiles[onvifParm.profileIndex].aEncConf->token;
            }

            std::string body = GenerateGetMedia2AudioEncConfOptionsXml(dev, tokenInfo);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int GetMedia2AudioEncConfs(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool indexFlag)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            EncoderConfigurations_s tokenInfo;
            if (indexFlag)
            {
                if (onvifParm.profileIndex >= dev.profiles.size())
                {
                    ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                    return ONVIF_PARM_ERROR;
                }

                tokenInfo.profileToken = dev.profiles[onvifParm.profileIndex].token;
                if (dev.profiles[onvifParm.profileIndex].aEncConf != nullptr)
                {
                    tokenInfo.confToken = dev.profiles[onvifParm.profileIndex].aEncConf->token;
                }
            }

            std::string body = GenerateGetMedia2AudioEncConfsXml(dev, tokenInfo);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int GetMedia2VideoSourceConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool indexFlag)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            EncoderConfigurations_s tokenInfo;
            if (indexFlag)
            {
                if (onvifParm.profileIndex >= dev.profiles.size())
                {
                    ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                    return ONVIF_PARM_ERROR;
                }

                tokenInfo.profileToken = dev.profiles[onvifParm.profileIndex].token;
                if (dev.profiles[onvifParm.profileIndex].vSrcConf != nullptr)
                {
                    tokenInfo.confToken = dev.profiles[onvifParm.profileIndex].vSrcConf->token;
                }
            }

            std::string body = GenerateGetMedia2VideoSourceConfsXml(dev, tokenInfo);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int SetMedia2AudioEncConf(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const AudioEncoder2Configuration_s &aEncConf)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetMedia2AudioEncConfXml(dev, aEncConf);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int CreateMask(const DevInfo_s &dev, const OnvifParm_s &onvifParm, Mask_s mask)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (mask.token.empty())
            {
                ONVIF_CLIENT_PRINT << "token is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            unsigned int index = onvifParm.profileIndex;
            if (index >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << index << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[index].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "video source token is null " << std::endl;
                return ONVIF_PARM_ERROR;
            }

            mask.confToken = dev.profiles[index].vSrcConf->token;

            std::string body = GenerateCreateMaskXml(dev, mask, "CreateMask");
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int GetMasks(const DevInfo_s &dev, const OnvifParm_s &onvifParm, std::string maskToken)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string vSourceToken;
            if (onvifParm.profileIndex < dev.profiles.size())
            {
                if (dev.profiles[onvifParm.profileIndex].vSrcConf != nullptr)
                {
                    vSourceToken = dev.profiles[onvifParm.profileIndex].vSrcConf->token;
                }
            }

            std::string body = GenerateGetMasksXml(dev, vSourceToken, maskToken);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int SetMask(const DevInfo_s &dev, const OnvifParm_s &onvifParm, Mask_s &mask)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (mask.token.empty())
            {
                ONVIF_CLIENT_PRINT << "token is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            unsigned int index = onvifParm.profileIndex;
            if (index >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << index << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[index].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "video source token is null " << std::endl;
                return ONVIF_PARM_ERROR;
            }

            mask.confToken = dev.profiles[index].vSrcConf->token;

            std::string body = GenerateCreateMaskXml(dev, mask, "SetMask");
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int DeleteMask(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &maskToken)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (maskToken.empty())
            {
                ONVIF_CLIENT_PRINT << "maskToken is null " << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateDeleteMaskXml(dev, maskToken);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path, false);

            return ONVIF_SUCCESS;
        }

        int GetMaskOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token;
            if (dev.profiles[onvifParm.profileIndex].vSrcConf != nullptr)
            {
                token = dev.profiles[onvifParm.profileIndex].vSrcConf->token;
            }

            std::string body = GenerateGetMaskOptionsXml(dev, token);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int GetMedia2StreamUri(const DevInfo_s &dev, const OnvifParm_s &onvifParm, std::string protocol)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetMedia2StreamUriXml(dev, protocol, dev.profiles[onvifParm.profileIndex].token);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int GetMedia2SnapshotUri(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetMedia2SnapshotUriXml(dev, dev.profiles[onvifParm.profileIndex].token);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int GetSnapshot(DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &uri)
        {
            if (uri.empty())
            {
                ONVIF_CLIENT_PRINT << " snapshoturi is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            StartHttp(uri, dev, onvifParm, std::string(), false, "GET");

            return ONVIF_SUCCESS;
        }

        int GetMedia2Profiles(const DevInfo_s &dev, const OnvifParm_s &onvifParm, std::string token, std::string type)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetMedia2ProfilesXml(dev, token, type);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int SetMedia2SynchronizationPoint(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetMedia2SynchronizationPointXml(dev, dev.profiles[onvifParm.profileIndex].token);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path, false);

            return ONVIF_SUCCESS;
        }

        int GetMedia2ServiceCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.media2 == nullptr || dev.capabilities.media2->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "media2 addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetMedia2ServiceCapabilitiesXml(dev);
            StartHttp(dev, onvifParm, body, dev.capabilities.media2->path);

            return ONVIF_SUCCESS;
        }

        int GetPresets(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetPresetsXml(dev, dev.profiles[onvifParm.profileIndex].token);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path);

            return ONVIF_SUCCESS;
        }

        int SetPreset(const DevInfo_s &dev, const OnvifParm_s &onvifParm, SetPreset_s preset)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            preset.profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateSetPresetXml(dev, preset);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path);

            return ONVIF_SUCCESS;
        }

        int RemovePreset(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &presetToken)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (presetToken.empty())
            {
                ONVIF_CLIENT_PRINT << "presetToken is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateRemovePresetXml(dev, profileToken, presetToken);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int GotoPreset(const DevInfo_s &dev, const OnvifParm_s &onvifParm, GotoPreset_s preset)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (preset.presetToken.empty())
            {
                ONVIF_CLIENT_PRINT << "presetToken is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            preset.profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateGotoPresetXml(dev, preset);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int StopPtz(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool pantilt = true, bool zoom)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateStopPtzXml(dev, profileToken, pantilt, zoom);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int GetNode(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &nodeToken)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (nodeToken.empty())
            {
                ONVIF_CLIENT_PRINT << "nodeToken is null! " << std::endl;
                return ONVIF_PARM_ERROR;
            }
            // std::cout << " nodeToken : " << nodeToken << std::endl;

            std::string body = GenerateGetNodeXml(dev, nodeToken);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path);

            return ONVIF_SUCCESS;
        }

        int GetNodes(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetNodesXml(dev);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path);

            return ONVIF_SUCCESS;
        }

        int GetCompatibleConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetCompatibleConfigurationsXml(dev, dev.profiles[onvifParm.profileIndex].token);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int GotoHomePosition(const DevInfo_s &dev, const OnvifParm_s &onvifParm, GotoHomePosition_s homePosition)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            homePosition.profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateGotoHomePositionXml(dev, homePosition);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int SetHomePosition(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateSetHomePositionXml(dev, profileToken);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int GetPtzConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetPtzConfigurationsXml(dev);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path);

            return ONVIF_SUCCESS;
        }

        int GetPtzConfiguration(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &ptzConfToken)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (ptzConfToken.empty())
            {
                ONVIF_CLIENT_PRINT << "ptzConfToken is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateGetPtzConfigurationXml(dev, ptzConfToken);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path);

            return ONVIF_SUCCESS;
        }

        int SetPtzConfiguration(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const PtzConfiguration_s &ptzConfiguration)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateSetPtzConfigurationXml(dev, ptzConfiguration);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int GetPresetTours(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateGetPresetToursXml(dev, profileToken);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path);

            return ONVIF_SUCCESS;
        }

        int CreatePresetTour(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateCreatePresetTourXml(dev, profileToken);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path);

            return ONVIF_SUCCESS;
        }

        int RemovePresetTour(const DevInfo_s &dev, const OnvifParm_s &onvifParm, RemovePresetTour_s presetTour)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            presetTour.profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateRemovePresetTourXml(dev, presetTour);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int SendAuxiliaryCommand(const DevInfo_s &dev, const OnvifParm_s &onvifParm, SendAuxiliaryCommand_s auxiliaryCommand)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            auxiliaryCommand.profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateSendAuxiliaryCommandXml(dev, auxiliaryCommand);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path);

            return ONVIF_SUCCESS;
        }

        int OperatePresetTour(const DevInfo_s &dev, const OnvifParm_s &onvifParm, OperatePresetTour_s operatePresetTour)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            operatePresetTour.profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateOperatePresetTourXml(dev, operatePresetTour);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int ModifyPresetTour(const DevInfo_s &dev, const OnvifParm_s &onvifParm, ModifyPresetTour_s modifyPresetTour)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            modifyPresetTour.profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateModifyPresetTourXml(dev, modifyPresetTour);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int ContinuousMove(const DevInfo_s &dev, const OnvifParm_s &onvifParm, ContinuousMove_s continuousMove)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            continuousMove.profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateContinuousMoveXml(dev, continuousMove);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int RelativeMove(const DevInfo_s &dev, const OnvifParm_s &onvifParm, RelativeMove_s relativeMove)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            relativeMove.profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateRelativeMoveXml(dev, relativeMove);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int AbsoluteMove(const DevInfo_s &dev, const OnvifParm_s &onvifParm, AbsoluteMove_s absoluteMove)
        {
            if (dev.capabilities.ptz == nullptr || dev.capabilities.ptz->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "ptz addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            absoluteMove.profileToken = dev.profiles[onvifParm.profileIndex].token;

            std::string body = GenerateAbsoluteMoveXml(dev, absoluteMove);
            StartHttp(dev, onvifParm, body, dev.capabilities.ptz->path, false);

            return ONVIF_SUCCESS;
        }

        int GetImagingSettings(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.imaging == nullptr || dev.capabilities.imaging->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "imaging addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "video source is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[onvifParm.profileIndex].vSrcConf->sourceToken;

            std::string body = GenerateImagingGeneralXml(dev, "GetImagingSettings", token);
            StartHttp(dev, onvifParm, body, dev.capabilities.imaging->path);

            return ONVIF_SUCCESS;
        }

        int SetImagingSettings(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const ImagingSettings20_s &imagingSettings20)
        {
            if (dev.capabilities.imaging == nullptr || dev.capabilities.imaging->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "imaging addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "video source is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[onvifParm.profileIndex].vSrcConf->sourceToken;

            std::string body = GenerateSetImagingSettingsXml(dev, token, imagingSettings20);
            StartHttp(dev, onvifParm, body, dev.capabilities.imaging->path);

            return ONVIF_SUCCESS;
        }

        int GetMoveOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.imaging == nullptr || dev.capabilities.imaging->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "imaging addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "video source is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[onvifParm.profileIndex].vSrcConf->sourceToken;

            std::string body = GenerateImagingGeneralXml(dev, "GetMoveOptions", token);
            StartHttp(dev, onvifParm, body, dev.capabilities.imaging->path);

            return ONVIF_SUCCESS;
        }

        int GetOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.imaging == nullptr || dev.capabilities.imaging->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "imaging addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "video source is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[onvifParm.profileIndex].vSrcConf->sourceToken;

            std::string body = GenerateImagingGeneralXml(dev, "GetOptions", token);
            StartHttp(dev, onvifParm, body, dev.capabilities.imaging->path);

            return ONVIF_SUCCESS;
        }

        int StopMoveFocus(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.imaging == nullptr || dev.capabilities.imaging->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "imaging addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "video source is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[onvifParm.profileIndex].vSrcConf->sourceToken;

            std::string body = GenerateImagingGeneralXml(dev, "Stop", token);
            StartHttp(dev, onvifParm, body, dev.capabilities.imaging->path, false);

            return ONVIF_SUCCESS;
        }

        int MoveFocus(const DevInfo_s &dev, const OnvifParm_s &onvifParm, TimgMove_s timgMove)
        {
            if (dev.capabilities.imaging == nullptr || dev.capabilities.imaging->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "imaging addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vSrcConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "video source is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            timgMove.videoSourceToken = dev.profiles[onvifParm.profileIndex].vSrcConf->sourceToken;

            std::string body = GenerateMoveFocusXml(dev, timgMove);
            StartHttp(dev, onvifParm, body, dev.capabilities.imaging->path, false);

            return ONVIF_SUCCESS;
        }

        int GetRules(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.analytics == nullptr || dev.capabilities.analytics->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "analytics addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vAnalConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "vAnalConf is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[onvifParm.profileIndex].vAnalConf->token;

            std::string body = GenerateAnalyticsGeneralXml(dev, "GetRules", token);
            StartHttp(dev, onvifParm, body, dev.capabilities.analytics->path);

            return ONVIF_SUCCESS;
        }

        int GetAnalyticsModules(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.analytics == nullptr || dev.capabilities.analytics->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "analytics addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vAnalConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "vAnalConf is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[onvifParm.profileIndex].vAnalConf->token;

            std::string body = GenerateAnalyticsGeneralXml(dev, "GetAnalyticsModules", token);
            StartHttp(dev, onvifParm, body, dev.capabilities.analytics->path);

            return ONVIF_SUCCESS;
        }

        int GetSupportedRules(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.analytics == nullptr || dev.capabilities.analytics->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "analytics addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vAnalConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "vAnalConf is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[onvifParm.profileIndex].vAnalConf->token;

            std::string body = GenerateAnalyticsGeneralXml(dev, "GetSupportedRules", token);
            StartHttp(dev, onvifParm, body, dev.capabilities.analytics->path);

            return ONVIF_SUCCESS;
        }

        int ModifyRules(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<Config_s> &rules)
        {
            if (dev.capabilities.analytics == nullptr || dev.capabilities.analytics->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "analytics addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vAnalConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "vAnalConf is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[onvifParm.profileIndex].vAnalConf->token;

            std::string body = GenerateModifyRulesXml(dev, token, rules);
            StartHttp(dev, onvifParm, body, dev.capabilities.analytics->path);

            return ONVIF_SUCCESS;
        }

        int ModifyAnalyticsModules(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<Config_s> &analyticsModules)
        {
            if (dev.capabilities.analytics == nullptr || dev.capabilities.analytics->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "analytics addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (onvifParm.profileIndex >= dev.profiles.size())
            {
                ONVIF_CLIENT_PRINT << "profile index error, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (dev.profiles[onvifParm.profileIndex].vAnalConf == nullptr)
            {
                ONVIF_CLIENT_PRINT << "vAnalConf is null, index : " << onvifParm.profileIndex << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string token = dev.profiles[onvifParm.profileIndex].vAnalConf->token;

            std::string body = GenerateModifyAnalyticsModulesXml(dev, token, analyticsModules);
            StartHttp(dev, onvifParm, body, dev.capabilities.analytics->path);

            return ONVIF_SUCCESS;
        }

        int SetEventSynchronizationPoint(DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &url)
        {
            if (url.empty())
            {
                ONVIF_CLIENT_PRINT << "url is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateEventGeneralXml(dev, "SetSynchronizationPoint", url);
            StartHttp(url, dev, onvifParm, body);

            return ONVIF_SUCCESS;
        }

        int GetEventProperties(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.events == nullptr || dev.capabilities.events->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "events addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateEventGeneralXml(dev, "GetEventProperties", dev.capabilities.events->xAddr);
            StartHttp(dev, onvifParm, body, dev.capabilities.events->path);

            return ONVIF_SUCCESS;
        }

        int CreatePullPointSubscription(const DevInfo_s &dev, const OnvifParm_s &onvifParm, int timeout)
        {
            if (dev.capabilities.events == nullptr || dev.capabilities.events->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "events addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string timeoutStr;
            if (timeout > 0)
            {
                timeoutStr = "PT" + std::to_string(timeout) + "S";
            }

            std::string body = GenerateCrtPullPointSubXml(dev, timeoutStr, dev.capabilities.events->xAddr);
            StartHttp(dev, onvifParm, body, dev.capabilities.events->path);

            return ONVIF_SUCCESS;
        }

        int PullMessages(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &url, PullMessages_s &pullMessages)
        {
            if (url.empty())
            {
                ONVIF_CLIENT_PRINT << "events addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (pullMessages.messageLimit <= 0)
            {
                // ONVIF_CLIENT_PRINT << "The messageLimit is less than or equal to 0, messageLimit : " << pullMessages.messageLimit << std::endl;
                pullMessages.messageLimit = 50;
            }

            // ONVIF_CLIENT_PRINT << " pullUrl : " << url << std::endl;
            if (pullMessages.timeout <= 0)
            {
                pullMessages.timeout = 60;
            }

            std::string body = GeneratePullMessagesXml(dev, pullMessages, url);
            StartHttp(url, dev, onvifParm, body, true);

            return ONVIF_SUCCESS;
        }

        int Unsubscribe(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &url)
        {
            if (url.empty())
            {
                ONVIF_CLIENT_PRINT << "url is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateEventGeneralXml(dev, "Unsubscribe", url);

            StartHttp(url, dev, onvifParm, body);
            return ONVIF_SUCCESS;
        }

        int Subscribe(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &url, unsigned int terminationTime)
        {
            if (dev.capabilities.events == nullptr || dev.capabilities.events->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "events addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            if (url.empty())
            {
                ONVIF_CLIENT_PRINT << "url is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string terminationTimeStr = "PT" + std::to_string(terminationTime) + "S";

            std::string body = GenerateSubscribeXml(dev, url, terminationTimeStr);
            StartHttp(dev, onvifParm, body, dev.capabilities.events->path);

            return ONVIF_SUCCESS;
        }

        int Renew(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &url, unsigned int terminationTime)
        {
            if (url.empty())
            {
                ONVIF_CLIENT_PRINT << "url is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string terminationTimeStr = "PT" + std::to_string(terminationTime) + "S";
            std::string body = GenerateRenewXml(dev, terminationTimeStr, url);

            StartHttp(url, dev, onvifParm, body);

            return ONVIF_SUCCESS;
        }

        int GetEventServiceCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm)
        {
            if (dev.capabilities.events == nullptr || dev.capabilities.events->xAddr.empty())
            {
                ONVIF_CLIENT_PRINT << "events addr is null" << std::endl;
                return ONVIF_PARM_ERROR;
            }

            std::string body = GenerateEventGeneralXml(dev, "GetServiceCapabilities", dev.capabilities.events->xAddr);
            StartHttp(dev, onvifParm, body, dev.capabilities.events->path);

            return ONVIF_SUCCESS;
        }

        int RecAlarmMsgThreadBody(GetAlramMsg *AlarmMsgCB, void *pUserptr, unsigned short alarmport, const char *interface)
        {
            EventPush_s threadData;
            threadData.Alarmfun = AlarmMsgCB;
            threadData.puser = pUserptr;

            try
            {
                boost::shared_ptr<EventServer> pServer = boost::make_shared<EventServer>(&threadData, interface, alarmport);
                pServer->start();
            }
            catch (std::exception &e)
            {
                std::cerr << "recvAlarmMsg Exception: " << e.what() << "\n";
                return ONVIF_EXCEPTION_ERROR;
            }

            return ONVIF_SUCCESS;
        }
    }
}
