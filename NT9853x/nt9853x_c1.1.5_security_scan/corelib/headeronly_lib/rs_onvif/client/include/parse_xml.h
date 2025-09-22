#ifndef PARSE_XML_H
#define PARSE_XML_H

#include <boost/algorithm/string.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>

#include "util.h"

constexpr int PARSEXML_SUCCESS = 0;
constexpr int PARSEXML_ERROR = -1;
constexpr int PARSEXML_EXCEPTION_ERROR = -2;
constexpr int PARSEXML_PARM_ERROR = -3;

namespace onvif
{
    namespace client
    {
        /*
            device
        */
        int ParseDiscoveryXml(std::vector<std::string> xmls, std::vector<ProbeItem_s> *probeItems);
        int ParseGetServicesXml(const std::string &xmlObject, ServicesInfo_s *servicesInfo);
        int ParseGetServicesXml(const std::string &xmlObject, Capabilities_s *capabilities);
        int ParseGetCapabilitiesXml(const std::string &xmlObject, Capabilities_s *capabilities);
        int ParseGetDeviceServiceCapabilitiesXml(const std::string &xmlObject, DeviceServiceCapabilities_s *sercap);
        int ParseGetDeviceIOServiceCapabilitiesXml(const std::string &xmlObject, DeviceIOCapabilities_s *sercap);
        int ParseGetDeviceInformationXml(const std::string &xmlObject, DeviceInformation_s *deviceInformation);
        int ParseGetNetworkInterfacesXml(const std::string &xmlObject, std::vector<NetworkInterface_s> *networkInterfaces);
        int ParseGetSystemDateAndTimeXml(const std::string &xmlObject, SystemDateTime_s *systemDateTime);
        int ParseGetNetworkProtocolsXml(const std::string &xmlObject, std::vector<NetworkProtocol_s> *networkProtocols);
        int ParseGetUsersXml(const std::string &xmlObject, std::vector<UserInfo_s> *userInfos);
        int ParseGetDnsXml(const std::string &xmlObject, DnsInformation_s *dnsInformation);
        int ParseGetDigitalInputsXml(const std::string &xmlObject, std::vector<DigitalInputs_s> *digitalInputs);
        int ParseGetRelayOutputsXml(const std::string &xmlObject, std::vector<RelayOutput_s> *relayOutputs);
        int ParseGetNetworkDefaultGatewayXml(const std::string &xmlObject, NetworkDefaultGateway_s *networkDefaultGateway);
        int ParseStartFirmwareUpgradeXml(const std::string &xmlObject, std::string *uri);
        int ParseSetNetworkInterfacesXml(const std::string &xmlObject, bool &reboot);

        /*
            media
        */
        int ParseGetMediaProfilesXml(const std::string &xmlObject, std::vector<Profile_s> *profile);
        int ParseGetMediaServiceCapabilitiesXml(const std::string &xmlObject, MediaCapabilities_s *mediaCapabilities);
        int ParseGetVideoSourcesXml(const std::string &xmlObject, std::vector<VideoSource_s> *videoSources);
        int ParseGetMediaStreamUriXml(const std::string &xmlObject, std::string *url);

        int ParseGetMediaVideoEncoderConfigurationXml(const std::string &xmlObject, VideoEncConf_s *vEncConf);
        int ParseGetMediaVideoEncoderConfigurationsXml(const std::string &xmlObject, std::vector<VideoEncConf_s> *videoEncoderConfigurations);

        int ParseGetMediaAudioEncoderConfigurationXml(const std::string &xmlObject, AudioEncConf_s *aEncConf);
        int ParseGetMediaAudioEncoderConfigurationsXml(const std::string &xmlObject, std::vector<AudioEncConf_s> *audioEncoderConfigurations);

        int ParseGetMediaVideoEncOptnsXml(const std::string &xmlObject, VideoEncOpts_s *videoEncOpts);
        int ParseGetMediaAudioEncoderConfigurationOptionsXml(const std::string &xmlObject, std::vector<AudioEncoderConfigurationOption_s> *audioEncoderConfigurationOptions);
        int ParseGetVideoSourceConfigurationOptionsXml(const std::string &xmlObject, VideoSourceConfigurationOptions_s *videoSourceConfigurationOptions);
        int ParseGetMediaVideoSourceConfigurationsXml(const std::string &xmlObject, std::vector<VideoSourceConfiguration_s> *videoSourceConfigurations);

        int ParseGetOSDsXml(const std::string &xmlObject, std::vector<OsdConfiguration_s> *osdConfigurations);
        int ParseGetOSDOptionsXml(const std::string &xmlObject, OsdConfigurationOptions_s *osdConfigurationOptions);
        int ParseGetMediaSnapshotUriXml(const std::string &xmlObject, std::string *uri);

        /*
            media2 module
        */
        int ParseGetMedia2VideoEncoderConfigurationOptionsXml(const std::string &xmlObject, std::vector<VideoEnc2CfgOpts_s> *videoEncoder2ConfigurationOptions);
        int ParseGetMedia2AudioEncoderConfigurationOptionsXml(const std::string &xmlObject, std::vector<AudioEncoder2ConfigurationOption_s> *audioEnc2ConfOps);

        int ParseGetMedia2VideoEncConfsXml(const std::string &xmlObject, std::vector<VideoEnc2Conf_s> *vEncVec);
        int ParseGetMedia2AudioEncoderConfigurationsXml(const std::string &xmlObject, std::vector<AudioEncoder2Configuration_s> *audioEncoder2Configurations);
        int ParseCreateMaskXml(const std::string &xmlObject, std::string *maskToken);
        int ParseGetMasksXml(const std::string &xmlObject, std::vector<Mask_s> *mask);
        int ParseGetMaskOptionsXml(const std::string &xmlObject, MaskOptions_s *maskOptions);
        int ParseGetMedia2StreamUriXml(const std::string &xmlObject, std::string *uri);
        int ParseGetMedia2SnapshotUriXml(const std::string &xmlObject, std::string *uri);
        int ParseGetMedia2ProfilesXml(const std::string &xmlObject, std::vector<Profile_s> *profiles);

        int ParseGetMedia2ServiceCapabilitiesXml(const std::string &xmlObject, Media2Capabilities_s *media2Capabilities);

        /*
            ptz module
        */
        int ParseGetNodesXml(const std::string &xmlObject, std::vector<PTZNode_s> *ptzNodes);
        int ParseGetPresetsXml(const std::string &xmlObject, std::vector<PtzPreset_s> *ptzPresets);
        int ParseSetPresetXml(const std::string &xmlObject, std::string *presetToken);
        int ParseCreatePresetTourXml(const std::string &xmlObject, std::string *presetTourToken);
        int ParseGetPtzConfigurationsXml(const std::string &xmlObject, std::vector<PtzConfiguration_s> *ptzConfigurations);
        int ParseGetPtzConfigurationXml(const std::string &xmlObject, PtzConfiguration_s *ptzConfiguration);
        int ParseGetPresetToursXml(const std::string &xmlObject, std::vector<PresetTour_s> *presetTours);
        int ParseSendAuxiliaryCommandXml(const std::string &xmlObject, std::string *auxiliaryData);

        /*
            Imaging module
        */
        int ParseGetImagingSettingsXml(const std::string &xmlObject, ImagingSettings20_s *imagingSettings20);
        int ParseGetMoveOptionsXml(const std::string &xmlObject, MoveOptions20_s *moveOptions20);
        int ParseGetOptionsXml(const std::string &xmlObject, ImagingOptions20_s *imagingOptions20);

        /*
            analytics module
        */
        int ParseGetRulesXml(const std::string &xmlObject, std::vector<Config_s> *rules);
        int ParseGetAnalyticsModulesXml(const std::string &xmlObject, std::vector<Config_s> *analyticsModules);
        int GetSupportedRules(const std::string &xmlObject, SupportedRules_s *supportedRules);

        /*
            event module
        */
        int ParseGetEventPropertiesXml(const std::string &xmlObject, GetEventPropertiesResponse_s *eventProperties);
        int ParseCreatePullPointSubscriptionXml(const std::string &xmlObject, PullPointSubscriptionInfo_s *pullInfo);
        int ParsePullMessagesXml(const std::string &xmlObject, PullMessagesResponse_s *messages);
        int ParseGetEventServiceCapabilitiesXml(const std::string &xmlObject, EventCapabilities_s *eventCapabilities);
        int ParseSubscribeXml(const std::string &xmlObject, std::string *url);
        int ParseNotifyXml(const std::string &xmlObject, PullMessagesResponse_s *messages);
    }
}
#endif // PARSE_XML_H