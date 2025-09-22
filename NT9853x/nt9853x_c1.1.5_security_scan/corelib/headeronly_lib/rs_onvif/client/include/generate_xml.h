#ifndef GENERATE_XML_H
#define GENERATE_XML_H

#include <boost/algorithm/string.hpp>
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>
#include <math.h>
#include "util.h"

namespace onvif
{
    namespace client
    {
        /*
            device module
        */
        std::string GenerateDeviceGeneralXml(const DevInfo_s &dev, std::string interface);
        std::string GenerateDiscoveryXml();
        std::string GenerateGetServicesXml(bool includeCapability);
        std::string GenerateSetNetworkInterfacesXml(const DevInfo_s &dev, const NetworkInterfacesReq_s &networkInterfacesReq);
        std::string GenerateSetNetworkProtocolsXml(const DevInfo_s &dev, const std::vector<NetworkProtocol_s> &networkProtocols);
        std::string GenerateOperateUsersXml(const DevInfo_s &dev, const std::vector<UserInfo_s> &userInfos, std::string interface);
        std::string GenerateDeleteUsersXml(const DevInfo_s &dev, const std::vector<std::string> &deleteUsers);
        std::string GenerateSetNetworkDefaultGatewayXml(const DevInfo_s &dev, const NetworkDefaultGateway_s &networkDefaultGateway);
        std::string GenerateSetDnsXml(const DevInfo_s &dev, const DnsInformation_s &dnsInformation);
        std::string GenerateSetSystemDateAndTimeXml(const DevInfo_s &dev, const SystemDateTime_s &systemDateTime);
        std::string GenerateSetSystemFactoryDefaultXml(const DevInfo_s &dev, enum FactoryDefaultType_e factoryDefault);

        std::string GenerateDeviceIoGeneralXml(const DevInfo_s &dev, std::string interface);
        std::string GenerateSetDigitalInputConfigurationsXml(const DevInfo_s &dev, const std::vector<DigitalInputs_s> &confs);
        std::string GenerateSetRelayOutputStateXml(const DevInfo_s &dev, const SetRelayOutputState_s &setRelayOutputState);
        std::string GenerateSetRelayOutputSettingsXml(const DevInfo_s &dev, const RelayOutput_s &relayOutput);

        /*
            media module
        */
        std::string GenerateMediaGeneralXml(const DevInfo_s &dev, std::string interface);
        std::string GenerateGetMediaStreamUriXml(const DevInfo_s &dev, const GetStreamUri_s &getStreamUriInfo);

        std::string GenerateGetMediaVideoEncConfXml(const DevInfo_s &dev, std::string token);
        std::string GenerateGetMediaVideoEncConfsXml(const DevInfo_s &dev);
        std::string GenerateSetMediaVideoEncConfXml(const DevInfo_s &dev, const VideoEncConf_s &vEncConf);

        std::string GenerateGetMediaAudioEncConfXml(const DevInfo_s &dev, std::string token);
        std::string GenerateSetMediaAudioEncConfXml(const DevInfo_s &dev, AudioEncConf_s aEncConf);

        std::string GenerateGetMediaVideoEncConfOptsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo);
        std::string GenerateGetMediaAudioEncConfOptionsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo);
        std::string GenerateGetVideoSourceConfOptsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo);
        std::string GenerateSetMediaVideoSourceConfigurationXml(const DevInfo_s &dev, VideoSourceConf_s vSrcConf);

        std::string GenerateCreateOSDXml(const DevInfo_s &dev, OsdConfiguration_s osdConf, std::string interface);
        std::string GenerateGetOSDXml(const DevInfo_s &dev, const std::string &osdToken);
        std::string GenerateGetOSDsXml(const DevInfo_s &dev, const std::string &token);
        std::string GenerateDeleteOSDXml(const DevInfo_s &dev, std::string osdToken);
        std::string GenerateGetOSDOptionsXml(const DevInfo_s &dev, std::string token);

        std::string GenerateGetMediaSnapshotUriXml(const DevInfo_s &dev, const std::string &profileToken);
        std::string GenerateSetMediaSynchronizationPointXml(const DevInfo_s &dev, const std::string &profileToken);

        /*
            media2 module
        */
        std::string GenerateGetMedia2VideoEncConfsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo);
        std::string GenerateSetMedia2VideoEncConfXml(const DevInfo_s &dev, VideoEnc2Conf_s vEncConf);

        std::string GenerateGetMedia2AudioEncConfsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo);
        std::string GenerateSetMedia2AudioEncConfXml(const DevInfo_s &dev, AudioEncoder2Configuration_s aEncConf);

        std::string GenerateGetMedia2VideoEncConfOptsXml(const DevInfo_s &dev, const EncoderConfigurations_s &tokenInfo);
        std::string GenerateGetMedia2AudioEncConfOptionsXml(const DevInfo_s &dev, const EncoderConfigurations_s &aEncConfOptions);

        std::string GenerateCreateMaskXml(const DevInfo_s &dev, const Mask_s &mask, std::string interface);
        std::string GenerateGetMasksXml(const DevInfo_s &dev, std::string token, std::string maskToken);
        std::string GenerateDeleteMaskXml(const DevInfo_s &dev, std::string maskToken);
        std::string GenerateGetMaskOptionsXml(const DevInfo_s &dev, std::string token);

        std::string GenerateGetMedia2StreamUriXml(const DevInfo_s &dev, std::string protocol, std::string profileToken);
        std::string GenerateGetMedia2SnapshotUriXml(const DevInfo_s &dev, std::string profileToken);
        std::string GenerateGetMedia2ProfilesXml(const DevInfo_s &dev, std::string token, std::string type);

        std::string GenerateSetMedia2SynchronizationPointXml(const DevInfo_s &dev, const std::string &token);
        std::string GenerateGetMedia2ServiceCapabilitiesXml(const DevInfo_s &dev);

        std::string GenerateGetMedia2VideoSourceConfsXml(const DevInfo_s &dev, const EncoderConfigurations_s &videoSourceConfigurations);

        /*
            PTZ module
        */
        std::string GenerateGetNodeXml(const DevInfo_s &dev, std::string nodeToken);
        std::string GenerateGetNodesXml(const DevInfo_s &dev);
        std::string GenerateGetPresetsXml(const DevInfo_s &dev, std::string profileToken);
        std::string GenerateGetCompatibleConfigurationsXml(const DevInfo_s &dev, std::string profileToken);
        std::string GenerateSetPresetXml(const DevInfo_s &dev, SetPreset_s preset);
        std::string GenerateRemovePresetXml(const DevInfo_s &dev, std::string profileToken, std::string presetToken);
        std::string GenerateGotoPresetXml(const DevInfo_s &dev, GotoPreset_s preset);
        std::string GenerateStopPtzXml(const DevInfo_s &dev, std::string profileToken, bool pantilt, bool zoom);

        std::string GenerateGotoHomePositionXml(const DevInfo_s &dev, const GotoHomePosition_s &homePosition);
        std::string GenerateSetHomePositionXml(const DevInfo_s &dev, const std::string &token);
        std::string GenerateGetPtzConfigurationsXml(const DevInfo_s &dev);
        std::string GenerateGetPtzConfigurationXml(const DevInfo_s &dev, const std::string &token);
        std::string GenerateSetPtzConfigurationXml(const DevInfo_s &dev, const PtzConfiguration_s &ptzConfiguration);
        std::string GenerateGetPresetToursXml(const DevInfo_s &dev, const std::string &profileToken);
        std::string GenerateCreatePresetTourXml(const DevInfo_s &dev, const std::string &profileToken);
        std::string GenerateRemovePresetTourXml(const DevInfo_s &dev, const RemovePresetTour_s &presetTour);
        std::string GenerateSendAuxiliaryCommandXml(const DevInfo_s &dev, const SendAuxiliaryCommand_s &auxiliaryCommand);
        std::string GenerateOperatePresetTourXml(const DevInfo_s &dev, const OperatePresetTour_s &operatePresetTour);
        std::string GenerateModifyPresetTourXml(const DevInfo_s &dev, const ModifyPresetTour_s &modifyPresetTour);
        std::string GenerateContinuousMoveXml(const DevInfo_s &dev, const ContinuousMove_s &continuousMove);
        std::string GenerateRelativeMoveXml(const DevInfo_s &dev, const RelativeMove_s &relativeMove);
        std::string GenerateAbsoluteMoveXml(const DevInfo_s &dev, const AbsoluteMove_s &absoluteMove);

        /*
            Imaging module
        */
        std::string GenerateImagingGeneralXml(const DevInfo_s &dev, std::string interface, const std::string &token);
        std::string GenerateSetImagingSettingsXml(const DevInfo_s &dev, const std::string &token, const ImagingSettings20_s &imaSet);
        std::string GenerateMoveFocusXml(const DevInfo_s &dev, const TimgMove_s &timgMove);

        /*
            analytics module
        */
        std::string GenerateAnalyticsGeneralXml(const DevInfo_s &dev, std::string interface, const std::string &token);
        std::string GenerateModifyRulesXml(const DevInfo_s &dev, const std::string &token, const std::vector<Config_s> &rules);
        std::string GenerateModifyAnalyticsModulesXml(const DevInfo_s &dev, const std::string &token, const std::vector<Config_s> &configs);

        /*
            event module
        */
        std::string GenerateEventGeneralXml(const DevInfo_s &dev, std::string interface, const std::string &uri);
        std::string GenerateCrtPullPointSubXml(const DevInfo_s &dev, const std::string &timeout, const std::string &uri);
        std::string GeneratePullMessagesXml(const DevInfo_s &dev, const PullMessages_s &pullMessages, const std::string &uri);
        std::string GenerateRenewXml(const DevInfo_s &dev, std::string terminationTime, const std::string &uri);
        std::string GenerateSubscribeXml(const DevInfo_s &dev, const std::string &url, const std::string &terminationTime);
    }
}
#endif // GENERATE_XML_H