#ifndef UTIL_H
#define UTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <vector>
#include <map>
#include <queue>
#include <string.h>
#include <iostream>
#include <memory>
#include <boost/make_shared.hpp>

namespace onvif
{
    namespace client
    {
#define ONVIF_RSMAX_URL_LEN 256
        using HttpDataCbType = std::function<void(unsigned int statusCode, std::string body, void *parm, void *arg)>;
        using UdpDataCbType = std::function<void(std::vector<std::string>)>;

        typedef struct UdpMulticastInfo_s
        {
            uint16_t port = 3702;
            std::string listenIp = "0.0.0.0";
            std::string multicastIp = "239.255.255.250";
            std::string body;
            int timeout = 3;

            UdpDataCbType callback;
        } UdpMulticastInfo_s;

        typedef struct HttpParm_s
        {
            bool https = false;
            bool getInfo = false;
            uint16_t port;
            std::string user;
            std::string passwd;
            std::string addr;
            std::string ip;
            std::string path;
            int timeout;
            std::string body;

            void *parm;
            void *arg;
            HttpDataCbType callback;
        } HttpParm_s;

        typedef struct ProbeItem_s
        {
            std::string uuid;
            std::string address;
            std::string deviceType;
            std::string scopes;
        } ProbeItem_s;

        typedef struct ServicesInfo_s
        {
            std::string analyticsAddr;
            std::string deviceAddr;
            std::string deviceIoAddr;
            std::string eventAddr;
            std::string imagingAddr;
            std::string mediaAddr;
            std::string media2Addr;
            std::string ptzAddr;
            std::string recordingAddr;
        } ServicesInfo_s;

        typedef struct AnalyticsCapabilities_s
        {
            std::string xAddr;
            std::string path;
            bool ruleSupport;
            bool analyticsModuleSupport;
        } AnalyticsCapabilities_s;

        typedef struct NetworkCapabilitiesExtension2_s
        {
            bool dhcpv6;
            bool dot1XConfigurations;
        } NetworkCapabilitiesExtension2_s;

        typedef struct NetworkCapabilitiesExtension_s
        {
            bool dot11Configuration;
            boost::shared_ptr<NetworkCapabilitiesExtension2_s> extension;
        } NetworkCapabilitiesExtension_s;

        typedef struct NetworkCapabilities_s
        {
            bool ipFilter;
            bool zeroConfiguration;
            bool ipVersion6;
            bool dynDns;
            boost::shared_ptr<NetworkCapabilitiesExtension_s> extension;
        } NetworkCapabilities_s;

        typedef struct OnvifVersion_s
        {
            int major;
            int minor;
        } OnvifVersion_s;

        typedef struct SystemCapabilitiesExtension_s
        {
            bool httpFirmwareUpgrade;
            bool httpSystemBackup;
            bool httpSystemLogging;
            bool httpSupportInformation;
        } SystemCapabilitiesExtension_s;

        typedef struct SystemCapabilities_s
        {
            bool discoveryResolve;
            bool discoveryBye;
            bool remoteDiscovery;
            bool systemBackup;
            bool systemLogging;
            bool firmwareUpgrade;

            std::vector<OnvifVersion_s> supportedVersions;
            boost::shared_ptr<SystemCapabilitiesExtension_s> extension;
        } SystemCapabilities_s;

        typedef struct IoCapabilitiesExtension_s
        {
            bool auxiliary;
            std::vector<std::string> auxiliaryCommands;
        } IoCapabilitiesExtension_s;

        typedef struct IoCapabilities_s
        {
            int inputConnectors;
            int relayOutputs;
            boost::shared_ptr<IoCapabilitiesExtension_s> extension;
        } IoCapabilities_s;

        typedef struct SecurityCapabilitiesExtension2_s
        {
            bool dot1X;
            bool remoteUserHandling;
            std::vector<int> supportedEapMethod;
        } SecurityCapabilitiesExtension2_s;

        typedef struct SecurityCapabilitiesExtension_s
        {
            bool tls1X002e0;
            boost::shared_ptr<SecurityCapabilitiesExtension2_s> extension;
        } SecurityCapabilitiesExtension_s;

        typedef struct SecurityCapabilities_s
        {
            bool tls1X002e1;
            bool tls1X002e2;
            bool onboardKeyGeneration;
            bool accessPolicyConfig;
            bool xx002e509Token;
            bool samlToken;
            bool kerberosToken;
            bool relToken;
            boost::shared_ptr<SecurityCapabilitiesExtension_s> extension;
        } SecurityCapabilities_s;

        typedef struct DeviceCapabilities_s
        {
            std::string xAddr;
            std::string path;
            boost::shared_ptr<NetworkCapabilities_s> network;
            boost::shared_ptr<SystemCapabilities_s> system;
            boost::shared_ptr<IoCapabilities_s> io;
            boost::shared_ptr<SecurityCapabilities_s> security;
        } DeviceCapabilities_s;

        typedef struct EventCapabilities_s
        {
            std::string xAddr;
            std::string path;
            /** Optional attribute 'WSSubscriptionPolicySupport' */
            bool wsSubscriptionPolicySupport;
            /** Optional attribute 'WSPullPointSupport' */
            bool wsPullPointSupport;
            /** Optional attribute 'WSPausableSubscriptionManagerInterfaceSupport' */
            bool wsPausableSubscriptionMgrItfSupport;
            /** Optional attribute 'MaxNotificationProducers' */
            int maxNotificationProducers;
            /** Optional attribute 'MaxPullPoints' */
            int maxPullPoints;
            /** Optional attribute 'PersistentNotificationStorage' */
            bool persistentNotificationStorage;
            /** Optional attribute 'EventBrokerProtocols' */
            std::string eventBrokerProtocols;
            /** Optional attribute 'MaxEventBrokers' */
            int maxEventBrokers;
        } EventCapabilities_s;

        typedef struct ImagingCapabilities_s
        {
            std::string xAddr;
            std::string path;
        } ImagingCapabilities_s;

        typedef struct StreamingCapabilities_s
        {
            /** Optional attribute 'RTPMulticast' */
            bool rtpMulticast;
            /** Optional attribute 'RTP_TCP' */
            bool rtpUscoreTcp;
            /** Optional attribute 'RTP_RTSP_TCP' */
            bool rtpUscoreRtspUscoreTcp;
            /** Optional attribute 'NonAggregateControl' */
            bool nonAggregateControl;
            /** Optional attribute 'NoRTSPStreaming' */
            bool noRtspStreaming;
        } StreamingCapabilities_s;

        typedef struct MediaCapabilities_s
        {
            std::string xAddr;
            std::string path;

            boost::shared_ptr<StreamingCapabilities_s> streamingCapabilities;

            bool snapshotUri;
            bool rotation;
            bool videoSourceMode;
            bool osd;
        } MediaCapabilities_s;

        typedef struct Media2Capabilities_s
        {
            std::string xAddr;
            std::string path;

            bool snapshotUri;
            bool rotation;
            bool videoSourceMode;
            bool osd;
            bool mask;
            bool sourceMask;
        } Media2Capabilities_s;

        typedef struct PtzCapabilities_s
        {
            std::string xAddr;
            std::string path;
        } PtzCapabilities_s;

        typedef struct DeviceIOCapabilities_s
        {
            std::string xAddr;
            std::string path;
            int videoSources;
            int videoOutputs;
            int audioSources;
            int audioOutputs;
            int relayOutputs;
            int digitalInputs;
        } DeviceIOCapabilities_s;

        typedef struct DisplayCapabilities_s
        {
            std::string xAddr;
            std::string path;
            bool fixedLayout;
        } DisplayCapabilities_s;

        typedef struct RecordingCapabilities_s
        {
            std::string xAddr;
            std::string path;
            bool receiverSource;
            bool mediaProfileSource;
            bool dynamicRecordings;
            bool dynamicTracks;
            int maxStringLength;
        } RecordingCapabilities_s;

        typedef struct SearchCapabilities_s
        {
            std::string xAddr;
            std::string path;
            bool metadataSearch;
        } SearchCapabilities_s;

        typedef struct ReplayCapabilities_s
        {
            std::string xAddr;
            std::string path;
        } ReplayCapabilities_s;

        typedef struct ReceiverCapabilities_s
        {
            std::string xAddr;
            std::string path;
            bool rtpUscoreMulticast;
            bool rtpUscoreTcp;
            bool rtpUscoreRtspUscoreTcp;
            int supportedReceivers;
            int maximumRTSPURILength;
        } ReceiverCapabilities_s;

        typedef struct AnalyticsDeviceCapabilities_s
        {
            std::string xAddr;
            std::string path;
            bool ruleSupport;
        } AnalyticsDeviceCapabilities_s;

        typedef struct Capabilities_s
        {
            boost::shared_ptr<AnalyticsCapabilities_s> analytics;
            boost::shared_ptr<DeviceCapabilities_s> device;
            boost::shared_ptr<DeviceIOCapabilities_s> deviceIO;
            boost::shared_ptr<EventCapabilities_s> events;
            boost::shared_ptr<ImagingCapabilities_s> imaging;
            boost::shared_ptr<MediaCapabilities_s> media;
            boost::shared_ptr<Media2Capabilities_s> media2;
            boost::shared_ptr<PtzCapabilities_s> ptz;
            boost::shared_ptr<RecordingCapabilities_s> recording;
            boost::shared_ptr<DisplayCapabilities_s> display;
            boost::shared_ptr<SearchCapabilities_s> search;
            boost::shared_ptr<ReplayCapabilities_s> replay;
            boost::shared_ptr<ReceiverCapabilities_s> receiver;
            boost::shared_ptr<AnalyticsDeviceCapabilities_s> analyticsDevice;
        } Capabilities_s;

        typedef struct DeviceNetworkCapabilities_s
        {
            bool ipFilter;
            bool zeroConfiguration;
            bool ipVersion6;
            bool dynDNS;
            bool dot11Configuration;
            int dot1XConfigurations;
            bool hostnameFromDHCP;
            int ntp;
            bool dhcpv6;
        } DeviceNetworkCapabilities_s;

        typedef struct DevSecurityCapabilities_s
        {
            /** Indicates support for TLS 1.0. */
            bool tls1_x002e0;
            /** Indicates support for TLS 1.1. */
            bool tls1_x002e1;
            /** Indicates support for TLS 1.2. */
            bool tls1_x002e2;
            /** Indicates support for onboard key generation. */
            bool onboardKeyGeneration;
            /** Indicates support for access policy configuration. */
            bool accessPolicyConfig;
            /** Indicates support for the ONVIF default access policy. */
            bool defaultAccessPolicy;
            /** Indicates support for IEEE 802.1X configuration. */
            bool dot1X;
            /** Indicates support for remote user configuration. Used when accessing another device. */
            bool remoteUserHandling;
            /** Indicates support for WS-Security X.509 token. */
            bool x_x002e509Token;
            /** Indicates support for WS-Security SAML token. */
            bool samlToken;
            /** Indicates support for WS-Security Kerberos token. */
            bool kerberosToken;
            /** Indicates support for WS-Security Username token. */
            bool usernameToken;
            /** Indicates support for WS over HTTP digest authenticated communication layer.*/
            bool httpDigest;
            /** Indicates support for WS-Security REL token. */
            bool relToken;
            /** The maximum number of users that the device supports. */
            int maxUsers;
            /** Maximum number of characters supported for the username by CreateUsers. */
            int maxUserNameLength;
            /** Maximum number of characters supported for the password by CreateUsers and SetUser. */
            int maxPasswordLength;
        } DevSecurityCapabilities_s;

        typedef struct DeviceSystemCapabilities_s
        {
            /** Indicates support for WS Discovery resolve requests. */
            bool discoveryResolve;
            /** Indicates support for WS-Discovery Bye. */
            bool discoveryBye;
            /** Indicates support for remote discovery. */
            bool remoteDiscovery;
            /** Indicates support for system backup through MTOM. */
            bool systemBackup;
            /** Indicates support for retrieval of system logging through MTOM. */
            bool systemLogging;
            /**Indicates support for firmware upgrade through MTOM. */
            bool firmwareUpgrade;
            /** Indicates support for firmware upgrade through HTTP. */
            bool httpFirmwareUpgrade;
            /** Indicates support for system backup through HTTP. */
            bool httpSystemBackup;
            /** Indicates support for retrieval of system logging through HTTP. */
            bool httpSystemLogging;
            /** Indicates support for retrieving support information through HTTP. */
            bool httpSupportInformation;
            /** Indicates support for storage configuration interfaces. */
            bool storageConfiguration;
            /** Indicates maximum number of storage configurations supported. */
            int maxStorageConfigurations;
        } DeviceSystemCapabilities_s;

        typedef struct DeviceServiceCapabilities_s
        {
            /** Network capabilities */
            DeviceNetworkCapabilities_s network;
            /** Security capabilities. */
            DevSecurityCapabilities_s security;
            /** System capabilities. */
            DeviceSystemCapabilities_s system;
        } DeviceServiceCapabilities_s;

        typedef struct DeviceInformation_s
        {
            std::string manufacturer;
            std::string model;
            std::string firmwareVersion;
            std::string serialNumber;
            std::string hardwareId;
        } DeviceInformation_s;

        typedef struct NetworkInterfaceInfo_s
        {
            std::string name;
            std::string hwAddress;
            int mtu;
        } NetworkInterfaceInfo_s;

        enum Duplex_e
        {
            duplexFull, // value="Full"
            duplexHalf, // value="Half"
        };

        typedef struct NetworkInterfaceConnectionSetting_s
        {
            int speed;
            bool autoNegotiation;
            enum Duplex_e duplex;
        } NetworkInterfaceConnectionSetting_s;

        typedef struct NetworkInterfaceLink_s
        {
            int interfaceType;
            NetworkInterfaceConnectionSetting_s adminSettings;
            NetworkInterfaceConnectionSetting_s operSettings;
        } NetworkInterfaceLink_s;

        typedef struct PrefixedAddress_s
        {
            std::string address;
            int prefixLength;
        } PrefixedAddress_s;

        typedef struct IPv4Configuration_s
        {
            bool dhcp;
            unsigned char netMaskAddr[4];
            std::vector<PrefixedAddress_s> manual;
            boost::shared_ptr<PrefixedAddress_s> linkLocal;
            boost::shared_ptr<PrefixedAddress_s> fromDHCP;
        } IPv4Configuration_s;

        typedef struct IPv4NetworkInterface_s
        {
            bool enabled;
            IPv4Configuration_s config;
        } IPv4NetworkInterface_s;

        enum IPv6DHCPConfiguration_e
        {
            IPv6DHCPConfigurationAuto,      // value="Auto"
            IPv6DHCPConfigurationStateful,  // value="Stateful"
            IPv6DHCPConfigurationStateless, // value="Stateless"
            IPv6DHCPConfigurationOff,       // value="Off"
        };

        typedef struct IPv6Configuration_s
        {
            bool acceptRouterAdvert;
            enum IPv6DHCPConfiguration_e dhcp;
            std::vector<PrefixedAddress_s> manual;
            std::vector<PrefixedAddress_s> linkLocal;
            std::vector<PrefixedAddress_s> fromDHCP;
            std::vector<PrefixedAddress_s> fromRA;
        } IPv6Configuration_s;

        typedef struct IPv6NetworkInterface_s
        {
            bool enabled;
            boost::shared_ptr<IPv6Configuration_s> config;
        } IPv6NetworkInterface_s;

        typedef struct NetworkInterface_s
        {
            bool enabled;
            std::string token;
            boost::shared_ptr<NetworkInterfaceInfo_s> info;
            boost::shared_ptr<NetworkInterfaceLink_s> link;
            boost::shared_ptr<IPv4NetworkInterface_s> iPv4;
            boost::shared_ptr<IPv6NetworkInterface_s> iPv6;
        } NetworkInterface_s;

        enum DateTimeType_e
        {
            DateTimeTypeManual, // value="Manual"
            DateTimeTypeNTP,    // value="NTP"
        };

        typedef struct TimeZone_s
        {
            std::string tz;
        } TimeZone_s;

        typedef struct Time_s
        {
            int hour;
            int minute;
            int second;
        } Time_s;

        typedef struct Date_s
        {
            int year;
            int month;
            int day;
        } Date_s;

        typedef struct DateTime_s
        {
            Time_s time;
            Date_s date;
        } DateTime_s;

        typedef struct SystemDateTime_s
        {
            // Defines if the date and time is set via NTP or manually.
            enum DateTimeType_e dateTimeType;

            // Automatically adjust Daylight savings if defined in TimeZone.
            bool daylightSavings;

            // Optional element. The time zone in POSIX 1003.1 format
            boost::shared_ptr<TimeZone_s> timeZone;

            // Optional element. Date and time in UTC. If time is obtained via NTP, UTCDateTime has no meaning
            boost::shared_ptr<DateTime_s> utcDateTime;
            boost::shared_ptr<DateTime_s> localDateTime;
        } SystemDateTime_s;

        enum NetworkProtocolType_e
        {
            NetworkProtocolTypeHTTP,  // value="HTTP"
            NetworkProtocolTypeHTTPS, // value="HTTPS"
            NetworkProtocolTypeRTSP   // value="RTSP"
        };

        typedef struct NetworkProtocol_s
        {
            enum NetworkProtocolType_e name;
            bool enabled;
            std::vector<int> port;
        } NetworkProtocol_s;

        enum UserLevel_e
        {
            UserLevelAdministrator, // value="Administrator"
            UserLevelOperator,      // value="Operator"
            UserLevelUser,          // value="User"
            UserLevelAnonymous,     // value="Anonymous"
            UserLevelExtended       // value="Extended"
        };

        typedef struct UserInfo_s
        {
            std::string name;
            std::string password;
            enum UserLevel_e userLevel;
        } UserInfo_s;

        enum IpType_e
        {
            IPTypeIPv4, // value="IPv4"
            IPTypeIPv6  // value="IPv6"
        };

        typedef struct IpAddress_s
        {
            enum IpType_e type;
            std::string ipv4Address;
            std::string ipv6Address;
        } IpAddress_s;

        typedef struct DnsInformation_s
        {
            // Indicates whether or not DNS information is retrieved from DHCP.
            bool fromDhcp;
            // Search domain.
            std::vector<std::string> searchDomain;

            // List of DNS addresses received from DHCP.
            std::vector<IpAddress_s> dnsFromDhcp;

            // List of manually entered DNS addresses.
            std::vector<IpAddress_s> dnsManual;
        } DnsInformation_s;

        typedef struct IPv4NetworkInterfaceSetConfiguration_s
        {
            bool enabled;
            bool dhcp;
            boost::shared_ptr<PrefixedAddress_s> manual;
        } IPv4NetworkInterfaceSetConfiguration_s;

        typedef struct IPv6NetworkInterfaceSetConfiguration_s
        {
            bool enabled;
            bool acceptRouterAdvert;
            enum IPv6DHCPConfiguration_e dhcp;
            boost::shared_ptr<PrefixedAddress_s> manual;
        } IPv6NetworkInterfaceSetConfiguration_s;

        typedef struct NetworkInterfaceSetConfiguration_s
        {
            bool enabled;
            int mtu = -1;
            boost::shared_ptr<NetworkInterfaceConnectionSetting_s> link;
            boost::shared_ptr<IPv4NetworkInterfaceSetConfiguration_s> ipv4;
            boost::shared_ptr<IPv6NetworkInterfaceSetConfiguration_s> ipv6;
        } NetworkInterfaceSetConfiguration_s;

        typedef struct NetworkInterfacesReq_s
        {
            std::string interfaceToken;
            boost::shared_ptr<NetworkInterfaceSetConfiguration_s> networkInterface;
        } NetworkInterfacesReq_s;

        typedef struct NetworkDefaultGateway_s
        {
            std::vector<std::string> ipv4Address;
            std::vector<std::string> ipv6Address;
        } NetworkDefaultGateway_s;

        enum FactoryDefaultType_e
        {
            FactoryDefaultTypeHard, // value="Hard".Indicates that a hard factory default is requested.
            FactoryDefaultTypeSoft, // value="Soft".Indicates that a soft factory default is requested.
        };

        enum RelayLogicalState_e
        {
            RelayLogicalStateActive,   // value="active"
            RelayLogicalStateInactive, // value="inactive"
        };

        typedef struct SetRelayOutputState_s
        {
            std::string relayOutputToken;
            enum RelayLogicalState_e logicalState;
        } SetRelayOutputState_s;

        enum RelayMode_e
        {
            RelayModeMonostable, // value="Monostable"
            RelayModeBistable,   // value="Bistable"
        };

        enum AlarmIoState_e
        {
            AlarmIoStateClosed, // value="closed"
            AlarmIoStateOpen,   // value="open"
        };

        typedef struct RelayOutputSettings_s
        {
            enum RelayMode_e mode;
            std::string delayTime;
            enum AlarmIoState_e idleState;
        } RelayOutputSettings_s;

        typedef struct RelayOutput_s
        {
            std::string relayOutputToken;
            RelayOutputSettings_s relayOutputSettings;
        } RelayOutput_s;

        typedef struct DigitalInputs_s
        {
            std::string token;
            enum AlarmIoState_e state;
        } DigitalInputs_s;

        typedef struct IntRectangle_s
        {
            int x;
            int y;
            int width;
            int height;
        } IntRectangle_s;

        typedef struct VideoSourceConfiguration_s
        {
            std::string name;
            std::string token;
            std::string sourceToken;

            bool forcePersistence = true;
            int useCount;

            IntRectangle_s bounds;
        } VideoSourceConf_s;

        typedef struct AudioSourceConfiguration_s
        {
            std::string token;
            std::string name;
            std::string sourceToken;
        } AudioSourceConfiguration_s;

        enum AudioEncoding_e
        {
            AudioEncodingG711, // value="G711"
            AudioEncodingG726, // value="G726"
            AudioEncodingAAC,  // value="AAC"
        };

        typedef struct MulticastConfiguration_s
        {
            int port;
            int ttl;
            bool autoStart;
            IpAddress_s address;
        } MulticastConfiguration_s;

        typedef struct AudioEncoderConfiguration_s
        {
            std::string token;
            std::string name;
            int useCount;

            enum AudioEncoding_e encoding;
            int bitrate;
            int sampleRate;
            boost::shared_ptr<MulticastConfiguration_s> multicast;
        } AudioEncConf_s;

        typedef struct VideoAnalyticsConfiguration_s
        {
            std::string token;
            std::string name;
        } VideoAnalyticsConfiguration_s;

        typedef struct Vector2D_s
        {
            float x;
            float y;
            std::string space;
        } Vector2D_s;

        typedef struct Vector1D_s
        {
            float x;
            std::string space;
        } Vector1D_s;

        typedef struct PtzVector_s
        {
            boost::shared_ptr<Vector2D_s> panTilt;
            boost::shared_ptr<Vector1D_s> zoom;
        } PtzVector_s;

        typedef struct PtzConfiguration_s
        {
            std::string name;
            int useCount;
            std::string token;
            std::string nodeToken;
            std::string absPantTiltPosSpace;
            std::string absZoomPosSpace;
            std::string relativePanTiltTransSpace;
            std::string relativeZoomTransSpace;
            std::string continuousPanTiltVelocitySpace;
            std::string continuousZoomVelocitySpace;
            boost::shared_ptr<PtzVector_s> defaultPTZSpeed;
            std::string defaultPTZTimeout;
            bool forcePersistence;
        } PtzConfiguration_s;

        typedef struct MetadataConfiguration_s
        {
            std::string name;
            std::string token;
        } MetadataConfiguration_s;

        typedef struct AudioOutputConfiguration_s
        {
            std::string name;
            std::string token;
        } AudioOutputConfiguration_s;

        typedef struct AudioDecoderConfiguration_s
        {
            std::string name;
            std::string token;
        } AudioDecoderConfiguration_s;

        typedef struct ProfileExtension_s
        {
            boost::shared_ptr<AudioOutputConfiguration_s> audioOutputConfiguration;
            boost::shared_ptr<AudioDecoderConfiguration_s> audioDecoderConfiguration;
        } ProfileExtension_s;

        typedef struct Resolution_s
        {
            int width;
            int height;
        } Resolution_s;

        enum H264Profile_e
        {
            H264ProfileBaseline, // value="Baseline"
            H264ProfileMain,     // value="Main"
            H264ProfileExtended, // value="Extended"
            H264ProfileHigh,     // value="High"
        };

        enum Mpeg4Profile_e
        {
            Mpeg4ProfileSP,  // value="SP"
            Mpeg4ProfileASP, // value="ASP"
        };

        enum VideoEncoding_e
        {
            VideoEncodingJPEG,  // value="JPEG"
            VideoEncodingMPEG4, // value="MPEG4"
            VideoEncodingH264,  // value="H264"
        };

        typedef struct VideoRateControl_s
        {
            int frameRateLimit;
            int encodingInterval;
            int bitrateLimit;
        } VideoRateControl_s;

        typedef struct H264Configuration_s
        {
            int govLength;
            enum H264Profile_e h264Profile;
        } H264Configuration_s;

        typedef struct Mpeg4Configuration_s
        {
            int govLength;
            enum Mpeg4Profile_e mpeg4Profile;
        } Mpeg4Configuration_s;

        typedef struct VideoEncConf_s
        {
            std::string token;
            std::string name;

            int useCount;

            bool guaranteedFrameRate;
            enum VideoEncoding_e videoEncoding;

            Resolution_s resolution;
            float quality;
            boost::shared_ptr<VideoRateControl_s> rateControl;

            boost::shared_ptr<Mpeg4Configuration_s> mpeg4;

            boost::shared_ptr<H264Configuration_s> h264;

            boost::shared_ptr<MulticastConfiguration_s> multicast;
        } VideoEncConf_s;

        typedef struct VideoSource_s
        {
            std::string token;
        } VideoSource_s;

        enum StreamType_e
        {
            StreamTypeRtpUnicast,    // value="RTP-Unicast"
            tStreamTypeRtpMulticast, // value="RTP-Multicast"
        };

        enum TransportProtocol_e
        {
            TransportProtocolUDP,  // value="UDP"
            TransportProtocolTCP,  // value="TCP"
            TransportProtocolRTSP, // value="RTSP"
            TransportProtocolHTTP, // value="HTTP"
        };

        typedef struct GetStreamUri_s
        {
            enum StreamType_e type;
            enum TransportProtocol_e protocol;
            std::string token;
        } GetStreamUri_s;

        typedef struct StreamUri_s
        {
            std::string url;
        } StreamUri_s;

        typedef struct EncoderConfigurations_s
        {
            std::string confToken;
            std::string profileToken;
        } EncoderConfigurations_s;

        typedef struct VideoRateControl2_s
        {
            bool constantBitRate;
            float frameRateLimit;
            int bitrateLimit;
        } VideoRateControl2_s;

        typedef struct IntRange_s
        {
            int min;
            int max;
        } IntRange_s;

        typedef struct JpegOptions_s
        {
            std::vector<Resolution_s> resolutions;
            IntRange_s frameRateRange;
            IntRange_s encodingIntervalRange;
        } JpegOptions_s;

        typedef struct Mpeg4Options_s
        {
            std::vector<Resolution_s> resolutions;
            IntRange_s govLengthRange;
            IntRange_s frameRateRange;
            IntRange_s encodingIntervalRange;
            std::vector<enum Mpeg4Profile_e> mpeg4ProfilesSupported;
        } Mpeg4Options_s;

        typedef struct H264Options_s
        {
            std::vector<Resolution_s> resolutions;

            // Supported group of Video frames length. This value typically corresponds to the I-Frame distance.
            IntRange_s govLengthRange;
            // Supported frame rate in fps (frames per second).
            IntRange_s frameRateRange;
            /*Supported encoding interval range. The encoding interval corresponds to the number of frames devided by the encoded frames.
             An encoding interval value of "1" means that all frames are encoded. */
            IntRange_s encodingIntervalRange;

            std::vector<enum H264Profile_e> h264ProfilesSupported;

            IntRange_s bitrateRange;
        } H264Options_s;

        typedef struct H264Options2_s
        {
            IntRange_s bitrateRange;
        } H264Options2_s;

        typedef struct VideoEncOptsExtension_s
        {
            boost::shared_ptr<H264Options2_s> h264;
        } VideoEncOptsExtension_s;

        typedef struct VideoEncOpts_s
        {
            IntRange_s qualityRange;
            boost::shared_ptr<JpegOptions_s> jpeg;
            boost::shared_ptr<Mpeg4Options_s> mpeg4;
            boost::shared_ptr<H264Options_s> h264;
            boost::shared_ptr<VideoEncOptsExtension_s> extension;
            // bool guaranteedFrameRateSupported;
        } VideoEncOpts_s;

        typedef struct AudioEncoder2Configuration_s
        {
            std::string name;
            std::string token;
            std::string encoding;
            int useCount;
            int bitrate;
            int sampleRate;
            boost::shared_ptr<MulticastConfiguration_s> multicast;
        } AudioEncoder2Configuration_s;

        typedef struct Media2GetStreamUri_s
        {
            /*
                Defines the network protocol for streaming as defined by tr2:TransportProtocol
                Defined stream types are
                    RtspUnicast RTSP streaming RTP as UDP Unicast.
                    RtspMulticast RTSP streaming RTP as UDP Multicast.
                    RTSP RTSP streaming RTP over TCP.
                    RtspOverHttp Tunneling both the RTSP control channel and the RTP stream over HTTP or HTTPS.
            */
            std::string protocol;
            // The ProfileToken element indicates the media profile to use and will define the configuration of the content of the stream.
            std::string profileToken;
        } Media2GetStreamUri_s;

        typedef struct VideoEnc2Conf_s
        {
            /*
                Group of Video frames length. Determines typically the interval in which the I-Frames will be coded.
                An entry of 1 indicates I-Frames are continuously generated.
                An entry of 2 indicates that every 2nd image is an I-Frame, and 3 only every 3rd frame, etc. The frames in between are coded as P or B Frames.
            */
            int govLength;

            /*
                Number of internal references currently using this configuration.
                This informational parameter is read-only. Deprecated for Media2 Service.
            */
            int useCount;

            // Relative value for the video quantizers and the quality of the video. A high value within supported quality range means higher quality
            float quality;
            // User readable name. Length up to 64 characters.
            std::string name;
            // required attribute. Token that uniquely references this configuration. Length up to 64 characters.
            std::string token;
            // Video Media Subtype for the video format
            std::string encoding;
            std::string profile;

            // A value of true indicates that frame rate is a fixed value rather than an upper limit,
            // and that the video encoder shall prioritize frame rate over all other adaptable configuration values such as bitrate. Default is false.
            bool guaranteedFrameRate;

            // Configured video resolution
            Resolution_s resolution;
            // Optional element to configure rate control related parameters.
            boost::shared_ptr<VideoRateControl2_s> rateControl;

            // Defines the multicast settings that could be used for video streaming.
            boost::shared_ptr<MulticastConfiguration_s> multicast;
        } VideoEnc2Conf_s;

        typedef struct AudioEncoderConfigurationOption_s
        {
            enum AudioEncoding_e encoding;
            std::vector<int> bitrateList;
            std::vector<int> sampleRateList;
        } AudioEncoderConfigurationOption_s;

        typedef struct AudioEncoder2ConfigurationOption_s
        {
            std::string encoding;
            std::vector<int> bitrateList;
            std::vector<int> sampleRateList;
        } AudioEncoder2ConfigurationOption_s;

        typedef struct IntRectangleRange_s
        {
            IntRange_s xRange;
            IntRange_s yRange;
            IntRange_s widthRange;
            IntRange_s heightRange;
        } IntRectangleRange_s;

        typedef struct VideoSourceConfigurationOptions_s
        {
            IntRectangleRange_s boundsRange;
            std::vector<std::string> videoSourceTokensAvailable;
        } VideoSourceConfigurationOptions_s;

        typedef enum OSDType_e
        {
            OSDTypeText,     // value="Text"
            OSDTypeImage,    // value="Image"
            OSDTypeExtended, // value="Extended"
        } OsdType_e;

        typedef struct Position_s
        {
            float x;
            float y;
        } Position_s;

        typedef struct OsdPosConfiguration_s
        {
            std::string type;
            std::vector<Position_s> pos;
        } OsdPosConfiguration_s;

        typedef struct OsdColor_s
        {
            int transparent = -1;
            float x;
            float y;
            float z;
            std::string colorspace;
        } OsdColor_s;

        typedef struct OsdTextConfiguration_s
        {
            std::string type;
            std::string dateFormat;
            std::string timeFormat;
            std::string plainText;
            int fontSize = -1;
            boost::shared_ptr<OsdColor_s> fontColor;
            boost::shared_ptr<OsdColor_s> backgroundColor;

            bool isPersistentText = false;
        } OsdTextConfiguration_s;

        typedef struct OsdImgConfiguration_s
        {
            std::string imgPath;
        } OsdImgConfiguration_s;

        typedef struct OsdConfiguration_s
        {
            std::string token;
            std::string vSourceConfToken;
            OSDType_e type;
            OsdPosConfiguration_s position;
            boost::shared_ptr<OsdTextConfiguration_s> textString;
            boost::shared_ptr<OsdImgConfiguration_s> image;
        } OsdConfiguration_s;

        typedef struct MaximumNumberOfOsds_s
        {
            int total;
            int image = -1;
            int plainText = -1;
            int date = -1;
            int time = -1;
            int dateAndTime = -1;
        } MaximumNumberOfOsds_s;

        typedef struct Color_s
        {
            float x;
            float y;
            float z;
            std::string colorspace;
        } Color_s;

        typedef struct FloatRange_s
        {
            float min;
            float max;
        } FloatRange_s;

        typedef struct ColorspaceRange_s
        {
            FloatRange_s x;
            FloatRange_s y;
            FloatRange_s z;
            std::string colorspace;
        } ColorspaceRange_s;

        typedef struct ColorOptions_s
        {
            std::vector<Color_s> colorList;
            std::vector<ColorspaceRange_s> colorspaceRange;
        } ColorOptions_s;

        typedef struct OsdColorOptions_s
        {
            boost::shared_ptr<ColorOptions_s> color;
            boost::shared_ptr<IntRange_s> transparent;
        } OsdColorOptions_s;

        typedef struct OsdTextOptions_s
        {
            std::vector<std::string> types;
            boost::shared_ptr<IntRange_s> fontSizeRange;
            std::vector<std::string> dateFormat;
            std::vector<std::string> timeFormat;
            boost::shared_ptr<OsdColorOptions_s> fontColor;
            boost::shared_ptr<OsdColorOptions_s> backgroundColor;
        } OsdTextOptions_s;

        typedef struct OsdImgOptions_s
        {
            std::vector<std::string> imagePath;
            std::string formatsSupported;
            int maxSize;
            int maxWidth;
            int maxHeight;
        } OsdImgOptions_s;

        typedef struct OsdConfigurationOptions_s
        {
            MaximumNumberOfOsds_s maximumNumberOfOSDs;
            std::vector<OsdType_e> types;
            std::vector<std::string> positionOptions;
            boost::shared_ptr<OsdTextOptions_s> textOption;
            boost::shared_ptr<OsdImgOptions_s> imageOption;
        } OsdConfigurationOptions_s;

        typedef struct Mask_s
        {
            // If set the mask will cover the image, otherwise it will be fully transparent.
            bool enabled;
            // Token of the mask.
            std::string token;
            // Token of the VideoSourceConfiguration the Mask is associated with.
            std::string confToken;
            // Geometric representation of the mask area.
            std::vector<Position_s> polygon;

            /*
                Type of masking as defined by tr2:MaskType:
                Color - The masked area is colored with color defined by the Color field.
                Pixelated - The masked area is filled in mosaic style to hide details.
                Blurred - The masked area is low pass filtered to hide details.
            */
            std::string type;
            // Color of the masked area.
            boost::shared_ptr<Color_s> color;
        } Mask_s;

        typedef struct MaskOptions_s
        {
            int maxMasks;
            int maxPoints;
            std::vector<std::string> types;
            ColorOptions_s color;
            bool rectangleOnly;
            bool singleColorOnly;
        } MaskOptions_s;

        typedef struct VideoEnc2CfgOpts_s
        {
            std::string encoding;
            FloatRange_s qualityRange;
            std::vector<Resolution_s> resolutions;
            IntRange_s bitrateRange;
            std::vector<int> govLengthRange;
            std::vector<float> frameRatesSupported;
            std::vector<std::string> profilesSupported;
            bool constantBitRateSupported;
            // bool guaranteedFrameRateSupported;
        } VideoEnc2CfgOpts_s;

        typedef struct PtzPreset_s
        {
            std::string name;
            boost::shared_ptr<PtzVector_s> ptzPosition;
            std::string token;
        } PtzPreset_s;

        typedef struct SetPreset_s
        {
            // A reference to the MediaProfile where the operation should take place.
            std::string profileToken;
            // A requested preset name.
            std::string presetName;
            // A requested preset token.
            std::string presetToken;
        } SetPreset_s;

        typedef struct GotoPreset_s
        {
            std::string profileToken;
            std::string presetToken;
            boost::shared_ptr<PtzVector_s> speed;
        } GotoPreset_s;

        typedef struct GotoHomePosition_s
        {
            std::string profileToken;
            boost::shared_ptr<PtzVector_s> speed;
        } GotoHomePosition_s;

        enum PtzPresetTourState_e
        {
            PTZPresetTourStateIdle,     ///< xs:string value="Idle"
            PTZPresetTourStateTouring,  ///< xs:string value="Touring"
            PTZPresetTourStatePaused,   ///< xs:string value="Paused"
            PTZPresetTourStateExtended, ///< xs:string value="Extended"
        };

        typedef struct PtzPresetTourPresetDetail_s
        {
            std::string presetToken;
            bool home;
            boost::shared_ptr<PtzVector_s> ptzPosition;
        } PtzPresetTourPresetDetail_s;

        typedef struct PtzPresetTourSpot_s
        {
            PtzPresetTourPresetDetail_s presetDetail;
            boost::shared_ptr<PtzVector_s> speed;
            std::string stayTime;
        } PtzPresetTourSpot_s;

        typedef struct PtzPresetTourStatus_s
        {
            /** Required element 'tt:State' */
            enum PtzPresetTourState_e state;
            /** Optional element 'tt:CurrentTourSpot' */
            boost::shared_ptr<PtzPresetTourSpot_s> currentTourSpot;
        } PtzPresetTourStatus_s;

        enum PTZPresetTourDirection_e
        {
            PTZPresetTourDirectionInvalid,
            PTZPresetTourDirectionForward,  // value="Forward"
            PTZPresetTourDirectionBackward, // value="Backward"
            PTZPresetTourDirectionExtended  // value="Extended"
        };

        typedef struct PtzPresetTourStartingCondition_s
        {
            int recurringTime;
            std::string recurringDuration;
            enum PTZPresetTourDirection_e direction;
            bool randomPresetOrder;
        } PtzPresetTourStartingCondition_s;

        typedef struct PresetTour_s
        {
            std::string name;
            PtzPresetTourStatus_s status;
            bool autoStart;
            PtzPresetTourStartingCondition_s startingCondition;
            std::vector<PtzPresetTourSpot_s> tourSpot;
            std::string token;
        } PresetTour_s;

        typedef struct RemovePresetTour_s
        {
            std::string profileToken;
            std::string presetTourToken;
        } RemovePresetTour_s;

        typedef struct SendAuxiliaryCommand_s
        {
            std::string profileToken;
            std::string auxiliaryData;
        } SendAuxiliaryCommand_s;

        enum PtzPresetTourOperation_e
        {
            PTZPresetTourOperationStart,    // value="Start"
            PTZPresetTourOperationStop,     // value="Stop"
            PTZPresetTourOperationPause,    // value="Pause"
            PTZPresetTourOperationExtended, // value="Extended"
        };

        typedef struct OperatePresetTour_s
        {
            std::string profileToken;
            std::string presetTourToken;
            enum PtzPresetTourOperation_e operation;
        } OperatePresetTour_s;

        typedef struct ModifyPresetTour_s
        {
            std::string profileToken;
            PresetTour_s presetTour;
        } ModifyPresetTour_s;

        typedef struct ContinuousMove_s
        {
            std::string profileToken;
            PtzVector_s velocity;
            int timeout;
        } ContinuousMove_s;

        typedef struct RelativeMove_s
        {
            std::string profileToken;
            PtzVector_s translation;
            boost::shared_ptr<PtzVector_s> speed;
        } RelativeMove_s;

        typedef enum BacklightCompensationMode_e
        {
            BacklightCompensationModeOFF = 0,
            BacklightCompensationModeON = 1
        } BacklightCompensationMode_e;

        typedef struct BacklightCompensation20_s
        {
            /** Required element 'tt:Mode'*/
            BacklightCompensationMode_e mode;
            /** Optional element 'tt:Level'*/
            float level;
        } BacklightCompensation20_s;

        typedef enum ExposureMode_e
        {
            ExposureModeAUTO = 0,
            ExposureModeMANUAL = 1
        } ExposureMode_e;

        typedef enum ExposurePriority_e
        {
            ExposurePriorityInvalid = -1,
            ExposurePriorityLowNoise = 0,
            ExposurePriorityFrameRate = 1
        } ExposurePriority_e;

        typedef struct Rectangle_s
        {
            float bottom;
            float top;
            float right;
            float left;
        } Rectangle_s;

        typedef struct Exposure20_s
        {
            ExposureMode_e mode;
            ExposurePriority_e priority;
            boost::shared_ptr<Rectangle_s> window;
            float minExposureTime;
            float maxExposureTime;
            float minGain;
            float maxGain;
            float minIris;
            float maxIris;
            float exposureTime;
            float gain;
            float iris;
        } Exposure20_s;

        typedef enum AutoFocusMode_e
        {
            AutoFocusModeAUTO = 0,
            AutoFocusModeMANUAL = 1
        } AutoFocusMode_e;

        typedef struct FocusConfiguration20_s
        {
            AutoFocusMode_e autoFocusMode;
            float defaultSpeed;
            float nearLimit;
            float farLimit;
            std::string afMode;
        } FocusConfiguration20_s;

        typedef enum IrCutFilterMode_e
        {
            IrCutFilterModeInvalid = -1,
            IrCutFilterModeON = 0,
            IrCutFilterModeOFF = 1,
            IrCutFilterModeAUTO = 2
        } IrCutFilterMode_e;

        typedef enum WideDynamicMode_e
        {
            WideDynamicModeOFF = 0,
            WideDynamicModeON = 1
        } WideDynamicMode_e;

        typedef struct WideDynamicRange20_s
        {
            WideDynamicMode_e mode;
            float level;
        } WideDynamicRange20_s;

        typedef enum WhiteBalanceMode_e
        {
            WhiteBalanceModeAUTO = 0,
            WhiteBalanceModeMANUAL = 1
        } WhiteBalanceMode_e;

        typedef struct WhiteBalance20_s
        {
            WhiteBalanceMode_e mode;
            float crGain;
            float cbGain;
        } WhiteBalance20_s;

        typedef struct ImagingSettings20_s
        {
            boost::shared_ptr<BacklightCompensation20_s> backlightCompensation;
            float brightness;
            float colorSaturation;
            float contrast;
            boost::shared_ptr<Exposure20_s> exposure;
            boost::shared_ptr<FocusConfiguration20_s> focus;
            IrCutFilterMode_e irCutFilter;
            float sharpness;
            boost::shared_ptr<WideDynamicRange20_s> wideDynamicRange;
            boost::shared_ptr<WhiteBalance20_s> whiteBalance;
        } ImagingSettings20_s;

        typedef struct AbsoluteFocusOptions_s
        {
            FloatRange_s position;
            boost::shared_ptr<FloatRange_s> speed;
        } AbsoluteFocusOptions_s;

        typedef struct RelativeFocusOptions20_s
        {
            FloatRange_s distance;
            boost::shared_ptr<FloatRange_s> speed;
        } RelativeFocusOptions20_s;

        typedef struct ContinuousFocusOptions_s
        {
            FloatRange_s speed;
        } ContinuousFocusOptions_s;

        typedef struct MoveOptions20_s
        {
            boost::shared_ptr<AbsoluteFocusOptions_s> absolute;
            boost::shared_ptr<RelativeFocusOptions20_s> relative;
            boost::shared_ptr<ContinuousFocusOptions_s> continuous;
        } MoveOptions20_s;

        typedef struct BacklightCompensationOptions20_s
        {
            std::vector<BacklightCompensationMode_e> mode;
            boost::shared_ptr<FloatRange_s> level;
        } BacklightCompensationOptions20_s;

        typedef struct ExposureOptions20_s
        {
            std::vector<ExposureMode_e> mode;
            std::vector<ExposurePriority_e> priority;
            boost::shared_ptr<FloatRange_s> minExposureTime;
            boost::shared_ptr<FloatRange_s> maxExposureTime;
            boost::shared_ptr<FloatRange_s> minGain;
            boost::shared_ptr<FloatRange_s> maxGain;
            boost::shared_ptr<FloatRange_s> minIris;
            boost::shared_ptr<FloatRange_s> maxIris;
            boost::shared_ptr<FloatRange_s> exposureTime;
            boost::shared_ptr<FloatRange_s> gain;
            boost::shared_ptr<FloatRange_s> iris;
        } ExposureOptions20_s;

        typedef struct FocusOptions20_s
        {
            std::vector<AutoFocusMode_e> autoFocusModes;
            boost::shared_ptr<FloatRange_s> defaultSpeed;
            boost::shared_ptr<FloatRange_s> nearLimit;
            boost::shared_ptr<FloatRange_s> farLimit;
        } FocusOptions20_s;

        typedef struct WideDynamicRangeOptions20_s
        {
            std::vector<WideDynamicMode_e> mode;
            boost::shared_ptr<FloatRange_s> level;
        } WideDynamicRangeOptions20_s;

        typedef struct WhiteBalanceOptions20_s
        {
            std::vector<WhiteBalanceMode_e> mode;
            boost::shared_ptr<FloatRange_s> yrGain;
            boost::shared_ptr<FloatRange_s> ybGain;
        } WhiteBalanceOptions20_s;

        typedef struct ImagingOptions20_s
        {
            boost::shared_ptr<BacklightCompensationOptions20_s> backlightCompensation;
            boost::shared_ptr<FloatRange_s> brightness;
            boost::shared_ptr<FloatRange_s> colorSaturation;
            boost::shared_ptr<FloatRange_s> contrast;
            boost::shared_ptr<ExposureOptions20_s> exposure;
            boost::shared_ptr<FocusOptions20_s> focus;
            std::vector<IrCutFilterMode_e> irCutFilterModes;
            boost::shared_ptr<FloatRange_s> sharpness;
            boost::shared_ptr<WideDynamicRangeOptions20_s> wideDynamicRange;
            boost::shared_ptr<WhiteBalanceOptions20_s> whiteBalance;
        } ImagingOptions20_s;

        typedef struct AbsoluteFocus_s
        {
            float position;
            float speed;
        } AbsoluteFocus_s;

        typedef struct RelativeFocus_s
        {
            float distance;
            float speed;
        } RelativeFocus_s;

        typedef struct ContinuousFocus_s
        {
            float speed;
        } ContinuousFocus_s;

        typedef struct FocusMove_s
        {
            boost::shared_ptr<AbsoluteFocus_s> absolute;
            boost::shared_ptr<RelativeFocus_s> relative;
            boost::shared_ptr<ContinuousFocus_s> continuous;
        } FocusMove_s;

        typedef struct TimgMove_s
        {
            std::string videoSourceToken;
            FocusMove_s focus;
        } TimgMove_s;

        typedef struct AbsoluteMove_s
        {
            std::string profileToken;
            PtzVector_s position;
            boost::shared_ptr<PtzVector_s> speed;
        } AbsoluteMove_s;

        typedef struct PTZNode_s
        {
            std::string token;
            std::string name;
            int maxNumberOfPresets;
            bool homeSupported;
            std::vector<std::string> auxiliaryCommands;
        } PTZNode_s;

        typedef struct ItemListSimpleItem_s
        {
            std::string name;
            std::string value;
            unsigned char ActiveCells[256] = {0};
        } ItemListSimpleItem_s;

        typedef struct ItemListElementItem_s
        {
            std::string name;
            int columns;
            int rows;
        } ItemListElementItem_s;

        typedef struct ItemList_s
        {
            std::vector<ItemListSimpleItem_s> simpleItem;
            std::vector<ItemListElementItem_s> elementItem;
        } ItemList_s;

        typedef struct Config_s
        {
            int columns;
            int rows;

            ItemList_s parameters;
            std::string name;
            std::string type;
        } Config_s;

        typedef struct ItemListDescriSimpleItem_s
        {
            std::string name;
            std::string type;
        } ItemListDescriSimpleItem_s;

        typedef struct ItemListDescriElementItem_s
        {
            /** Required attribute 'Name' */
            std::string name;
            /** Required attribute 'Type'  */
            std::string type;
        } ItemListDescriElementItem_s;

        typedef struct ItemListDescription_s
        {
            std::vector<ItemListDescriSimpleItem_s> simpleItem;
            std::vector<ItemListDescriElementItem_s> elementItem;
        } ItemListDescription_s;

        typedef struct ConfigDescriptionMessages_s
        {
            /** Optional element 'tt:Source' */
            boost::shared_ptr<ItemListDescription_s> source;
            /** Optional element 'tt:Key' */
            boost::shared_ptr<ItemListDescription_s> key;
            /** Optional element 'tt:Data' */
            boost::shared_ptr<ItemListDescription_s> data;
            /** Optional attribute 'IsProperty' */
            bool isProperty;
            /** Required element 'tt:ParentTopic' */
            std::string parentTopic;
        } ConfigDescriptionMessages_s;

        typedef struct ConfigDescription_s
        {
            ItemListDescription_s parameters;
            std::vector<ConfigDescriptionMessages_s> messages;
            std::string name;
            bool fixed;
            std::string maxInstances;
        } ConfigDescription_s;

        typedef struct SupportedRules_s
        {
            std::vector<std::string> ruleContentSchemaLocation;
            std::vector<ConfigDescription_s> ruleDescription;
            int limit;
        } SupportedRules_s;

        typedef struct GetEventPropertiesResponse_s
        {
            std::vector<std::string> topicNamespaceLocation;
            bool fixedTopicSet;
            std::vector<std::string> topicExpressionDialect;
            std::vector<std::string> messageContentFilterDialect;
            std::vector<std::string> producerPropertiesFilterDialect;
            std::vector<std::string> messageContentSchemaLocation;
        } GetEventPropertiesResponse_s;

        typedef struct Profile_s
        {
            bool fixed;
            std::string name;
            std::string token;

            boost::shared_ptr<VideoSourceConf_s> vSrcConf;
            boost::shared_ptr<AudioSourceConfiguration_s> aSrcConf;
            boost::shared_ptr<VideoEncConf_s> vEncConf;
            boost::shared_ptr<VideoEnc2Conf_s> vEnc2Conf;
            boost::shared_ptr<AudioEncConf_s> aEncConf;
            boost::shared_ptr<VideoAnalyticsConfiguration_s> vAnalConf;
            boost::shared_ptr<PtzConfiguration_s> ptzConfiguration;
            boost::shared_ptr<MetadataConfiguration_s> metadataConfiguration;
            boost::shared_ptr<ProfileExtension_s> profileExtension;
        } Profile_s;

        typedef struct CreatePullPointSubscriptionResponse_s
        {
            std::string address;
            time_t currentTime;
            time_t terminationTime;
        } PullPointSubscriptionInfo_s;

        typedef struct PullMessages_s
        {
            int64_t timeout;
            int messageLimit;
        } PullMessages_s;

        typedef struct TopicExpressionType_s
        {
            std::string any;
            /** Required attribute 'Dialect' */
            std::string dialect;
        } TopicExpressionType_s;

        typedef struct NotificationMessageHolderType_s
        {
            boost::shared_ptr<TopicExpressionType_s> topic;
            std::string message;
        } NotificationMessageHolderType_s;

        typedef struct PullMessagesResponse_s
        {
            time_t currentTime;
            time_t terminationTime;
            std::vector<NotificationMessageHolderType_s> notificationMessage;
        } PullMessagesResponse_s;

        typedef struct HttpInfo_s
        {
            std::string ip;
            std::string path;
            unsigned int port;
        } HttpInfo_s;

        typedef void(GetAlramMsg)(const char *msg, int msg_size, const char *srcipaddr, const int srcport, void *puserptr);
        typedef struct EventPush_s
        {
            void *puser;
            GetAlramMsg *Alarmfun;
        } EventPush_s;

        typedef struct DevInfo_s
        {
            std::string user;
            std::string passwd;
            std::string ip;
            unsigned int port;
            bool https;
            int timeout;
            std::string path;
            bool wsse_auth = false;
            time_t timeDiff;

            Capabilities_s capabilities;
            // DeviceServiceCapabilities_s devSerCap;

            std::vector<Profile_s> profiles;
            std::vector<VideoSource_s> videoSources;
        } DevInfo_s;

        typedef struct OnvifParm_s
        {
            HttpDataCbType callback;
            void *parm{nullptr};
            void *arg{nullptr};
            unsigned int profileIndex;
            std::string contentType;
            std::string filePath;
            int timeout = 0;
        } OnvifParm_s;
    }
}
#endif