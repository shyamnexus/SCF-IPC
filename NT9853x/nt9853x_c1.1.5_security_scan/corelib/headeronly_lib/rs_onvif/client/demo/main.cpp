#include "onvif_client.h"
#include "http_session.h"
#include "udp_multicast.h"
#include "generate_xml.h"
#include "parse_xml.h"
// #include "event_server.h"

#include <future>
#include <mutex>
#include <atomic>

#define ONVIF_CLIENT_PRINT (std::cerr << "[main][" << __FUNCTION__ << "][" << __LINE__ << "] ")

#define FUTURE
static std::string NetworkProtocolToString(onvif::client::NetworkProtocolType_e networkProtocolType)
{
    if (networkProtocolType == onvif::client::NetworkProtocolTypeHTTP)
    {
        return "HTTP";
    }
    else if (networkProtocolType == onvif::client::NetworkProtocolTypeHTTPS)
    {
        return "HTTPS";
    }
    else
    {
        return "RTSP";
    }
}

static std::string EnumVideoEncodingToString(onvif::client::VideoEncoding_e encoding)
{
    if (encoding == onvif::client::VideoEncodingJPEG)
    {
        return "JPEG";
    }
    else if (encoding == onvif::client::VideoEncodingMPEG4)
    {
        return "MPEG4";
    }
    else
    {
        return "H264";
    }
}

static std::string EnumOSDTypeToString(onvif::client::OSDType_e type)
{
    if (type == onvif::client::OSDTypeText)
    {
        return "Text";
    }
    else if (type == onvif::client::OSDTypeImage)
    {
        return "Image";
    }
    else
    {
        return "Extended";
    }
}

static std::string EnumIpTypeToString(onvif::client::IpType_e type)
{
    if (type == onvif::client::IPTypeIPv4)
    {
        return "IPv4";
    }
    else
    {
        return "IPv6";
    }
}

void PrintProtocols(std::vector<onvif::client::NetworkProtocol_s> networkProtocols)
{
    for (std::size_t i = 0; i < networkProtocols.size(); i++)
    {
        /* code */
        ONVIF_CLIENT_PRINT << NetworkProtocolToString(networkProtocols[i].name) << " " << std::boolalpha << networkProtocols[i].enabled << " ";
        for (std::size_t j = 0; j < networkProtocols[i].port.size(); j++)
        {
            std::cout << networkProtocols[i].port[j];
        }
        std::cout << std::endl;
    }
}

void PrintVideoEncConf(onvif::client::VideoEncConf_s videoEnc)
{
    ONVIF_CLIENT_PRINT << "token : " << videoEnc.token << " name : " << videoEnc.name << " encoder : " << EnumVideoEncodingToString(videoEnc.videoEncoding);
    std::cout << " resolution : " << videoEnc.resolution.height << ":" << videoEnc.resolution.width << std::endl;
}

void PrintVideoOptions(onvif::client::VideoEncOpts_s op)
{
    std::cerr << "op.qualityRange : " << op.qualityRange.max << " " << op.qualityRange.min << std::endl;

    if (op.h264 != nullptr)
    {
        for (std::size_t i = 0; i < op.h264->resolutions.size(); i++)
        {
            std::cerr << "resolutions" << i << " : " << op.h264->resolutions[i].width << " " << op.h264->resolutions[i].height << std::endl;
        }

        std::cerr << "govLengthRange : " << op.h264->govLengthRange.max << " " << op.h264->govLengthRange.min << std::endl;
        std::cerr << "frameRateRange : " << op.h264->frameRateRange.max << " " << op.h264->frameRateRange.min << std::endl;
        std::cerr << "encodingIntervalRange : " << op.h264->encodingIntervalRange.max << " " << op.h264->encodingIntervalRange.min << std::endl;
    }
}

void PrintOsds(std::vector<onvif::client::OsdConfiguration_s> osdVec)
{
    for (std::size_t i = 0; i < osdVec.size(); i++)
    {
        ONVIF_CLIENT_PRINT << "token : " << osdVec[i].token << ", sourceToken : " << osdVec[i].vSourceConfToken << ", type : " << EnumOSDTypeToString(osdVec[i].type);
        if (osdVec[i].textString != nullptr)
        {
            std::cout << ", type : " << osdVec[i].textString->type << ", dateFormat : " << osdVec[i].textString->dateFormat;
            std::cout << ", timeFormat : " << osdVec[i].textString->timeFormat << ", plainText : " << osdVec[i].textString->plainText;
        }
        std::cout << std::endl;
    }
}

void PrintOsdOp(onvif::client::OsdConfigurationOptions_s op)
{
    for (std::size_t i = 0; i < op.types.size(); i++)
    {
        ONVIF_CLIENT_PRINT << "osd type : " << EnumOSDTypeToString(op.types[i]);
    }

    if (op.textOption != nullptr)
    {
        std::cout << " dateFormat : ";
        for (std::size_t i = 0; i < op.textOption->dateFormat.size(); i++)
        {
            std::cout << op.textOption->dateFormat[i] << " ";
        }

        std::cout << " ,timeFormat : ";
        for (std::size_t i = 0; i < op.textOption->timeFormat.size(); i++)
        {
            std::cout << op.textOption->timeFormat[i] << " ";
        }
    }

    std::cout << std::endl;
}

// ץͼ
void OnvifGetSnapShot(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    if (statusCode == 200)
    {
        // ץͼ����
        std::ofstream ofs;                   // ����������
        ofs.open("text.jpg", std::ios::out); // ��д�ķ�ʽ���ļ�
        ofs << body << std::endl;            // д��
        ofs.close();
        ONVIF_CLIENT_PRINT << "success " << std::endl;
    }
    else
    {
        ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
    }
}

void OnvifSetWsseSystemDateAndTime(onvif::client::DevInfo_s *dev, onvif::client::SystemDateTime_s sysTime)
{
    if (dev == nullptr)
    {
        return;
    }

    if (sysTime.utcDateTime == nullptr)
    {
        return;
    }
    struct tm _tm;
    time_t now;
    time(&now);
    time_t localTime = mktime(gmtime(&now));
    time_t deviceTime;

    _tm.tm_year = sysTime.utcDateTime->date.year - 1900;
    _tm.tm_mon = sysTime.utcDateTime->date.month - 1;
    _tm.tm_mday = sysTime.utcDateTime->date.day;
    _tm.tm_hour = sysTime.utcDateTime->time.hour;
    _tm.tm_min = sysTime.utcDateTime->time.minute;
    _tm.tm_sec = sysTime.utcDateTime->time.second;
    deviceTime = mktime(&_tm);
    std::cout << "localtime : " << ctime(&localTime) << std::endl;
    std::cout << "deviceTime : " << ctime(&deviceTime) << std::endl;
    dev->timeDiff = localTime - deviceTime;
}

// ��ȡϵͳ����ʱ��
void OnvifGetSystemDateAndTime(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
        onvif::client::SystemDateTime_s sysTime;
        if (onvif::client::ParseGetSystemDateAndTimeXml(body, &sysTime) != 0)
        {
            ret = false;
            break;
        }

        onvif::client::DevInfo_s *dev = (onvif::client::DevInfo_s *)parm;
        OnvifSetWsseSystemDateAndTime(dev, sysTime);

        ONVIF_CLIENT_PRINT << "success " << std::endl;
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡ�豸��Ϣ��������һЩ��Ϣ
void OnvifGetDeviceInformation(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::DeviceInformation_s *devInfo = (onvif::client::DeviceInformation_s *)parm;
        onvif::client::ParseGetDeviceInformationXml(body, devInfo);
        ONVIF_CLIENT_PRINT << "success " << std::endl;
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡЭ����Ϣ������HTTP�˿ڡ�RTSP�˿ڡ�HTTPS�˿ڣ����д˶˿��Ƿ���Է��ʵ���Ϣ
void OnvifGetNetworkProtocols(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
        std::vector<onvif::client::NetworkProtocol_s> networkProtocols;
        onvif::client::ParseGetNetworkProtocolsXml(body, &networkProtocols);
        // PrintProtocols(networkProtocols);
        ONVIF_CLIENT_PRINT << "success " << std::endl;
    } while (0);

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡDNS��Ϣ
void OnvifGetDNS(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
        onvif::client::DnsInformation_s dnsInfo;
        if (onvif::client::ParseGetDnsXml(body, &dnsInfo) != PARSEXML_SUCCESS)
        {
            ret = false;
            break;
        }

        std::cout << "fromDhcp : " << std::boolalpha << dnsInfo.fromDhcp << std::endl;
        for (std::size_t i = 0; i < dnsInfo.searchDomain.size(); i++)
        {
            std::cout << "searchDomain : " << dnsInfo.searchDomain[i] << std::endl;
        }
        for (std::size_t i = 0; i < dnsInfo.dnsFromDhcp.size(); i++)
        {
            std::cout << "dnsFromDhcp , type : " << EnumIpTypeToString(dnsInfo.dnsFromDhcp[i].type);
            std::cout << ", ipv4 : " << dnsInfo.dnsFromDhcp[i].ipv4Address << " , ipv6 : " << dnsInfo.dnsFromDhcp[i].ipv6Address << std::endl;
        }
        for (std::size_t i = 0; i < dnsInfo.dnsManual.size(); i++)
        {
            std::cout << "dnsManual , type : " << EnumIpTypeToString(dnsInfo.dnsManual[i].type);
            std::cout << ",ipv4 : " << dnsInfo.dnsManual[i].ipv4Address << " , ipv6 : " << dnsInfo.dnsManual[i].ipv6Address << std::endl;
        }

        ONVIF_CLIENT_PRINT << "success " << std::endl;
    } while (0);

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

void OnvifGetNetworkDefaultGateway(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
    } while (0);

    ONVIF_CLIENT_PRINT << "unlock success " << std::endl;
#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }

#endif
}

// ��ȡ����ӿ���Ϣ���õ�������IP��DHCP����Ϣ
void OnvifGetNetworkInterfaces(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
        std::vector<onvif::client::NetworkInterface_s> netInfo;
        if (onvif::client::ParseGetNetworkInterfacesXml(body, &netInfo) != PARSEXML_SUCCESS)
        {
            ret = false;
            break;
        }
        break;
        for (std::size_t i = 0; i < netInfo.size(); i++)
        {
            ONVIF_CLIENT_PRINT << "token : " << netInfo[i].token << std::boolalpha << ", Enabled " << netInfo[i].enabled << std::endl;
            if (netInfo[i].info != nullptr)
            {
                std::cout << "name : " << netInfo[i].info->name << " hwAddress:" << netInfo[i].info->hwAddress << " mtu:" << netInfo[i].info->mtu << std::endl;
            }

            if (netInfo[i].link != nullptr)
            {
                std::cout << "interfaceType : " << netInfo[i].link->interfaceType << std::endl;
            }

            if (netInfo[i].iPv4 != nullptr && netInfo[i].iPv4->enabled)
            {
                std::cout << "ipv4 true " << std::endl;

                if (netInfo[i].iPv4->config.linkLocal != nullptr)
                {
                    std::cout << " linkLocal address : " << netInfo[i].iPv4->config.linkLocal->address << " prefixLength : " << netInfo[i].iPv4->config.linkLocal->prefixLength;
                }

                // ��dhcp
                if (netInfo[i].iPv4->config.dhcp)
                {
                    if (netInfo[i].iPv4->config.fromDHCP != nullptr)
                    {
                        std::cout << " fromDHCP address : " << netInfo[i].iPv4->config.fromDHCP->address << " prefixLength : " << netInfo[i].iPv4->config.fromDHCP->prefixLength;
                    }
                }
                else
                {
                    for (std::size_t j = 0; j < netInfo[i].iPv4->config.manual.size(); j++)
                    {
                        std::cout << " manual address : " << netInfo[i].iPv4->config.manual[j].address << " prefixLength : " << netInfo[i].iPv4->config.manual[j].prefixLength;
                    }
                }
            }
        }
        std::cout << std::endl;

        ONVIF_CLIENT_PRINT << "success " << std::endl;
    } while (0);

    ONVIF_CLIENT_PRINT << "unlock success " << std::endl;
#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ����������
void OnvifGetCapabilities(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
        onvif::client::DevInfo_s *dev = (onvif::client::DevInfo_s *)parm;
        onvif::client::ParseGetCapabilitiesXml(body, &(dev->capabilities));

        if (dev->capabilities.analytics != nullptr)
        {
            ONVIF_CLIENT_PRINT << " " << dev->capabilities.analytics->ruleSupport << std::endl;
        }
        else
        {
            ONVIF_CLIENT_PRINT << "analytics is null " << std::endl;
        }
        ONVIF_CLIENT_PRINT << "success " << std::endl;
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
    promiseObj->set_value(ret);
#endif
}

// ��ȡdeviceģ��������
void OnvifGetDeviceServiceCapabilities(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::DevInfo_s *dev = (onvif::client::DevInfo_s *)parm;
        onvif::client::ParseGetDeviceServiceCapabilitiesXml(body, &(dev->devSerCap));
        // �ӽ���п��Եõ��豸�Ƿ�֧��digest��֤��ʽ��������봫dev�����Խ����ͨ��promise֪ͨ
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
    promiseObj->set_value(ret);
#endif
}

// ��ȡprofiles
void OnvifGetMediaProfiles(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::DevInfo_s *dev = (onvif::client::DevInfo_s *)parm;
        onvif::client::ParseGetMediaProfilesXml(body, &(dev->profiles));
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
    promiseObj->set_value(ret);
#endif
}

// ��ȡ��Ƶ����Դ��Ϣ
void OnvifGetVideoSources(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::DevInfo_s *dev = (onvif::client::DevInfo_s *)parm;
        onvif::client::ParseGetVideoSourcesXml(body, &(dev->videoSources));
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
    promiseObj->set_value(ret);
#endif
}

// ��ȡ��Ƶ���������Ϣ
void OnvifGetMediaVideoEncOptns(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::VideoEncOpts_s *op = (onvif::client::VideoEncOpts_s *)parm;
        onvif::client::ParseGetMediaVideoEncOptnsXml(body, op);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
    promiseObj->set_value(ret);
#endif
}

// ��ȡ����ͨ����Ƶ������Ϣ
void OnvifGetMediaVideoEncoderConfigurations(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::vector<onvif::client::VideoEncConf_s> *vec = (std::vector<onvif::client::VideoEncConf_s> *)parm;
        onvif::client::ParseGetMediaVideoEncoderConfigurationsXml(body, vec);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡָ��ͨ���ı���������Ϣ
void OnvifGetMediaVideoEncoderConfiguration(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::VideoEncConf_s *videoEnc = (onvif::client::VideoEncConf_s *)parm;
        onvif::client::ParseGetMediaVideoEncoderConfigurationXml(body, videoEnc);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡ��Ƶ������巶Χ
void OnvifGetMediaAudioEncConfOptions(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::vector<onvif::client::AudioEncoderConfigurationOption_s> *vec = (std::vector<onvif::client::AudioEncoderConfigurationOption_s> *)parm;
        onvif::client::ParseGetMediaAudioEncoderConfigurationOptionsXml(body, vec);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡOSD���巶Χ
void OnvifGetOSDOptions(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::OsdConfigurationOptions_s *op = (onvif::client::OsdConfigurationOptions_s *)parm;
        onvif::client::ParseGetOSDOptionsXml(body, op);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡOSD��Ϣ
void OnvifGetOSDs(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::vector<onvif::client::OsdConfiguration_s> *vec = (std::vector<onvif::client::OsdConfiguration_s> *)parm;
        onvif::client::ParseGetOSDsXml(body, vec);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡ����URI
void OnvifGetMediaStreamUri(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::string url;
        onvif::client::ParseGetMediaStreamUriXml(body, &url);

        ONVIF_CLIENT_PRINT << " url : " << url << std::endl;
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
    promiseObj->set_value(ret);
#endif
}

// ��ȡ����URI
void OnvifGetMedia2StreamUri(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // if (parm == nullptr)
        // {
        //     ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
        //     ret = false;
        //     break;
        // }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::string url;
        onvif::client::ParseGetMedia2StreamUriXml(body, &url);
        std::cout << "url : " << url << std::endl;
        ONVIF_CLIENT_PRINT << "url : " << url << std::endl;
    } while (0);
    ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }

#endif
}

// ��ȡץͼ��URI
void OnvifGetMediaSnapshotUri(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        if (arg == nullptr)
        {
            ONVIF_CLIENT_PRINT << "arg is null" << std::endl;
            ret = false;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::string *url = (std::string *)parm;
        onvif::client::ParseGetMediaSnapshotUriXml(body, url);
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
    promiseObj->set_value(ret);
#endif
}

// ��ȡ�ڵ���Ϣ
void OnvifGetNode(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
    } while (0);

    // ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

void OnvifGetNodes(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

void OnvifAbsoluteMove(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡ����
void OnvifGetRules(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::vector<onvif::client::Config_s> *rules = (std::vector<onvif::client::Config_s> *)parm;
        onvif::client::ParseGetRulesXml(body, rules);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

void OnvifSetMask(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // if (parm == nullptr)
        // {
        //     ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
        //     ret = false;
        //     break;
        // }

        ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        // std::vector<onvif::client::Mask_s> masks;
        // onvif::client::ParseGetMasksXml(body, &masks);

        // std::cout << "mask size : " << masks.size() << std::endl;
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

void OnvifGetMasks(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // if (parm == nullptr)
        // {
        //     ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
        //     ret = false;
        //     break;
        // }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        // std::vector<onvif::client::Mask_s> masks;
        // onvif::client::ParseGetMasksXml(body, &masks);

        // std::cout << "mask size : " << masks.size() << std::endl;
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡ����
void OnvifGetAnalyticsModules(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::vector<onvif::client::Config_s> analyticsModules;
        ParseGetAnalyticsModulesXml(body, &analyticsModules);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

void OnvifGetEventServiceCapabilities(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// �¼�����
void OnvifCreatePullPointSubscription(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
        onvif::client::PullPointSubscriptionInfo_s info;
        onvif::client::ParseCreatePullPointSubscriptionXml(body, &info);
        std::string *url = (std::string *)parm;
        *url = info.address;
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡ�¼�����
void OnvifGetEventProperties(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::GetEventPropertiesResponse_s eventPro;
        if (onvif::client::ParseGetEventPropertiesXml(body, &eventPro) < 0)
        {
            ret = false;
            break;
        }

        std::cout << std::boolalpha << "fixedTopicSet : " << eventPro.fixedTopicSet << std::endl;
        for (std::size_t i = 0; i < eventPro.topicNamespaceLocation.size(); i++)
        {
            std::cout << "topicNamespace : " << eventPro.topicNamespaceLocation[i] << std::endl;
        }

        for (std::size_t i = 0; i < eventPro.topicExpressionDialect.size(); i++)
        {
            std::cout << "TopicExpressionDialect : " << eventPro.topicExpressionDialect[i] << std::endl;
        }

        for (std::size_t i = 0; i < eventPro.messageContentFilterDialect.size(); i++)
        {
            std::cout << "MessageContentFilterDialect : " << eventPro.messageContentFilterDialect[i] << std::endl;
        }

        for (std::size_t i = 0; i < eventPro.producerPropertiesFilterDialect.size(); i++)
        {
            std::cout << "ProducerPropertiesFilterDialect : " << eventPro.producerPropertiesFilterDialect[i] << std::endl;
        }

        for (std::size_t i = 0; i < eventPro.messageContentSchemaLocation.size(); i++)
        {
            std::cout << "MessageContentSchemaLocation : " << eventPro.messageContentSchemaLocation[i] << std::endl;
        }
    } while (0);

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// �¼����ģ����ķ�ʽ
void OnvifSubscribe(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
        std::string *url = (std::string *)parm;
        onvif::client::ParseSubscribeXml(body, url);
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

void OnvifRenew(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
    } while (0);

    // ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// �¼�ͬ�����õ�����״̬
void OnvifSetEventSynchronizationPoint(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// �¼�
void OnvifPullMessages(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        onvif::client::PullMessagesResponse_s info;
        if (onvif::client::ParsePullMessagesXml(body, &info) < 0)
        {
            ONVIF_CLIENT_PRINT << "parse error!" << std::endl;
            ret = false;
            break;
        }
        break;
        for (std::size_t i = 0; i < info.notificationMessage.size(); i++)
        {
            if (info.notificationMessage[i].topic != nullptr)
            {
                // RuleEngine/CellMotionDetector/Motion �ƶ����
                ONVIF_CLIENT_PRINT << "topic : " << info.notificationMessage[i].topic->any << std::endl;
                ONVIF_CLIENT_PRINT << "dialect : " << info.notificationMessage[i].topic->dialect << std::endl;
            }
            ONVIF_CLIENT_PRINT << info.notificationMessage[i].message << std::endl;
        }
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

void OnvifUnsubscribe(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

    } while (0);

#ifdef FUTURE
    std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
    promiseObj->set_value(true);
#endif
}

// ��ȡ������,getservices
void OnvifGetServices(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            break;
        }
        onvif::client::DevInfo_s *dev = (onvif::client::DevInfo_s *)parm;
        onvif::client::ParseGetServicesXml(body, &(dev->capabilities));

        if (dev->capabilities.analytics != nullptr)
        {
            ONVIF_CLIENT_PRINT << " " << dev->capabilities.analytics->ruleSupport << std::endl;
        }
        else
        {
            ONVIF_CLIENT_PRINT << "analytics is null " << std::endl;
        }
        ONVIF_CLIENT_PRINT << "success " << std::endl;
    } while (0);

    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
    promiseObj->set_value(true);
#endif
}

void OnvifGetMedia2ServiceCapabilities(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡ����profiles
void OnvifGetMedia2Profiles(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::DevInfo_s *dev = (onvif::client::DevInfo_s *)parm;
        onvif::client::ParseGetMedia2ProfilesXml(body, &(dev->profiles));
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡ����������Ϣ��Χ
void OnvifGetMedia2VideoEncConfOpts(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::vector<onvif::client::VideoEnc2CfgOpts_s> vec;
        onvif::client::ParseGetMedia2VideoEncoderConfigurationOptionsXml(body, &vec);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

void OnvifGetImagingSetting(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::ImagingSettings20_s ima;
        onvif::client::ParseGetImagingSettingsXml(body, &ima);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡ������Ϣ
void OnvifGetMedia2VideoEncConfs(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::vector<onvif::client::VideoEnc2Conf_s> vec;
        onvif::client::ParseGetMedia2VideoEncConfsXml(body, &vec);
        for (std::size_t i = 0; i < vec.size(); i++)
        {
            ONVIF_CLIENT_PRINT << vec[i].token << " " << vec[i].encoding << " " << vec[i].resolution.height << ":" << vec[i].resolution.width << std::endl;
        }
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ������Ƶ�ڵ�
void OnvifCreateMask(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        std::string *token = (std::string *)parm;
        onvif::client::ParseCreateMaskXml(body, token);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

// ��ȡmediaģ��������
void OnvifGetMediaServiceCapabilities(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        if (parm == nullptr)
        {
            ONVIF_CLIENT_PRINT << "parm is null" << std::endl;
            ret = false;
            break;
        }

        // ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }

        onvif::client::MediaCapabilities_s *mediaCapabilities = (onvif::client::MediaCapabilities_s *)parm;
        onvif::client::ParseGetMediaServiceCapabilitiesXml(body, mediaCapabilities);
    } while (0);
    ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }

#endif
}

void UdpCb(std::vector<std::string> vec)
{
    // for (std::size_t i = 0; i < vec.size(); i++)
    // {
    // std::string info = vec[i];
    // if (info.find("Envelope") == std::string::npos)
    // {
    // std::cout << info << std::endl;
    // }

    // }
    std::vector<onvif::client::ProbeItem_s> pro;
    onvif::client::ParseDiscoveryXml(vec, &pro);
    for (size_t i = 0; i < pro.size(); i++)
    {
        // sleep(1);
        std::cerr << " ip " << pro[i].address << std::endl;
        // std::cerr << " scope : " << pro[i].scopes << std::endl;
    }
}

void worker(std::mutex *mutex, std::condition_variable *condition_variable,
            std::deque<int> *requests)
{
    int connfd;
    while (true)
    {
        {
            std::unique_lock<std::mutex> lock(*mutex);
            while ((*requests).size() == 0)
            {
                (*condition_variable).wait(lock);
            }
            connfd = (*requests).front();
            (*requests).pop_front();
        }

        char buf[4096];
        int ret;
        while (1)
        {
            memset(buf, 0, sizeof(buf));
            int bytes = read(connfd, buf, sizeof(buf));
            if (bytes <= 0)
            {
                close(connfd);
                break;
            }
            else
            {
                std::string s(buf, bytes);
                if (s.find("isMotion") != std::string::npos)
                    std::cout << "yes motion" << std::endl;
                std::cout << s << std::endl;
            }
        }
    }
}

// ����ģʽ����������
void StartListenServer(int a)
{
    std::thread threads[5];
    std::condition_variable condition_variable;
    std::deque<int> requests;
    std::mutex mutex;
    std::cout << "start td::thread" << std::endl;
    for (int i = 0; i < 5; i++)
    {
        threads[i] = std::thread(worker, &mutex, &condition_variable, &requests);
    }
    int server_fd;
    struct sockaddr_in server_addr;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    int on = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

    if (server_fd < 0)
    {
        printf("create socket error\n");
        return;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(54321);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        printf("bind address error\n");
        return;
    }

    if (listen(server_fd, 511) < 0)
    {
        printf("listen port error\n");
        return;
    }

    std::cout << "start accept" << std::endl;
    while (1)
    {
        int connfd = accept(server_fd, nullptr, nullptr);
        if (connfd < 0)
        {
            perror("accept error");
            continue;
        }
        {
            std::lock_guard<std::mutex> lock(mutex);
            requests.push_back(connfd);
            condition_variable.notify_one();
        }
    }

    close(server_fd);
}

void ONVIFStartFirmwareUpgradeHttpMsg(unsigned int statusCode, std::string body, void *parm, void *arg)
{
    bool ret = true;
    do
    {
        ONVIF_CLIENT_PRINT << "body : " << body << std::endl;
        if (statusCode != 200)
        {
            ONVIF_CLIENT_PRINT << "status code : " << statusCode << std::endl;
            ret = false;
            break;
        }
        std::string *url = (std::string *)parm;
        if (onvif::client::ParseStartFirmwareUpgradeXml(body, url) < 0)
        {
            ret = false;
        }
        ONVIF_CLIENT_PRINT << "url : " << *url << std::endl;
    } while (0);

    // ONVIF_CLIENT_PRINT << " unlock success " << std::endl;

#ifdef FUTURE
    if (arg != nullptr)
    {
        std::promise<bool> *promiseObj = (std::promise<bool> *)arg;
        promiseObj->set_value(ret);
    }
#endif
}

void OnvifGetAlramMsg(const char *msg, int msg_size, const char *srcipaddr, const int srcport, void *puserptr)
{
    std::string body(msg);
    ONVIF_CLIENT_PRINT << " body : " << body << std::endl;

    onvif::client::PullMessagesResponse_s info;
    onvif::client::ParseNotifyXml(body, &info);
    for (std::size_t i = 0; i < info.notificationMessage.size(); i++)
    {
        if (info.notificationMessage[i].topic != nullptr)
        {
            // RuleEngine/CellMotionDetector/Motion �ƶ����
            ONVIF_CLIENT_PRINT << "topic : " << info.notificationMessage[i].topic->any << std::endl;
            ONVIF_CLIENT_PRINT << "dialect : " << info.notificationMessage[i].topic->dialect << std::endl;
        }
        ONVIF_CLIENT_PRINT << info.notificationMessage[i].message << std::endl;
    }
}

#include <string>
#include <fstream>
#include <streambuf>

#include "wsse.h"
#include "replace_xml.h"

#define GetCapabilities_Macro 0
#define GetServices_Macro 1
#define GetNetworkInterfaces_Macro 0
#define GetDNS_Macro 0
#define GetMedia2ServiceCapabilities_Macro 0
#define GetMediaProfiles_Macro 0
#define GetMedia2Profiles_Macro 1
#define GetOSDs_Macro 0
#define GetOSDOptions_Macro 0
#define GetSystemDateAndTime_Macro 0
#define GetMedia2VideoEncoderConfigurations_Macro 0
#define CreateMask_Macro 0
#define GetRules_Macro 0
#define GetAnalyticsModules_Macro 0
#define ModifyAnalyticsModules_Macro 0
#define Subscribe_Macro 0
#define SetEventSynchronizationPoint_Macro 0
#define GetEventProperties_Macro 0
#define GetDeviceInformation_Macro 0
#define GetNetworkProtocols_Macro 0
#define GetNetworkDefaultGateway_Macro 0
#define GetMedia2StreamUri_Macro 0
#define GetMediaVideoEncOptns_Macro 0
#define GetMedia2VideoEncConfOpts_Macro 0
#define GetNodes_Macro 0
#define GetNode_Macro 0
#define AbsoluteMove_Macro 0
#define CreatePullPointSubscription_Macro 0
#define PullMessages_Macro 0
#define GetEventServiceCapabilities_Macro 0
#define Unsubscribe_Macro 0
#define GetMasks_Macro 0
#define SetMask_Macro 0
#define GetSnapshot_Macro 0
#define ProcessStartFirmwareUpgradeHttpMsg_Macro 0
#define GetMediaStreamUri_Macro 0
#define GetImagingSettings_Macro 0
#define SetDigitalInputConfigurations_Macro 0
#define GetMediaVideoEncoderConfiguration_Macro 0
#define SetMediaVideoEncConf_Macro 0

onvif::client::DevInfo_s dev;

void SetEventSynchronization(const std::string &pullUrl)
{
    onvif::client::OnvifParm_s onvifParm;
    if (onvif::client::SetEventSynchronizationPoint(dev, onvifParm, pullUrl))
    {
        ONVIF_CLIENT_PRINT << "SetEventSynchronizationPoint fail!" << std::endl;
    }
}
void Motion_Test()
{
    std::string pullUrl;
    std::shared_future<bool> futureObj;

    while (1)
    {
        // sleep(1);
#if CreatePullPointSubscription_Macro
        { // ��ȡ�¼�����url
            if (pullUrl.empty())
            {
                std::promise<bool> prm;
                onvif::client::OnvifParm_s onvifParm;
                futureObj = prm.get_future();
                onvifParm.arg = &prm;
                onvifParm.parm = &pullUrl;
                onvifParm.callback = OnvifCreatePullPointSubscription;

                if (onvif::client::CreatePullPointSubscription(dev, onvifParm, 600))
                {
                    ONVIF_CLIENT_PRINT << "CreatePullPointSubscription fail!" << std::endl;
                    break;
                }
                futureObj.get();
                std::cout << "PullPoint url : " << pullUrl << std::endl;
            }
        }
#endif

#if PullMessages_Macro
        { // ��ȡ�¼�
            if (pullUrl.empty())
            {
                sleep(1);
                // break;
                continue;
            }

            // for (std::size_t i = 0; i < 100; i++)
            // {
            int i = 0;
            while (1)
            {
                i++;
                std::promise<bool> prm;
                onvif::client::OnvifParm_s onvifParm;
                futureObj = prm.get_future();
                onvifParm.arg = &prm;
                onvifParm.callback = OnvifPullMessages;
                onvif::client::PullMessages_s pullMessages;
                pullMessages.messageLimit = 100;
                pullMessages.timeout = 60;
                if (i % 5 == 1)
                    SetEventSynchronization(pullUrl);
                if (onvif::client::PullMessages(dev, onvifParm, pullUrl, pullMessages))
                {
                    pullUrl = std::string();
                    ONVIF_CLIENT_PRINT << "PullMessages fail!" << std::endl;
                    break;
                }
                std::cout << "[" << __LINE__ << "] i = " << i << std::endl;
                if (!futureObj.get())
                {
                    pullUrl = std::string();
                    break;
                }
                std::cout << "[" << __LINE__ << "] i = " << i << std::endl;
                usleep(100);
            }

            // sleep(5);
            // }
        }
#endif
    }
}

void Disco1(std::size_t index)
{
    return;
    std::cerr << "index : " << index << std::endl;
    onvif::client::UdpMulticastInfo_s udpInfo;
    // udpInfo.multicastIp = "ff02::c";
    // udpInfo.listenIp = "fe80::cd51:dd5d:c286:17a1/64";
    udpInfo.listenIp = "172.16.11.28";
    udpInfo.timeout = 1;
    udpInfo.callback = UdpCb;

    onvif::client::Discovery(udpInfo);
}

void Disco(std::size_t index)
{
    std::cerr << "index : " << index << std::endl;
    onvif::client::UdpMulticastInfo_s udpInfo;
    udpInfo.multicastIp = "ff02::c";
    udpInfo.listenIp = "fe80::cd51:dd5d:c286:17a1%ens33";
    udpInfo.timeout = 2;
    udpInfo.callback = UdpCb;

    onvif::client::Discovery(udpInfo);
}

void ReadXml(const std::string &path)
{
    std::ifstream t(path);
    std::string str((std::istreambuf_iterator<char>(t)),
                    std::istreambuf_iterator<char>());

    std::cout << str << std::endl;

    std::string body = onvif::xml_handle::XmlSoapReplace(str);
    std::cout << body << std::endl;
}

int main(int argc, char *argv[])
{
    do
    {
        dev.ip = "172.16.11.86";
        
        dev.port = 80;
        dev.https = false;
        dev.user = "admin";
        dev.passwd = "haikang123";
        dev.wsse_auth = false;
        dev.timeout = 5;

        // dev.ip = "172.16.11.86";
        // dev.passwd = "haikang123";

        std::shared_future<bool> futureObj;
        std::string pullUrl;

#if GetSystemDateAndTime_Macro
        { // ��ȡϵͳ����ʱ��
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;

            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;
            onvifParm.callback = OnvifGetSystemDateAndTime;

            if (onvif::client::GetSystemDateAndTime(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetSystemDateAndTime fail!" << std::endl;
                break;
            }
            else
            {
                futureObj.get(); // �ɻ�ȡ������Ƿ������õ���Щ���
            }

            ONVIF_CLIENT_PRINT << dev.timeDiff << std::endl;
        }
#endif

#if GetCapabilities_Macro
        { // ��ȡ������
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;
            onvifParm.callback = OnvifGetCapabilities;

            if (onvif::client::GetCapabilities(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "get cap fail!" << std::endl;
                break;
            }
            else
            {
                if (!futureObj.get()) // ��������ֱ������set_value �������첽���������һ��д��
                {
                    // ��ȡ������ʧ��
                    ONVIF_CLIENT_PRINT << "get cap fail!" << std::endl;
                    break;
                }
            }
        }
#endif

#if GetNetworkProtocols_Macro
        { // ��ȡ����Э����Ϣ���õ�����Э��ľ�����Ϣ
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;

            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.callback = OnvifGetNetworkProtocols;

            if (onvif::client::GetNetworkProtocols(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetNetworkProtocols fail!" << std::endl;
                break;
            }

            futureObj.get(); // �ɻ�ȡ������Ƿ������õ���Щ���
        }
#endif

        // sleep(1000);
#if GetServices_Macro
        { // ��ȡ���������µı�׼��֧��H265
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;
            onvifParm.callback = OnvifGetServices;

            if (onvif::client::GetServices(dev, onvifParm, true))
            {
                ONVIF_CLIENT_PRINT << "GetServices fail!" << std::endl;
                break;
            }
            if (!futureObj.get()) // ��������ֱ������set_value �������첽���������һ��д��
            {
                // ��ȡ������ʧ��
            }
        }
#endif

        // std::thread motionThread;
        // motionThread = std::thread(&Motion_Test);

#if SetDigitalInputConfigurations_Macro
        {
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;

            std::vector<onvif::client::DigitalInputs_s> confs;
            onvif::client::DigitalInputs_s conf;
            conf.token = "token1";
            conf.state = onvif::client::AlarmIoStateClosed;
            onvif::client::DigitalInputs_s conf1;
            conf1.token = "token2";
            conf1.state = onvif::client::AlarmIoStateOpen;

            confs.push_back(conf);
            confs.push_back(conf1);
            if (onvif::client::SetDigitalInputConfigurations(dev, onvifParm, confs))
            {
                ONVIF_CLIENT_PRINT << "SetDigitalInputConfigurations fail!" << std::endl;
                break;
            }
        }
#endif

#if GetDeviceServiceCapabilities_Macro
        { // ��ȡ�豸ģ����������Ϣ
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;
            onvifParm.callback = OnvifGetDeviceServiceCapabilities;

            if (GetDeviceServiceCapabilities(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetDeviceServiceCapabilities fail!" << std::endl;
                break;
            }
            futureObj.get();
        }
#endif

#if GetDeviceInformation_Macro
        { // ��ȡ�豸��Ϣ
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            onvif::client::DeviceInformation_s devinfo;

            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &devinfo;
            onvifParm.callback = OnvifGetDeviceInformation;

            if (onvif::client::GetDeviceInformation(dev, onvifParm) < 0)
            {
                ONVIF_CLIENT_PRINT << "GetDeviceInformation fail!" << std::endl;
                break;
            }
            else
            {
                futureObj.get(); // �ɻ�ȡ������Ƿ������õ���Щ���
            }
            // ONVIF_CLIENT_PRINT << "firmwareVersion : " << devinfo.firmwareVersion << std::endl;
        }
#endif

#if GetNetworkInterfaces_Macro
        { // ��ȡ����ӿ���Ϣ�����Եõ�������ip��dhcp����Ϣ
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;

            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.callback = OnvifGetNetworkInterfaces;

            if (onvif::client::GetNetworkInterfaces(dev, onvifParm) < 0)
            {
                ONVIF_CLIENT_PRINT << "GetNetworkInterfaces fail!" << std::endl;
                break;
            }

            futureObj.get();
        }
#endif

#if GetNetworkDefaultGateway_Macro
        {
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;

            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.callback = OnvifGetNetworkDefaultGateway;

            if (onvif::client::GetNetworkDefaultGateway(dev, onvifParm) < 0)
            {
                ONVIF_CLIENT_PRINT << "GetNetworkDefaultGateway fail!" << std::endl;
                break;
            }

            futureObj.get();
        }
#endif

#if GetDNS_Macro
        { // ��ȡ����Э����Ϣ���õ�����Э��ľ�����Ϣ
            onvif::client::OnvifParm_s onvifParm;
            onvifParm.callback = OnvifGetDNS;

            if (onvif::client::GetDNS(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetDNS fail!" << std::endl;
                break;
            }
        }
#endif

#if GetMediaProfiles_Macro
        { // ��ȡprofiles

            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;
            onvifParm.callback = OnvifGetMediaProfiles;

            if (onvif::client::GetMediaProfiles(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetMediaProfiles fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                // ��ȡprofilesʧ��
            }
        }
#endif

#if GetVideoSources_Macro
        { // ��ȡ��ƵԴ
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;
            onvifParm.callback = OnvifGetVideoSources;

            if (onvif::client::GetVideoSources(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetVideoSources fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                // ��ȡprofilesʧ��
            }
        }
#endif

#if GetOSDOptions_Macro
        { // ��ȡ��Ƶ���������Ϣ
            std::promise<bool> prm;
            futureObj = prm.get_future();
            onvif::client::OnvifParm_s onvifParm;
            onvif::client::OsdConfigurationOptions_s osdOp;

            onvifParm.arg = &prm;
            onvifParm.parm = &osdOp;
            onvifParm.profileIndex = 0;
            onvifParm.callback = OnvifGetOSDOptions;
            if (onvif::client::GetOSDOptions(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetOSDOptions fail!" << std::endl;
                break;
            }
            if (futureObj.get())
            {
                PrintOsdOp(osdOp);
            }
        }
#endif

#if GetMediaVideoEncOptns_Macro
        { // ��ȡ��Ƶ���������Ϣ
          // while (1)
          // {
            for (size_t i = 0; i < dev.profiles.size(); i++)
            {
                std::promise<bool> prm;
                futureObj = prm.get_future();
                onvif::client::OnvifParm_s onvifParm;
                onvif::client::VideoEncOpts_s vEnOp;

                onvifParm.arg = &prm;
                onvifParm.parm = &vEnOp;
                onvifParm.profileIndex = i;
                onvifParm.callback = OnvifGetMediaVideoEncOptns;
                if (onvif::client::GetMediaVideoEncOpts(dev, onvifParm))
                {
                    ONVIF_CLIENT_PRINT << "GetMediaVideoEncOpts fail!" << std::endl;
                    break;
                }
                futureObj.get();

                PrintVideoOptions(vEnOp);
            }

            sleep(1);
            // }
        }
#endif

#if GetMediaServiceCapabilities_Macro
        { // ��ȡmediaģ��������
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            onvif::client::MediaCapabilities_s mediaCap;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &mediaCap;
            onvifParm.callback = OnvifGetMediaServiceCapabilities;

            if (onvif::client::GetMediaServiceCapabilities(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetMediaServiceCapabilities fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                // ��ȡmediaģ��������ʧ��
            }
        }
#endif

#if GetMediaVideoEncoderConfigurations_Macro
        { // ��ȡ����ͨ����Ƶ����������Ϣ
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            std::vector<onvif::client::VideoEncConf_s> videoEncVec;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &videoEncVec;
            onvifParm.callback = OnvifGetMediaVideoEncoderConfigurations;

            if (onvif::client::GetMediaVideoEncoderConfigurations(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetMediaVideoEncoderConfigurations fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                // ��ȡmediaģ��������ʧ��
            }
        }
#endif

        onvif::client::VideoEncConf_s videoEnc;
#if GetMediaVideoEncoderConfiguration_Macro
        { // ��ȡָ��ͨ����Ƶ����������Ϣ
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;

            futureObj = prm.get_future();
            onvifParm.profileIndex = 0;
            onvifParm.arg = &prm;
            onvifParm.parm = &videoEnc;
            onvifParm.callback = OnvifGetMediaVideoEncoderConfiguration;

            if (onvif::client::GetMediaVideoEncoderConfiguration(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetMediaVideoEncoderConfiguration fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                // ��ȡ��ȡ��Ƶ����������Ϣʧ��
                ONVIF_CLIENT_PRINT << "GetMediaVideoEncoderConfiguration fail!" << std::endl;
                break;
            }
            PrintVideoEncConf(videoEnc);
        }
#endif

#if SetMediaVideoEncConf_Macro
        {
            onvif::client::OnvifParm_s onvifParm;
            onvifParm.profileIndex = 0;

            videoEnc.resolution.height = 720;
            videoEnc.resolution.width = 1280;
            if (onvif::client::SetMediaVideoEncConf(dev, onvifParm, videoEnc))
            {
                ONVIF_CLIENT_PRINT << "SetMediaVideoEncConf fail!" << std::endl;
                break;
            }

            PrintVideoEncConf(videoEnc);
        }
#endif

#if GetMediaAudioEncConfOptions_Macro
        { // ��ȡ��Ƶ���������Ϣ
            std::promise<bool> prm;
            futureObj = prm.get_future();
            onvif::client::OnvifParm_s onvifParm;
            std::vector<onvif::client::AudioEncoderConfigurationOption_s> aEncOpVec;

            onvifParm.arg = &prm;
            onvifParm.parm = &aEncOpVec;
            onvifParm.profileIndex = 0;
            onvifParm.callback = OnvifGetMediaAudioEncConfOptions;
            if (onvif::client::GetMediaAudioEncConfOptions(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetMediaAudioEncConfOptions fail!" << std::endl;
                break;
            }
            futureObj.get();
        }
#endif

#if GetOSDs_Macro
        { // ��ȡOSD��Ϣ
            std::promise<bool> prm;
            futureObj = prm.get_future();
            onvif::client::OnvifParm_s onvifParm;
            std::vector<onvif::client::OsdConfiguration_s> osdVec;

            onvifParm.arg = &prm;
            onvifParm.parm = &osdVec;
            onvifParm.profileIndex = 0;
            onvifParm.callback = OnvifGetOSDs;
            if (onvif::client::GetOSDs(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetOSDs fail!" << std::endl;
                break;
            }
            if (futureObj.get())
            {
                PrintOsds(osdVec);
            }
        }
#endif

#if GetMediaStreamUri_Macro
        { // ��ȡ����url
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            onvif::client::GetStreamUri_s getStreamUri;
            std::string url;

            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &url;
            onvifParm.profileIndex = 0;
            onvifParm.callback = OnvifGetMediaStreamUri;

            getStreamUri.protocol = onvif::client::TransportProtocolRTSP;
            getStreamUri.type = onvif::client::StreamTypeRtpUnicast;

            if (onvif::client::GetMediaStreamUri(dev, getStreamUri, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetMediaVideoEncOpts fail!" << std::endl;
                break;
            }
            futureObj.get();

            ONVIF_CLIENT_PRINT << "stream url : " << url << std::endl;
            // ���￪ʼ���������ڻص�������������
        }
#endif

#if GetMediaSnapshotUri_Macro
        std::string snapUrl;
        { // ��ȡץͼurl������url��һֱ��Ч������ֻ����һ�εõ�url�����䱣����������Ҫץͼ��ʱ��ֱ��ʹ�ü���
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;

            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &snapUrl;
            onvifParm.profileIndex = 0;
            onvifParm.callback = OnvifGetMediaSnapshotUri;

            if (onvif::client::GetMediaSnapshotUri(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetMediaSnapshotUri fail!" << std::endl;
                break;
            }
            futureObj.get();
            std::cout << "snapshot uri : " << snapUrl << std::endl;
        }
#endif

#if GetMedia2ServiceCapabilities_Macro
        {
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;
            onvifParm.callback = OnvifGetMedia2ServiceCapabilities;

            if (onvif::client::GetMedia2ServiceCapabilities(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetMedia2ServiceCapabilities fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                ONVIF_CLIENT_PRINT << "GetMedia2ServiceCapabilities fail!" << std::endl;
            }
        }
#endif

#if GetMedia2Profiles_Macro
        { // ��ȡý��2profiles

            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;
            onvifParm.callback = OnvifGetMedia2Profiles;

            if (onvif::client::GetMedia2Profiles(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetMedia2Profiles fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                ONVIF_CLIENT_PRINT << "GetMedia2Profiles fail!" << std::endl;
                // ��ȡprofilesʧ��
            }
        }
#endif

#if GetRules_Macro
        {
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            std::vector<onvif::client::Config_s> rules;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &rules;
            onvifParm.profileIndex = 0;
            onvifParm.callback = OnvifGetRules;

            if (onvif::client::GetRules(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetRules fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                ONVIF_CLIENT_PRINT << "GetRules fail!" << std::endl;
                break;
            }

            // for (size_t i = 0; i < rules.size(); i++)
            // {
            //     std::cout << "name: " << rules[i].name << ", type: " << rules[i].type << std::endl;
            //     for (size_t j = 0; j < rules[i].parameters.simpleItem.size(); j++)
            //     {
            //         std::cout << "simpleItem name: " << rules[i].parameters.simpleItem[j].name << ", value: " << rules[i].parameters.simpleItem[j].value << std::endl;
            //     }

            //     for (size_t j = 0; j < rules[i].parameters.elementItem.size(); j++)
            //     {
            //         std::cout << "elementItem name: " << rules[i].parameters.elementItem[j].name << std::endl;
            //     }
            // }
        }
#endif

#if GetAnalyticsModules_Macro
        {
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            std::vector<onvif::client::Config_s> rules;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.profileIndex = 0;
            onvifParm.callback = OnvifGetAnalyticsModules;

            if (onvif::client::GetAnalyticsModules(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetAnalyticsModules fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                ONVIF_CLIENT_PRINT << "GetAnalyticsModules fail!" << std::endl;
                break;
            }
        }
#endif

#if ModifyAnalyticsModules_Macro
        {
            onvif::client::OnvifParm_s onvifParm;

            onvif::client::Config_s config;
            config.name = "MyCellMotionModule";
            config.type = "tt:CellMotionEngine";
            onvif::client::ItemListSimpleItem_s Item;
            Item.name = "Sensitivity";
            Item.value = "8";
            config.parameters.simpleItem.push_back(Item);

            onvif::client::ItemListElementItem_s Elemen;
            Elemen.name = "Layout";
            Elemen.columns = 30;
            config.parameters.elementItem.push_back(Elemen);

            std::vector<onvif::client::Config_s> analyticsModules;
            analyticsModules.push_back(config);
            onvifParm.profileIndex = 0;

            if (onvif::client::ModifyAnalyticsModules(dev, onvifParm, analyticsModules))
            {
                ONVIF_CLIENT_PRINT << "ModifyAnalyticsModules fail!" << std::endl;
                break;
            }
        }
#endif

#if GetEventServiceCapabilities_Macro
        {
            onvif::client::OnvifParm_s onvifParm;

            std::promise<bool> prm;
            futureObj = prm.get_future();
            onvifParm.callback = OnvifGetEventServiceCapabilities;
            onvifParm.arg = &prm;

            if (onvif::client::GetEventServiceCapabilities(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetEventProperties fail!" << std::endl;
                break;
            }

            if (!futureObj.get())
            {
                std::cout << "future obj is false " << std::endl;
                break;
            }
        }
#endif

#if GetEventProperties_Macro
        {
            onvif::client::OnvifParm_s onvifParm;

            std::promise<bool> prm;
            futureObj = prm.get_future();
            onvifParm.callback = OnvifGetEventProperties;
            onvifParm.arg = &prm;

            if (onvif::client::GetEventProperties(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetEventProperties fail!" << std::endl;
                break;
            }

            if (!futureObj.get())
            {
                std::cout << "future obj is false " << std::endl;
                break;
            }
        }
#endif

#if Unsubscribe_Macro
        {
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.callback = OnvifUnsubscribe;

            if (onvif::client::Unsubscribe(dev, onvifParm, pullUrl))
            {
                ONVIF_CLIENT_PRINT << "Unsubscribe fail!" << std::endl;
                break;
            }
            futureObj.get();
            std::cout << "PullPoint url : " << pullUrl << std::endl;
        }
#endif

#if Subscribe_Macro
        {
            // onvif::client::GetAlramMsg getAlarmMsg;
            if (onvif::client::RecAlarmMsgThreadBody(OnvifGetAlramMsg, NULL, 18586, "ens33"))
            {
                ONVIF_CLIENT_PRINT << "Unsubscribe fail!" << std::endl;
                break;
            }
        }
        // std::thread threads[2];
        // threads[0] = std::thread(StartListenServer, 0);
        // usleep(100);
#endif

#if GetMedia2StreamUri_Macro
        { // ��ȡý��2streamuri
            for (std::size_t i = 0; i < dev.profiles.size(); i++)
            {
                std::promise<bool> prm;
                onvif::client::OnvifParm_s onvifParm;
                futureObj = prm.get_future();
                onvifParm.arg = &prm;
                onvifParm.profileIndex = i;
                onvifParm.callback = OnvifGetMedia2StreamUri;

                if (onvif::client::GetMedia2StreamUri(dev, onvifParm))
                {
                    ONVIF_CLIENT_PRINT << "GetMedia2StreamUri fail!" << std::endl;
                    break;
                }
                if (!futureObj.get())
                {
                    // ��ȡ������Ϣʧ��
                }
            }
        }
#endif

#if GetMedia2VideoEncConfOpts_Macro
        { // ��ȡ��Ƶ�������÷�Χ
            for (std::size_t i = 0; i < dev.profiles.size(); i++)
            {
                std::promise<bool> prm;
                onvif::client::OnvifParm_s onvifParm;
                futureObj = prm.get_future();
                onvifParm.arg = &prm;
                onvifParm.profileIndex = i;
                onvifParm.callback = OnvifGetMedia2VideoEncConfOpts;

                if (onvif::client::GetMedia2VideoEncConfOpts(dev, onvifParm))
                {
                    ONVIF_CLIENT_PRINT << "GetMedia2VideoEncConfOpts fail!" << std::endl;
                    break;
                }
                if (!futureObj.get())
                {
                    // ��ȡ������Ϣ��Χʧ��
                }
            }
        }
#endif

#if GetImagingSettings_Macro
        {
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.profileIndex = 0;
            onvifParm.callback = OnvifGetImagingSetting;

            if (onvif::client::GetImagingSettings(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetImagingSetting fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
            }
        }
#endif

#if GetSnapshot_Macro
        { // ץͼ
            onvif::client::OnvifParm_s onvifParm;
            onvifParm.callback = OnvifGetSnapShot;
            std::string snapUrl = "http://172.16.11.242:8899/webcapture.jpg?command=snap&channel=0&user=admin&password=6QNMIQGe";
            if (onvif::client::GetSnapshot(dev, onvifParm, snapUrl))
            {
                ONVIF_CLIENT_PRINT << "GetSnapshot fail!" << std::endl;
                break;
            }
        }
#endif
        while (1)
        {
            /* code */
        }

#if GetMedia2VideoEncoderConfigurations_Macro
        { // ��ȡý��2profiles
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;
            onvifParm.profileIndex = 0;
            onvifParm.callback = OnvifGetMedia2VideoEncConfs;

            if (onvif::client::GetMedia2VideoEncConfs(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetMedia2VideoEncConfs fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                // ��ȡ������Ϣʧ��
            }
        }
#endif

#if CreateMask_Macro
        { // ������Ƶ�ڵ�
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            onvif::client::Mask_s mask;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &dev;
            onvifParm.profileIndex = 0;
            onvifParm.callback = OnvifCreateMask;

            mask.token = "rs_test_toekn";
            mask.enabled = true;
            if (onvif::client::CreateMask(dev, onvifParm, mask))
            {
                ONVIF_CLIENT_PRINT << "CreateMask fail!" << std::endl;
                break;
            }
            if (!futureObj.get())
            {
                // ��ȡ������Ϣʧ��
            }
        }
#endif

#if Subscribe_Macro
        { // �¼����ģ����ķ�ʽ
            onvif::client::OnvifParm_s onvifParm;
            std::string url = "http://172.16.11.171:18586/onvif/test/subscribe";

            std::promise<bool> prm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &pullUrl;
            onvifParm.callback = OnvifSubscribe;

            if (onvif::client::Subscribe(dev, onvifParm, url, 3600))
            {
                ONVIF_CLIENT_PRINT << "Subscribe fail!" << std::endl;
                break;
            }

            if (!futureObj.get())
            {
                break;
            }

            std::cout << "msg url : " << pullUrl << std::endl;
        }
#endif

#if Subscribe_Macro
        { // �¼����ģ����ķ�ʽ
            for (size_t i = 0; i < 10; i++)
            {
                onvif::client::OnvifParm_s onvifParm;

                std::promise<bool> prm;
                futureObj = prm.get_future();
                onvifParm.arg = &prm;
                onvifParm.callback = OnvifRenew;

                if (onvif::client::Renew(dev, onvifParm, pullUrl, 3600))
                {
                    ONVIF_CLIENT_PRINT << "Renew fail!" << std::endl;
                    break;
                }

                if (!futureObj.get())
                {
                    break;
                }
                sleep(10);
            }
        }
#endif

#if SetEventSynchronizationPoint_Macro
        { // ״̬ͬ�����õ�Ŀǰ����״̬
            onvif::client::OnvifParm_s onvifParm;
            for (size_t i = 0; i < 10; i++)
            {
                if (onvif::client::SetEventSynchronizationPoint(dev, onvifParm, pullUrl))
                {
                    ONVIF_CLIENT_PRINT << "SetEventSynchronizationPoint fail!" << std::endl;
                    break;
                }

                sleep(10);
            }
        }
#endif

#if GetNodes_Macro
        {
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.callback = OnvifGetNodes;

            if (onvif::client::GetNodes(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetNodes fail!" << std::endl;
                return -1;
            }

            if (!futureObj.get())
            {
                ONVIF_CLIENT_PRINT << "GetNodes fail!" << std::endl;
                // return -1;
            }
        }
#endif

#if GetNode_Macro
        {
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.callback = OnvifGetNode;

            std::string nodeToken = "generalPtz";

            if (onvif::client::GetNode(dev, onvifParm, nodeToken))
            {
                ONVIF_CLIENT_PRINT << "GetNode fail!" << std::endl;
                return -1;
            }

            if (!futureObj.get())
            {
                ONVIF_CLIENT_PRINT << "GetNode fail!" << std::endl;
                // return -1;
            }
        }
#endif

#if AbsoluteMove_Macro
        {
            onvif::client::OnvifParm_s onvifParm;
            onvifParm.callback = OnvifAbsoluteMove;

            onvif::client::AbsoluteMove_s absoluteMove;
            onvifParm.profileIndex = 0;

            absoluteMove.position.panTilt = boost::make_shared<onvif::client::Vector2D_s>();
            absoluteMove.position.panTilt->x = 0;
            absoluteMove.position.panTilt->y = 0;
            absoluteMove.position.panTilt->space = "http://www.onvif.org/ver10/tptz/PanTiltSpaces/PositionGenericSpace";
            if (onvif::client::AbsoluteMove(dev, onvifParm, absoluteMove))
            {
                ONVIF_CLIENT_PRINT << "GetNodes fail!" << std::endl;
                return -1;
            }
        }
#endif

#if GetMasks_Macro
        {
            onvif::client::OnvifParm_s onvifParm;
            onvifParm.callback = OnvifGetMasks;

            onvifParm.profileIndex = 0;
            if (onvif::client::GetMasks(dev, onvifParm))
            {
                ONVIF_CLIENT_PRINT << "GetNodes fail!" << std::endl;
                return -1;
            }
        }
#endif

#if SetMask_Macro
        {
            onvif::client::OnvifParm_s onvifParm;
            onvifParm.callback = OnvifSetMask;

            onvifParm.profileIndex = 0;
            onvif::client::Mask_s mask;
            mask.token = "masktoken_0";
            mask.type = "Color";
            mask.enabled = true;

            onvif::client::Position_s pos;
            pos.x = -0.542614;
            pos.y = 0.989583;

            onvif::client::Position_s pos1;
            pos.x = -0.5414;
            pos.y = 0.23;

            onvif::client::Position_s pos2;
            pos.x = -0.432;
            pos.y = 0.645;

            mask.polygon.push_back(pos);
            mask.polygon.push_back(pos1);
            mask.polygon.push_back(pos2);

            mask.color = boost::make_shared<onvif::client::Color_s>();
            mask.color->x = 16;
            mask.color->x = 128;
            mask.color->x = 128;
            if (onvif::client::SetMask(dev, onvifParm, mask))
            {
                ONVIF_CLIENT_PRINT << "SetMask fail!" << std::endl;
                return -1;
            }
        }
#endif
#if ProcessStartFirmwareUpgradeHttpMsg_Macro
        {
            std::string url;
            std::promise<bool> prm;
            onvif::client::OnvifParm_s onvifParm;
            futureObj = prm.get_future();
            onvifParm.arg = &prm;
            onvifParm.parm = &url;
            onvifParm.callback = ONVIFStartFirmwareUpgradeHttpMsg;

            if (StartFirmwareUpgrade(dev, onvifParm) < 0)
            {
                ONVIF_CLIENT_PRINT << "StartFirmwareUpgrade fail!" << std::endl;
                return -1;
            }

            if (!futureObj.get())
            {
                ONVIF_CLIENT_PRINT << "StartFirmwareUpgrade fail!" << std::endl;
                return -1;
            }

            onvifParm.filePath = "/home/dgq/share/work/CH56Mx_F128M_SF_ENU_V31.35.8.2.4.1_240524_c586c1bc_AW.sw";

            if (onvif::client::ProcessStartFirmwareUpgradeHttpMsg(dev, onvifParm, url))
            {
                ONVIF_CLIENT_PRINT << "ProcessStartFirmwareUpgradeHttpMsg fail!" << std::endl;
                return -1;
            }

            ONVIF_CLIENT_PRINT << "update completed" << std::endl;
        }
#endif
        while (1)
        {
            /* code */
        }

        motionThread.join();
        // #if Subscribe_Macro
        //         threads[0].join();
        // #endif
    } while (0);


    pthread_exit(NULL);
    return 0;
}