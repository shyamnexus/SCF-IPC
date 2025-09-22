#ifndef ONVIF_CLIENT_H
#define ONVIF_CLIENT_H

#include "util.h"

constexpr int ONVIF_SUCCESS = 0;
constexpr int ONVIF_PARM_ERROR = -1;
constexpr int ONVIF_XML_ERROR = -2;
constexpr int ONVIF_EXCEPTION_ERROR = -3;

namespace onvif
{
    namespace client
    {

        /*
            =======================================================
                            device management module
            =======================================================
        */

        /*
            *@ Description :
                Device discovery

        */
        int Discovery(const UdpMulticastInfo_s &udpInfo);

        /*
            *@ Description :
                This method has been replaced by the more generic GetServices method.
                For capabilities of individual services refer to the GetServiceCapabilities methods.
        */
        int GetCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm, std::string path = "/onvif/device_service");

        /*
            *@ Description :
                Get information about services on the device.

            *@ Input :
                [includeCapability]
                Indicates if the service capabilities (untyped) should be included in the response
        */
        int GetServices(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool includeCapability, std::string path = "/onvif/device_service");

        /*
            *@ Description :
                This method reboots the device.
        */
        int SystemReboot(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method gets basic device information from the device.
        */
        int GetDeviceInformation(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@Description :
                This method gets the capabilities of the device service

        */
        int GetDeviceServiceCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method gets the network interface configuration from a device.
        */
        int GetNetworkInterfaces(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
               This method sets the network interface configuration on a device.
       */
        int SetNetworkInterfaces(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const NetworkInterfacesReq_s &networkInterfacesReq);

        /*
            *@ Description :
               This method gets the device system date and time.
       */
        int GetSystemDateAndTime(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method gets defined network protocols from a device.
        */
        int GetNetworkProtocols(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method configures defined network protocols on a device.
            *@ Input :
                [networkProtocols]
                Configures one or more defined network protocols supported by the device.
                There are currently three protocols defined: HTTP, HTTPS and RTSP.
        */
        int SetNetworkProtocols(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<NetworkProtocol_s> &networkProtocols);

        /*
            *@ Description :
                This method creates new device users and corresponding credentials on a device for authentication purposes.
                Either all users are created successfully or a fault message shall be returned without creating any user.
            *@ Input :
                [userInfos]
                User Information.
                Each user entry includes: username, password and user level.
                If trying to create several users with exactly the same username the request is rejected and no users are created.
                If password is missing, then fault message Too weak password is returned.
        */
        int CreateUsers(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<UserInfo_s> &userInfos);

        /*
           *@ Description :
               This method lists the registered users and corresponding credentials on a device.
       */
        int GetUsers(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method updates the settings for one or several users on a device for authentication purposes.
                Either all change requests are processed successfully or a fault message shall be returned and no change requests be processed.
            *@ Input :
                [userInfos]
                User Information.
                Updates the credentials for one or several users on an device.
                Either all change requests are processed successfully or a fault message MUST be returned.
                If the request contains the same username multiple times, a fault message is returned.
        */
        int SetUser(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<UserInfo_s> &userInfos);

        /*
            *@ Description :
                This method deletes users on a device.
                A device may have one or more fixed users that cannot be deleted to ensure access to the unit.
                Either all users are deleted successfully or a fault message shall be returned and no users be deleted
            *@ Input :
                [users]
                User Information.
        */
        int DeleteUsers(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<std::string> &users);

        /*
            *@ Description :
                This method gets the default gateway settings from a device.
        */
        int GetNetworkDefaultGateway(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method sets the default gateway settings on a device.

            *@ Input :
                [networkDefaultGateway]
                the default gateway settings on a device.
        */
        int SetNetworkDefaultGateway(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const NetworkDefaultGateway_s &networkDefaultGateway);

        /*
            *@ Description :
                This method gets the DNS settings from a device.
        */
        int GetDNS(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method sets the DNS settings on a device.
        */
        int SetDNS(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const DnsInformation_s &dnsInformation);

        /*
            *@ Description :
                This method sets the device system date and time.
            *@ Input :
                [systemDateTime]
                dateTime information.
        */
        int SetSystemDateAndTime(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const SystemDateTime_s &systemDateTime);

        /*
            *@ Description :
                This method reloads the parameters on the device to their factory default values.
            *@ Input :
                [factoryDefault]
                Specifies the factory default action type.
        */
        int SetSystemFactoryDefault(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const enum FactoryDefaultType_e &factoryDefault);

        /*
            *@ Description :
                This method initiates a firmware upgrade using the HTTP POST mechanism.
        */
        int StartFirmwareUpgrade(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        int ProcessStartFirmwareUpgradeHttpMsg(const DevInfo_s &dev, OnvifParm_s &onvifParm, const std::string &url);

        /*
            =======================================================
                                device IO module
            =======================================================
        */

        int GetDeviceIOServiceCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm);
        /*
            *@ Description :
                This operation gets a list of all available digital inputs.

        */
        int GetDigitalInputs(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                Modify a digital input configuration.

        */
        int SetDigitalInputConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<DigitalInputs_s> &conf);

        /*
            *@ Description :
                This operation gets a list of all available relay outputs and their settings.

        */
        int GetRelayOutputs(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                Modify the relay state.
            *@ Input :
                [relayOutputState]
                RelayOutputState information
        */
        int SetRelayOutputState(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const SetRelayOutputState_s &relayOutputState);

        /*
            *@ Description :
                This method sets the settings of a relay output.
            *@ Input :
                [relayOutput]
                RelayOutputSettings information
        */
        int SetRelayOutputSettings(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const RelayOutput_s &relayOutput);

        /*
            =======================================================
                                media module
            =======================================================
        */

        /*
            *@ Description :
                This method lists all configured profiles in a device.
        */
        int GetMediaProfiles(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                Returns the capabilities of the media service.
        */
        int GetMediaServiceCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method lists all available physical video inputs of the device.
        */
        int GetVideoSources(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This operation requests a URI that can be used to initiate a live media stream using RTSP as the control protocol.
                The returned URI shall remain valid indefinitely even if the profile is changed
        */
        int GetMediaStreamUri(const DevInfo_s &dev, GetStreamUri_s getStreamUri, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method gets the encoder configuration.
            *@ Input :
                [configurationToken]
                Token of the requested video encoder configuration.
        */
        int GetMediaVideoEncoderConfiguration(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
           *@ Description :
                This method gets all existing video encoder configurations of a device.
                The client need not know anything apriori about the video encoder configurations in order to use the method.
        */
        int GetMediaVideoEncoderConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method modifies a video encoder configuration.
            *@ Input :
                [videoEncoderConfiguration]
                Contains the modified video encoder configuration. The configuration shall exist in the device.
        */
        int SetMediaVideoEncConf(const DevInfo_s &dev, const OnvifParm_s &onvifParm, VideoEncConf_s vEncConf);

        /*
           *@ Description :
                The method gets the encoder configuration if the audio encoder configuration token is known.
           *@ Input :
                [configurationToken]
                Token of the requested audio encoder configuration.
       */
        int GetMediaAudioEncConf(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
           *@ Description :
                    The method gets all existing device audio encoder configurations.
                    The client need not know anything apriori about the audio encoder configurations in order to use the method.
       */
        int GetMediaAudioEncoderConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
           *@ Description :
                This method modifies an audio encoder configuration.
            *@ Input :
                [aEncConf]
                Contains the modified audio encoder configuration. The configuration shall exist in the device.
        */
        int SetMediaAudioEncoderConfiguration(const DevInfo_s &dev, const OnvifParm_s &onvifParm, AudioEncoderConfiguration_s aEncConf);

        /*
           *@ Description :
                This method returns the available options (supported values and ranges for video encoder configuration parameters) when the video encoder parameters are reconfigured.
                This response contains the available video encoder configuration options.
                If a video encoder configuration is specified, the options shall concern that particular configuration.
                If a media profile is specified, the options shall be compatible with that media profile.
                If no tokens are specified, the options shall be considered generic for the device.

        */
        int GetMediaVideoEncOpts(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
           *@ Description :
                This method returns the available options (supported values and ranges for audio encoder configuration parameters) when the audio encoder parameters are reconfigured.
        */
        int GetMediaAudioEncConfOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
           *@ Description :
                This method gets all existing video source configurations for a device.
                The client need not know anything about the video source configurations in order to use the command.
        */
        int GetMediaVideoSourceConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
           *@ Description :
                This method modifies a video source configuration.
                The ForcePersistence flag indicates if the changes shall remain after reboot of the device.
                Running streams using this configuration may be immediately updated according to the new settings.
                The changes are not guaranteed to take effect unless the client requests a new stream URI and restarts any affected stream.
                NVC methods for changing a running stream are out of scope for this specification.

            *@ Input :
                [vSrcConf]
                Contains the modified video source configuration. The configuration shall exist in the device.
        */
        int SetMediaVideoSourceConfiguration(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const VideoSourceConf_s &vSrcConf);

        /*
          *@ Description :
                Create the OSD.
            *@ Input :
                [osdConf]
                Contain the initial OSD configuration for create.
        */
        int CreateOSD(const DevInfo_s &dev, const OnvifParm_s &onvifParm, OsdConfiguration_s osdConf);

        /*
          *@ Description :
                Get the OSD.
            *@ Input :
                [osdToken]
                The GetOSD command fetches the OSD configuration if the OSD token is known.
        */
        int GetOSD(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &osdToken);

        /*
          *@ Description :
                Get the OSDs.
            *@ Input :
                [configurationToken]
                optional element.
                Token of the Video Source Configuration, which has OSDs associated with are requested. If token not exist, request all available OSDs.
        */
        int GetOSDs(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool tokenFlag = true);

        /*
          *@ Description :
                Set the OSD
            *@ Input :
                [osdConf]
                Contains the modified OSD configuration.
        */
        int SetOSD(const DevInfo_s &dev, const OnvifParm_s &onvifParm, OsdConfiguration_s osdConf);

        /*
            *@ Description :
                Delete the OSD.
            *@ Input :
                [token]
                This element contains a reference to the OSD configuration that should be deleted.
        */
        int DeleteOSD(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &token);

        /*
            *@ Description :
                Get the OSD Options.
            *@ Input :
                [configurationToken]
                Video Source Configuration Token that specifies an existing video source configuration that the options shall be compatible with
        */
        int GetOSDOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :

            *@ Input :
                [profileToken]
                The ProfileToken element indicates the media profile to use and will define the source and dimensions of the snapshot.
        */
        int GetMediaSnapshotUri(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                Synchronization points allow clients to decode and correctly use all data after the synchronization point.
                For example, if a video stream is configured with a large I-frame distance and a client loses a single packet,
                the client does not display video until the next I-frame is transmitted. In such cases,
                the client can request a Synchronization Point which enforces the device to add an I-Frame as soon as possible.
                Clients can request Synchronization Points for profiles. The device shall add synchronization points for all streams associated with this profile.
                Similarly, a synchronization point is used to get an update on full PTZ or event status through the metadata stream.
                If a video stream is associated with the profile, an I-frame shall be added to this video stream.
                If a PTZ metadata stream is associated to the profile, the PTZ position shall be repeated within the metadata stream
            *@ Input :
                [profileToken]
                Contains a Profile reference for which a Synchronization Point is requested.
        */
        int SetMediaSynchronizationPoint(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This operation returns the available options (supported values and ranges for video source configuration parameters)
                when the video source parameters are reconfigured If a video source configuration is specified,
                the options shall concern that particular configuration.
                If a media profile is specified, the options shall be compatible with that media profile.

            *@ Input :
                [videoSourceConfigurationOptions]
                Contains the modified video encoder configuration. The configuration shall exist in the device.
        */
        int GetVideoSourceConfigurationOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            =======================================================
                                media2 module
            =======================================================
        */

        /*
            *@ Description :
                By default this method gets all existing video encoder configurations for a device.
                Provide a profile token to list only configurations that are compatible with the profile.
                If a configuration token is provided only a single configuration will be returned.
            *@ Input :
                [profileToken]
                ontains a Profile reference for which a Synchronization Point is requested.
        */
        int GetMedia2VideoEncConfs(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool indexFlag = true);

        /*
           *@ Description :
                This method modifies a video encoder configuration.
                Running streams using this configuration may be immediately updated according to the new settings.
                The changes are not guaranteed to take effect unless the client requests a new stream URI and restarts any affected stream.
           *@ Input :
                [videoEncoderConfiguration]
                Contains the modified video encoder configuration. The configuration shall exist in the device.
       */
        int SetMedia2VideoEncConf(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const VideoEnc2Conf_s &vEncConf);

        /*
           *@ Description :
                By default this method gets all existing audio encoder configurations for a device.
                Provide a profile token to list only configurations that are compatible with the profile.
                If a configuration token is provided only a single configuration will be returned.

           *@ Input :
                [audioEncoderConfigurations]
                Contains the modified audio encoder configuration. The configuration shall exist in the device.
       */
        int GetMedia2AudioEncConfs(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool indexFlag = true);

        int GetMedia2VideoSourceConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool indexFlag = true);

        /*
           *@ Description :
                This method modifies an audio encoder configuration.
                Running streams using this configuration may be immediately updated according to the new settings.
                The changes are not guaranteed to take effect unless the client requests a new stream URI and restarts any affected streams.
                NVC methods for changing a running stream are out of scope for this specification.

           *@ Input :
                [aEncConf]
                Contains the modified audio encoder configuration. The configuration shall exist in the device.
       */
        int SetMedia2AudioEncConf(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const AudioEncoder2Configuration_s &aEncConf);

        /*
           *@ Description :
                This operation returns the available options (supported values and ranges for video encoder configuration parameters)

           *@ Input :
                [videoEncoderConfigurationOptions]
                Contains the modified video encoder configuration. The configuration shall exist in the device.
       */
        int GetMedia2VideoEncConfOpts(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method returns the available options (supported values and ranges for audio encoder configuration parameters)
                when the audio encoder parameters are reconfigured.

            *@ Input :
                    [audioEncoderConfigurationOptions]
                    Contains the modified audio encoder configuration. The configuration shall exist in the device.
        */
        int GetMedia2AudioEncConfOpts(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                Create the Mask.

            *@ Input :
                [mask]
                Contain the initial mask configuration for create.
        */
        int CreateMask(const DevInfo_s &dev, const OnvifParm_s &onvifParm, Mask_s mask);

        /*
            *@ Description :
                This operation lists existing Mask configurations for the device.
                If an Mask token is provided the device shall respond with the requested configuration or provide an error if it does not exist.
                In case only a video source configuration token is provided the device shall respond with all configurations that exist for the video source configuration.
                If no tokens are provided the device shall respond with all available Mask configurations.

            *@ Input :
                [videoSourceToken]
                Optional token of a Video Source Configuration.
                [maskToken]
                Optional mask token of an existing mask.
        */
        int GetMasks(const DevInfo_s &dev, const OnvifParm_s &onvifParm, std::string maskToken = std::string());

        /*
            *@ Description :
                Set the Mask

            *@ Input :
                [mask]
                Mask to be updated.
        */
        int SetMask(const DevInfo_s &dev, const OnvifParm_s &onvifParm, Mask_s &mask);

        /*
            *@ Description :
                Delete the Mask.

            *@ Input :
                [maskToken]
                This element contains a reference to the Mask configuration that should be deleted.
        */
        int DeleteMask(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &maskToken);

        /*
            *@ Description :
                Get the Mask Options.

            *@ Input :
                [configurationToken]
                Video Source Configuration Token that specifies an existing video source configuration that the options shall be compatible with.
        */
        int GetMaskOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This operation requests a URI that can be used to initiate a live media stream using RTSP as the control protocol.
                The returned URI shall remain valid indefinitely even if the profile is changed.
        */
        int GetMedia2StreamUri(const DevInfo_s &dev, const OnvifParm_s &onvifParm, std::string protocol = "RTSP");

        /*
            *@ Description :
                A client uses the GetSnapshotUri command to obtain a JPEG snapshot from the device.
                The returned URI shall remain valid indefinitely even if the profile is changed.
            *@ Input :
                [profileToken]
                The ProfileToken element indicates the media profile to use and will define the source and dimensions of the snapshot.
        */
        int GetMedia2SnapshotUri(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                Get Snapshot.
        */
        int GetSnapshot(DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &uri);

        /*
            *@ Description :
                Retrieve the profile with the specified token or all defined media profiles.
                    If no Type is provided the returned profiles shall contain no configuration information.
                    If a single Type with value 'All' is provided the returned profiles shall include all associated configurations.
                    Otherwise the requested list of configurations shall for each profile include the configurations present as Type.
            *@ Input :
                [token]
                Optional token of the requested profile.
        */
        int GetMedia2Profiles(const DevInfo_s &dev, const OnvifParm_s &onvifParm, std::string token = std::string(), std::string type = "All");

        /*
           *@ Description :
                Synchronization points allow clients to decode and correctly use all data after the synchronization point.
                For example, if a video stream is configured with a large I-frame distance and a client loses a single packet,
                the client does not display video until the next I-frame is transmitted.
                In such cases, the client can request a Synchronization Point which enforces the device to add an I-Frame as soon as possible.
                Clients can request Synchronization Points for profiles. The device shall add synchronization points for all streams associated with this profile.
                Similarly, a synchronization point is used to get an update on full PTZ or event status through the metadata stream.
                If a video stream is associated with the profile, an I-frame shall be added to this video stream.
                If a PTZ metadata stream is associated to the profile, the PTZ position shall be repeated within the metadata stream.

           *@ Input :
                [profileToken]
                Contains a Profile reference for which a Synchronization Point is requested.
       */
        int SetMedia2SynchronizationPoint(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                Gets the capabilities of the media service.
        */
        int GetMedia2ServiceCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            =======================================================
                                PTZ module
            =======================================================
        */

        /*
            *@ Description :
                Get all PTZ presets for the PTZNode in the selected profile.
            *@ Input :
                [profileToken]
                A reference to the MediaProfile where the operation should take place.
        */
        int GetPresets(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                The SetPreset command saves the current device position parameters so that the device can move to the saved preset position through the GotoPreset operation.
        */
        int SetPreset(const DevInfo_s &dev, const OnvifParm_s &onvifParm, SetPreset_s preset);
        /*
            *@ Description :
                Operation to remove a PTZ preset for the Node in the selected profile.
            *@ Input :
                [profileToken]
                A reference to the MediaProfile where the operation should take place.
                [presetToken]
                A requested preset token.
        */
        int RemovePreset(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &presetToken);
        /*
            *@ Description :
                Operation to go to a saved preset position for the PTZNode in the selected profile.
        */
        int GotoPreset(const DevInfo_s &dev, const OnvifParm_s &onvifParm, GotoPreset_s preset);
        /*
            *@ Description :
                Operation to stop ongoing pan, tilt and zoom movements of absolute relative and continuous type.
                If no stop argument for pan, tilt or zoom is set, the device will stop all ongoing pan, tilt and zoom movements.
            *@ Input :
                [profileToken]
                A reference to the MediaProfile that indicate what should be stopped.
                [pantilt]
                Set true when we want to stop ongoing pan and tilt movements.If PanTilt arguments are not present, this command stops these movements.
                [zoom]
                Set true when we want to stop ongoing zoom movement.If Zoom arguments are not present, this command stops ongoing zoom movement.
        */
        int StopPtz(const DevInfo_s &dev, const OnvifParm_s &onvifParm, bool pantilt, bool zoom = true);

        int GetNode(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &nodeToken);

        int GetNodes(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        int GetCompatibleConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                Operation to move the PTZ device to it's "home" position.
        */
        int GotoHomePosition(const DevInfo_s &dev, const OnvifParm_s &onvifParm, GotoHomePosition_s homePosition);
        /*
            *@ Description :
                Operation to save current position as the home position.
            *@ Input :
                [profileToken]
                A reference to the MediaProfile where the home position should be set.
        */
        int SetHomePosition(const DevInfo_s &dev, const OnvifParm_s &onvifParm);
        /*
            *@ Description :
                Get all the existing PTZConfigurations from the device.
            *@ Input :
                [profileToken]
                A reference to the MediaProfile where the home position should be set.
        */
        int GetPtzConfigurations(const DevInfo_s &dev, const OnvifParm_s &onvifParm);
        /*
            *@ Description :
                Get a specific PTZconfiguration from the device, identified by its reference token or name.
            *@ Input :
                [ptzConfigurationToken]
                Token of the requested PTZConfiguration.
        */
        int GetPtzConfiguration(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &ptzConfToken);
        /*
            *@ Description :
                Set/update a existing PTZConfiguration on the device.
        */
        int SetPtzConfiguration(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const PtzConfiguration_s &ptzConfiguration);
        /*
            *@ Description :
                Operation to get PTZ preset tours in the selected media profiles.
        */
        int GetPresetTours(const DevInfo_s &dev, const OnvifParm_s &onvifParm);
        /*
            *@ Description :
                Operation to create a preset tour for the selected media profile.
        */
        int CreatePresetTour(const DevInfo_s &dev, const OnvifParm_s &onvifParm);
        /*
            *@ Description :
                Operation to delete a specific preset tour from the media profile.
        */
        int RemovePresetTour(const DevInfo_s &dev, const OnvifParm_s &onvifParm, RemovePresetTour_s presetTour);
        /*
            *@ Description :
                Operation to send auxiliary commands to the PTZ device mapped by the PTZNode in the selected profile.
                The operation is supported if the AuxiliarySupported element of the PTZNode is true
        */
        int SendAuxiliaryCommand(const DevInfo_s &dev, const OnvifParm_s &onvifParm, SendAuxiliaryCommand_s auxiliaryCommand);
        /*
            *@ Description :
                Operation to perform specific operation on the preset tour in selected media profile.
        */
        int OperatePresetTour(const DevInfo_s &dev, const OnvifParm_s &onvifParm, OperatePresetTour_s operatePresetTour);
        /*
            *@ Description :
                Operation to modify a preset tour for the selected media profile.
        */
        int ModifyPresetTour(const DevInfo_s &dev, const OnvifParm_s &onvifParm, ModifyPresetTour_s modifyPresetTour);
        /*
            *@ Description :
                Operation for continuous Pan/Tilt and Zoom movements.
                The operation is supported if the PTZNode supports at least one continuous Pan/Tilt or Zoom space.
        */
        int ContinuousMove(const DevInfo_s &dev, const OnvifParm_s &onvifParm, ContinuousMove_s continuousMove);
        /*
            *@ Description :
                Operation for Relative Pan/Tilt and Zoom Move. The operation is supported if the PTZNode supports at least one relative Pan/Tilt or Zoom space.
        */
        int RelativeMove(const DevInfo_s &dev, const OnvifParm_s &onvifParm, RelativeMove_s relativeMove);

        int AbsoluteMove(const DevInfo_s &dev, const OnvifParm_s &onvifParm, AbsoluteMove_s absoluteMove);

        /*
            =======================================================
                                Imaging module
            =======================================================
        */
        /*
            *@ Description :
                Get the ImagingConfiguration for the requested VideoSource.
            *@ Input :
                [videoSourceToken]
                Reference token to the VideoSource for which the ImagingSettings.
        */
        int GetImagingSettings(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                Set the ImagingConfiguration for the requested VideoSource.
            *@ Input :
                [videoSourceToken]
                Reference token to the VideoSource for which the ImagingSettings.
        */
        int SetImagingSettings(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const ImagingSettings20_s &imagingSettings20);

        /*
            *@ Description :
                Imaging move operation options supported for the Video source.
            *@ Input :
                [videoSourceToken]
                Reference token to the VideoSource for the requested move options.
        */
        int GetMoveOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This operation gets the valid ranges for the imaging parameters that have device specific ranges.
                This command is mandatory for all device implementing the imaging service.
                The command returns all supported parameters and their ranges such that these can be applied to the SetImagingSettings command.
                For read-only parameters which cannot be modified via the SetImagingSettings command only a single option or identical Min and Max values is provided.
            *@ Input :
                [videoSourceToken]
                Reference token to the VideoSource for which the imaging parameter options are requested.
        */
        int GetOptions(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                The Stop command stops all ongoing focus movements of the lense.
                A device with support for remote focus control as signalled via the GetMoveOptions supports this command.
                The operation will not affect ongoing autofocus operation.
            *@ Input :
                [videoSourceToken]
                Reference token to the VideoSource where the focus movement should be stopped.
        */
        int StopMoveFocus(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                The MoveFocus command moves the focus lens in an absolute, a relative or in a continuous manner from its current position.
                The speed argument is optional for absolute and relative control, but required for continuous.
                If no speed argument is used, the default speed is used. Focus adjustments through this operation will turn off the autofocus.
        */
        int MoveFocus(const DevInfo_s &dev, const OnvifParm_s &onvifParm, TimgMove_s timgMove);

        /*
            =======================================================
                                Event module
            =======================================================
        */
        /*
            *@ Description :
                This method pulls one or more messages from a PullPoint. The device shall provide the following
                PullMessages command for all SubscriptionManager endpoints returned by the CreatePullPointSubscription command.
                This method shall not wait until the requested number of messages is available but return as soon as at least one message is available.

                The command shall at least support a Timeout of one minute. In case a device supports retrieval of less messages than requested
                it shall return these without generating a fault.
        */
        int SetEventSynchronizationPoint(DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &url);

        /*
            *@ Description :
                The WS-BaseNotification specification defines a set of OPTIONAL WS-ResouceProperties.
                This specification does not require the implementation of the WS-ResourceProperty interface.
                Instead, the subsequent direct interface shall be implemented by an ONVIF compliant device in order to provide information about the FilterDialects,
                Schema files and topics supported by the device.
        */
        int GetEventProperties(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                This method returns a PullPointSubscription that can be polled using PullMessages.
                This message contains the same elements as the SubscriptionRequest of the WS-BaseNotification without the ConsumerReference.
                If no Filter is specified the pullpoint notifies all occurring events to the client.
                This method is mandatory.
        */
        int CreatePullPointSubscription(const DevInfo_s &dev, const OnvifParm_s &onvifParm, int timeout);

        /*
            *@ Description :
                This method pulls one or more messages from a PullPoint.
                The device shall provide the following PullMessages command for all SubscriptionManager endpoints returned by the CreatePullPointSubscription command.
                The command shall at least support a Timeout of one minute.
        */
        int PullMessages(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &url, PullMessages_s &pullMessages);

        /*
            *@ Description :
                The device shall provide the following Unsubscribe command for all SubscriptionManager endpoints returned by the CreatePullPointSubscription command.
                This command shall terminate the lifetime of a pull point.
        */
        int Unsubscribe(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &url);

        int Subscribe(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &url, unsigned int terminationTime);

        /*
            *@ Description :
                To modify the current lifetime of a Subscription, a requestor sends a Renew request message to the SubscriptionManager.
        */
        int Renew(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::string &url, unsigned int terminationTime);

        /*
            *@ Description :
                Get the capabilities of the event service.
        */
        int GetEventServiceCapabilities(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            =======================================================
                                Analytics module
            =======================================================
        */
        /*
            *@ Description :
                List the currently assigned set of rules of a VideoAnalyticsConfiguration.
        */
        int GetRules(const DevInfo_s &dev, const OnvifParm_s &onvifParm);

        /*
            *@ Description :
                List the currently assigned set of analytics modules of a VideoAnalyticsConfiguration.
            *@ Input :
                [configurationToken]
                Reference to an existing VideoAnalyticsConfiguration.
        */
        int GetAnalyticsModules(const DevInfo_s &dev, const OnvifParm_s &onvifParm);
        /*
            *@ Description :
                List all rules that are supported by the given VideoAnalyticsConfiguration.
            *@ Input :
                [configurationToken]
                References an existing Video Analytics configuration.
        */
        int GetSupportedRules(const DevInfo_s &dev, const OnvifParm_s &onvifParm);
        /*
            *@ Description :
                Modify one or more rules of a VideoAnalyticsConfiguration. The rules are referenced by their names.
            *@ Input :
                [configurationToken]
                Reference to an existing VideoAnalyticsConfiguration.
        */
        int ModifyRules(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<Config_s> &rules);
        /*
            *@ Description :
                Modify the settings of one or more analytics modules of a VideoAnalyticsConfiguration.
                The modules are referenced by their names. It is allowed to pass only a subset to be modified.
            *@ Input :
                [configurationToken]
                Reference to an existing VideoAnalyticsConfiguration.
        */
        int ModifyAnalyticsModules(const DevInfo_s &dev, const OnvifParm_s &onvifParm, const std::vector<Config_s> &analyticsModules);
        /*
            *@ Description :
                Get the options for the supported analytics modules that specify an Option attribute.
        */
        // int GetAnalyticsModuleOptions(HttpParm_s httpParm);

        int RecAlarmMsgThreadBody(GetAlramMsg *AlarmMsgCB, void *pUserptr, unsigned short alarmport, const char *interface);
    }
}
#endif