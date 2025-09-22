#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <cstring>
#include <cstdio>
#include <iostream>
#include "cmdexecutor.h"
#include "cmdparser.h"
#include "execcmdtype.h"
#include "timerpool.h"
#include "json.hpp"

using namespace std;
using json = nlohmann::json;

struct FlashRWInfo_t {
	char Mtd[32];
	int Offset;
	int Size;
	char Data[1];
};
#define STATUS_OK_MACRO(jOutput)     \
    do                               \
    {                                \
        jOutput["statusCode"] = 200; \
        jOutput["statusMsg"] = "OK"; \
    } while (0)

inline void printError(const string &msg)
{
    fprintf(stdout, "{\"statusCode\": 400, \"statusMsg\": \"%s\"}", msg.c_str());
}
CmdExecutor *CmdExecutor::m_pSelf = NULL;

CmdExecutor::CmdExecutor()
    : TaskQueue(), m_pSocket(NULL)
{
    m_pSelf = this;
    argbuf.resize(1024);
    argbuf.clear();

    g_waitmsg = false;
    m_pParser = new CmdParser;
    m_pCmdTQ = new TaskQueue(0, "CmdExec-Cmd");
}

void CmdExecutor::init()
{
    if (m_pSelf)
        return;

    m_pSelf = new CmdExecutor;
}

CmdExecutor::~CmdExecutor()
{
    m_pSelf = NULL;
    delete m_pParser;
    delete m_pCmdTQ;
    delete m_pSocket;
}

void CmdExecutor::setSocket(AbstractLocalSocket *s)
{
    m_pSocket = s;
    m_pParser->setSocket(s);
}

void CmdExecutor::recv(const SVector &msg)
{
    if (!m_pSocket || !msg)
    {
        //printf("\033[31m func: %s line: %d m_pSocket or msg error \033[30m\n",__func__,__LINE__);
        return;
    }
    //printf("\033[31m func: %s line: %d m_pSocket or msg is ok \033[30m\n",__func__,__LINE__);
    replyLater(msg);
}

bool CmdExecutor::isReady() const
{
    //printf("m_pSocket:[%d]-connected_num:[%d]\n", m_pSocket, m_pSocket->connected());
	return m_pSocket && m_pSocket->connected();
}


void CmdExecutor::replyLater(const SVector &msg)
{
    //printf("\033[31m func: %s line: %d replyLater \033[30m\n",__func__,__LINE__);
    MsgHeader *pHd = (MsgHeader *)msg->data();
    const void *pData = msg->data() + sizeof(MsgHeader);
    int dataSize = msg->size() - sizeof(MsgHeader);
    //printf("\033[31m func: %s line: %d cgi_get cmd:[%d] \033[30m\n",__func__,__LINE__, pHd->MsgSubType);

    switch (pHd->MsgSubType) {
    case ESCT_Test:
        replyTest(pHd, pData, dataSize);
        break;
    case ESCT_GetDeviceInfo:
        GetDeviceInfo(pHd, pData, dataSize);
        break;
    case ESCT_GetLiveCapabilitiesEx:
        GetLiveCapabilitiesEx(pHd, pData, dataSize);
        break;
    case ESCT_StartLiveStreamEx:
        StartLiveStreamEx(pHd, pData, dataSize);
       break;
    case ESCT_GetPlaybackCapabilities:
        GetPlaybackCapabilities(pHd, pData, dataSize);
       break;
    case ESCT_GetChannelNames:
        GetChannelNames(pHd, pData, dataSize);
       break;
    case ESCT_GetChannelName:
        GetChannelName(pHd, pData, dataSize);
       break;
    case ESCT_GetStorageInfo:
        GetStorageInfo(pHd, pData, dataSize);
       break;
    case ESCT_GetCameraCapability:
        GetCameraCapability(pHd, pData, dataSize);
       break;
    case ESCT_GetVideoFormatPreset:
        GetVideoFormatPreset(pHd, pData, dataSize);
       break;
    case ESCT_GetChannelsCapabilities:
        GetChannelsCapabilities(pHd, pData, dataSize);
       break;
    case ESCT_StartPlayback:
        StartPlayback(pHd, pData, dataSize);
       break;
    case ESCT_QueryEventListByNumber:
        QueryEventListByNumber(pHd, pData, dataSize);
       break;
    case ESCT_QueryEventCalendar:
        QueryEventCalendar(pHd, pData, dataSize);
       break;
    case ESCT_GetChannelInfo:
        GetChannelInfo(pHd, pData, dataSize);
       break;
    case ESCT_StartEventDownloadwithURL:
        StartEventDownloadwithURL(pHd, pData, dataSize);
       break;
    case ESCT_SetEventRecordingTriggers:
        SetEventRecordingTriggers(pHd, pData, dataSize);
       break;
    case ESCT_GetEventRecordingTriggers:
        GetEventRecordingTriggers(pHd, pData, dataSize);
       break;
    case ESCT_EnableAllLocalRecording:
        EnableAllLocalRecording(pHd, pData, dataSize);
       break;
    case ESCT_IsAllLocalRecordingEnabled:
        IsAllLocalRecordingEnabled(pHd, pData, dataSize);
       break;
    case ESCT_GetName:
        GetName(pHd, pData, dataSize);
       break;
    case ESCT_SetName:
        SetName(pHd, pData, dataSize);
       break;
    case ESCT_Reboot:
        Reboot(pHd, pData, dataSize);
       break;
    case ESCT_GetTunnelServerPorts:
        GetTunnelServerPorts(pHd, pData, dataSize);
       break;
    case ESCT_UpgradeFirmware:
        UpgradeFirmware(pHd, pData, dataSize);
       break;
    case ESCT_WriteFirmware:
        WriteFirmware(pHd, pData, dataSize);
       break;
    case ESCT_SetChannelName:
        SetChannelName(pHd, pData, dataSize);
       break;
    case ESCT_EnableAlarmOutput:
        EnableAlarmOutput(pHd, pData, dataSize);
       break;
    case ESCT_IsAlarmOutputEnabled:
        IsAlarmOutputEnabled(pHd, pData, dataSize);
       break;
    case ESCT_SetPushNotificationTriggers:
        setPushNotificationTriggers(pHd, pData, dataSize);
       break;
    case ESCT_CheckFirmwareUpgradeStatus:
        CheckFirmwareUpgradeStatus(pHd, pData, dataSize);
       break;
    case ESCT_UpgradeChannelFirmware:
        UpgradeChannelFirmware(pHd, pData, dataSize);
       break;
    case ESCT_CheckChannelUpgradeStatus:
        CheckChannelUpgradeStatus(pHd, pData, dataSize);
       break;
    case ESCT_EnablePushNotifications:
        EnablePushNotification(pHd, pData, dataSize);
       break;
	case ESCT_FormatStorage:
		formatStorage(pHd, pData, dataSize);
		break;
	case ESCT_QueryStorageList:
		queryStorageList(pHd, pData, dataSize);
		break;
	case ESCT_PanTiltStep:
		panTiltStep(pHd, pData, dataSize);
		break;
	case ESCT_ZoomStep:
		zoomStep(pHd, pData, dataSize);
		break;
	case ESCT_AddEventRecordingTriggers:
		addEventRecordingTriggers(pHd, pData, dataSize);
		break;
	case ESCT_RemoveEventRecordingTriggers:
		removeEventRecordingTriggers(pHd, pData, dataSize);
		break;
	case ESCT_AddPushNotificationTriggers:
		addPushNotificationTriggers(pHd, pData, dataSize);
		break;
	case ESCT_RemovePushNotificationTriggers:
		removePushNotificationTriggers(pHd, pData, dataSize);
		break;  
	case ESCT_SetVideoFormatPreset:
		SetVideoFormatPreset(pHd, pData, dataSize);
		break;
	case ESCT_IsPushNotificationEnabled:
		IsPushNotificationEnabled(pHd, pData, dataSize);
		break;
	case ESCT_AddPushNotificationService:
		addPushNotificationService(pHd, pData, dataSize);
		break;
	case ESCT_StartSpeaker:
		StartSpeaker(pHd, pData, dataSize);
		break; 
	case ESCT_GetAllSettings:
		getAllSettings(pHd, pData, dataSize);
		break;
	case ESCT_StartZoomIn:
		StartZoomIn(pHd, pData, dataSize);
		break;
	case ESCT_StartZoomOut:
		StartZoomOut(pHd, pData, dataSize);
		break;
	case ESCT_StopZoomInOut:
		StopZoomInOut(pHd, pData, dataSize);
		break;
	case ESCT_QueryEventList:
		QueryEventList(pHd, pData, dataSize);
		break;
    default:
		break;
    }
}

void CmdExecutor::GetDeviceInfo(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    //printf("cgi[GetDeviceInfo]:get msg in\n");
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json dev =  json::parse((const char *)msg);
    json jOutput;
    json jContent;
    json devinfo = dev["devinfo"];
    STATUS_OK_MACRO(jOutput);

    jContent["skuNumber"] = "234-324";
    jContent["serialNumber"] = devinfo["serialNumber"];
    jContent["model"] = devinfo["model"];
    jContent["name"] = devinfo["name"];
    jContent["type"] = devinfo["type"];
    jContent["ip"] = devinfo["ip"];
    jContent["mac"] = devinfo["mac"];
    jContent["firmwareVersion"] = devinfo["firmwareVersion"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();

    g_waitmsg = false;
}

void CmdExecutor::GetLiveCapabilitiesEx(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json dev =  json::parse((const char *)msg);
    json jOutput;
    json jContent;
    STATUS_OK_MACRO(jOutput);
    json Live = dev["LiveCapabilities"];
    jContent["protocol"] = Live["protocol"];
    jContent["channels"] = Live["channels"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();

    g_waitmsg = false;
    exit(0);
}

void CmdExecutor::StartLiveStreamEx(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jChannels;
    
    json jArg = json::parse(argbuf.data());
    argbuf.clear();

    json jDevice = json::parse((const char *)msg);
    STATUS_OK_MACRO(jOutput);
    string protocol;
    
    //cout << jArg.dump() << endl;
    //cout << jDevice.dump() << endl;

    for (json::iterator i = jArg["preferProtocol"].begin(); i != jArg["preferProtocol"].end(); i++)
    {
        string _protocol = i.value();
        for (auto &it : jDevice["protocol"])
        {
            if (_protocol.compare((string)it) == 0)
            {
                protocol = it;
            }
        }
    }
    
    if (protocol.empty())
    {
        printError("can't find sutible protocol");
        g_waitmsg = false;
        return;
    }

    for (json::iterator i = jArg["channels"].begin(); i != jArg["channels"].end(); i++)
    {
        json jChannel = *i;
        int channelId = jChannel["channelId"];
        int devChannelId = -1;

        for (auto &it : jDevice["channels"])
        {
            json jDevChannel = it;
            if (channelId == jDevChannel["channelId"])
            {
                json jRespChannel;
                json jDirection;
                string streamType = jChannel["streamType"];
                devChannelId = channelId;
                jRespChannel["channelId"] = channelId;
                if(protocol.compare("rtsp-iotc-tunnel") == 0)
                {
                    jRespChannel["url"] = jDevChannel["channelRTSPUrl"];
                }
                else if(protocol.compare("webrtc") == 0)
                {
                   jRespChannel["url"] = jDevChannel["channelWebrtcUrl"];//"webrtc://*/stream_id";
                }

                if (streamType.find("video") != string::npos ||
                    streamType.find("Video") != string::npos)
                {
                    json jDir;
                    jDir["video"] = jDevChannel["channelWebrtcVideoDirection"];
                    jDirection.push_back(jDir);
                }
                
                if (streamType.find("audio") != string::npos)
                {
                    json jDir;
                    jDir["audio"] = jDevChannel["channelWebrtcAudioDirection"];
                    jDirection.push_back(jDir);
                }
                
                jRespChannel["direction"] = jDirection;

                jChannels.push_back(jRespChannel);
                break;
            }
        }
        if (devChannelId == -1)
        { // channel not found
            string s = "no such channel " + to_string(channelId);
            printError(s.c_str());
            g_waitmsg = false;
            return;
        }
    }
    jContent["channels"] = jChannels;
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::GetPlaybackCapabilities(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json dev =  json::parse((const char *)msg);
    json jOutput;
    json jContent;
    STATUS_OK_MACRO(jOutput);

    jContent["protocol"] = dev["protocol"];
    jContent["streamType"] = dev["streamType"];
    jContent["channels"] = dev["channels"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();

    g_waitmsg = false;
}

void CmdExecutor::GetChannelNames(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jDevice = json::parse((const char *)msg);
    json jChannels;
    json jOutput;
    json jContent;
    json jNames;
    STATUS_OK_MACRO(jOutput);
    jChannels = jDevice["channels"];
    for(auto &i: jChannels) {
        json jChannel = (json)i;
        json jName;
        jName["channel"] = jChannel["channelId"];
        jName["name"] = jChannel["channelName"];
        jNames.push_back(jName);
    }
    jContent["names"] = jNames;
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::GetChannelName(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    string msg_ = (const char *)msg;
    json jDevice = json::parse(msg_.data());
    json jOutput;
    json jContent;
    json jChannels = jDevice["channel"];
    STATUS_OK_MACRO(jOutput);
    jContent["name"] = jChannels["channelname"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}


void CmdExecutor::panTiltStep(MsgHeader * pHd, const void * msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    STATUS_OK_MACRO(jOutput);
    jContent["results"] = jDevice["results"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::addPushNotificationService(MsgHeader * pHd, const void * msg, int)
{
	if(0 == strcmp((const char *)msg,"no data"))
	{
		g_waitmsg = false;
		string s = "command failed!";
		printError(s.c_str());
		return;
	}
	json jOutput;
	json jContent;
	json jDevice = json::parse((const char *)msg);
	string res = jDevice["result"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
		cout << jOutput.dump();
		g_waitmsg = false;
		return;
	}
	else
	{
		string s = "addPushNotificationService error! ";
	    printError(s.c_str());
	    g_waitmsg = false;
	}
}

void CmdExecutor::StartSpeaker(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
	string res = jDevice["results"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
	    jContent["url"] = jDevice["url"];
	    //jContent["duration"] = jDevice["duration"];
	    jOutput["content"] = jContent;
	    cout << jOutput.dump();
	    g_waitmsg = false;
		return;
	}
	else
	{
		string s = "command failed!";
	    printError(s.c_str());
	    g_waitmsg = false;
	}
}

void CmdExecutor::zoomStep(MsgHeader * pHd, const void * msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
	string res = jDevice["results"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
	    cout << jOutput.dump();
	    g_waitmsg = false;
		return;
	}
	else
	{
		string s = "command failed! camera not support ptz  , in ControlProgress or pos is max or min";
	    printError(s.c_str());
	    g_waitmsg = false;
	}
    
}

void CmdExecutor::addEventRecordingTriggers(MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
	string res = jDevice["results"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
	    jContent["results"] = jDevice["results"];
	    jOutput["content"] = jContent;
	    cout << jOutput.dump();
	    g_waitmsg = false;
	}
	else
	{
		g_waitmsg = false;
        string s = "command failed!";
        printError(s.c_str());
	}
}

void CmdExecutor::removeEventRecordingTriggers(MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    string res = jDevice["results"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
	    jContent["results"] = jDevice["results"];
	    jOutput["content"] = jContent;
	    cout << jOutput.dump();
	    g_waitmsg = false;
	}
	else
	{
		g_waitmsg = false;
        string s = "command failed!";
        printError(s.c_str());
	}
}

void CmdExecutor::addPushNotificationTriggers(MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    string res = jDevice["results"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
	    jContent["results"] = jDevice["results"];
	    jOutput["content"] = jContent;
	    cout << jOutput.dump();
	    g_waitmsg = false;
	}
	else
	{
		g_waitmsg = false;
        string s = "command failed!";
        printError(s.c_str());
	}
}

void CmdExecutor::removePushNotificationTriggers(MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
   string res = jDevice["results"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
	    jContent["results"] = jDevice["results"];
	    jOutput["content"] = jContent;
	    cout << jOutput.dump();
	    g_waitmsg = false;
	}
	else
	{
		g_waitmsg = false;
        string s = "command failed!";
        printError(s.c_str());
	}
}


void CmdExecutor::queryStorageList(MsgHeader * pHd, const void * msg, int)
{
	if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    string msg_ = (const char *)msg;
    json jDevice = json::parse(msg_.data());
    json jOutput;
    json jContent;
    STATUS_OK_MACRO(jOutput);
	json Storage = jDevice["StorageList"];
    jContent["list"] = Storage["list"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}
void CmdExecutor::GetStorageInfo(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }

    json jDevice = json::parse((const char *)msg);
    json jOutput;
    json jContent;

    STATUS_OK_MACRO(jOutput);
    int totalSize = jDevice["totalSize"];
    int freeSize = jDevice["freeSize"];
	
    jContent["totalSize"] = totalSize;
    jContent["freeSize"] = freeSize;
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::GetCameraCapability(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }

    json jDevice = json::parse((const char *)msg);
    json jOutput;
    json jContent;
    json jChannels;
    STATUS_OK_MACRO(jOutput);
    for(auto &i: jDevice["channels"])
    {
        json jChannel = (json)i;
        json jRespChannel;
        jRespChannel["protocols"] = jChannel["protocol"];
        jRespChannel["channelId"] = jChannel["channelId"];
        jRespChannel["lens"] = jChannel["lens"];
        jRespChannel["video"] = jChannel["video"];
        jRespChannel["audio"] = jChannel["audio"];
        jRespChannel["speaker"] = jChannel["speaker"];
        jChannels.push_back(jRespChannel);
    }
    jContent["channels"] = jChannels;
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::GetVideoFormatPreset(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{

    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    string msg_ = (const char *)msg;
    json jDevice = json::parse(msg_.data());
    json jOutput;
    json jContent;
    STATUS_OK_MACRO(jOutput);
    jContent["value"] = jDevice["value"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}
void CmdExecutor::SetVideoFormatPreset(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
	string msg_s = (const char *)msg;
    json jDevice = json::parse(msg_s);
    string res =  jDevice["result"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else
    {
        g_waitmsg = false;
        string s = "command failed!";
        printError(s.c_str());
    }
}

void CmdExecutor::getAllSettings(MsgHeader * pHd, const void * msg, int)
{
	if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jDevice = json::parse((const char *)msg);
    json jOutput;
    json jContent;
    STATUS_OK_MACRO(jOutput);

    jContent["settings"] = jDevice["settings"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::GetChannelsCapabilities(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jDevice = json::parse((const char *)msg);
    json jOutput;
    json jContent;
    json ChannelsCapabilities = jDevice["ChannelsCapabilities"];
    STATUS_OK_MACRO(jOutput);

    jContent["channels"] = ChannelsCapabilities["channels"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::StartPlayback(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;	
    json jDevice = json::parse((const char *)msg);
    STATUS_OK_MACRO(jOutput);
    jContent["url"] = jDevice["url"];
    jContent["duration"] = jDevice["duration"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::QueryEventListByNumber(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    STATUS_OK_MACRO(jOutput);
    jContent["results"] = jDevice["results"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::QueryEventCalendar(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    STATUS_OK_MACRO(jOutput);
    jContent["results"] = jDevice["results"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::GetChannelInfo(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jChnelInfo = json::parse((const char *)msg);
    json jDevice = jChnelInfo["ChnnelInfo"];
    STATUS_OK_MACRO(jOutput);
    string state = jDevice["status"];
    if(state == "unknown")
    {
        jContent["status"] = jDevice["status"];
        jOutput["content"] = jContent;
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else if(state == "active")
    {
        jContent["status"] = jDevice["status"];
        jContent["name"] = jDevice["name"];
        jContent["firmwareVersion"] = jDevice["firmwareVersion"];
        jContent["serialNumber"] = jDevice["serialNumber"];
        jContent["model"] = jDevice["model"];
        jContent["mac"] = jDevice["mac"];
        jContent["manufacturer"] = jDevice["manufacturer"];
        jContent["type"] = jDevice["type"];
        jContent["ip"] = jDevice["ip"];
        jContent["storageType"] = jDevice["storageType"];
        jContent["network"] = jDevice["network"];
        jContent["wifiSignalStrength"] = jDevice["wifiSignalStrength"];
        jContent["batteryLevel"] = jDevice["batteryLevel"];
        jOutput["content"] = jContent;
        cout << jOutput.dump();
        g_waitmsg = false;
    }
}

void CmdExecutor::StartEventDownloadwithURL(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    STATUS_OK_MACRO(jOutput);
    jContent["downloadUrl"] = jDevice["downloadUrl"];
    jContent["filesize"] = jDevice["filesize"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::SetEventRecordingTriggers(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    //json jContent;
    json jDevice = json::parse((const char *)msg);
    string res = jDevice["results"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        //jOutput["content"] = jContent;
        cout << jOutput.dump();
        g_waitmsg = false;
    }
    else
    {
        string s = "command failed!" ;
        printError(s.c_str());
        g_waitmsg = false;
    }
}

void CmdExecutor::GetEventRecordingTriggers(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    STATUS_OK_MACRO(jOutput);
    jContent["triggers"] = jDevice["triggers"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::EnableAllLocalRecording(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    //json jContent;
    json jDevice = json::parse((const char *)msg);
    string res = jDevice["results"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        //jOutput["content"] = jContent;
        cout << jOutput.dump();
        g_waitmsg = false;
    }
    else
    {
        string s = "command failed!" ;
        printError(s.c_str());
        g_waitmsg = false;
    }
}

void CmdExecutor::IsAllLocalRecordingEnabled(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    string res = jDevice["results"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        jContent["enable"] = jDevice["isall"]["enable"];
        jOutput["content"] = jContent;
        cout << jOutput.dump();
        g_waitmsg = false;
    }
    else
    {
        string s = "command failed!" ;
        printError(s.c_str());
        g_waitmsg = false;
    }
}

void CmdExecutor::GetName(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    STATUS_OK_MACRO(jOutput);
    jContent["name"] = jDevice["devinfo"]["name"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::SetName(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jDevice = json::parse((const char *)msg);
    string res = jDevice["result"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
    }
}

void CmdExecutor::Reboot(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jDevice = json::parse((const char *)msg);
    string res = jDevice["result"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
    }
}

void CmdExecutor::GetTunnelServerPorts(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    STATUS_OK_MACRO(jOutput);
    jContent["value"] = jDevice["Serverports"]["value"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::UpgradeFirmware(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jDevice = json::parse((const char *)msg);
    string res =  jDevice["result"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
    }
}

void CmdExecutor::WriteFirmware(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jDevice = json::parse((const char *)msg);
    string res =  jDevice["result"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else
    {
        g_waitmsg = false;
        string s = "Disable auto upgrde!";
        printError(s.c_str());
    }
}

void CmdExecutor::SetChannelName(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
	string msg_s = (const char *)msg;
    json jDevice = json::parse(msg_s);
    string res =  jDevice["result"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else
    {
        g_waitmsg = false;
        string s = "command failed!";
        printError(s.c_str());
    }
}

void CmdExecutor::EnableAlarmOutput(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jDevice = json::parse((const char *)msg);
    bool res =  jDevice["value"];
    if(res == true)
    {
        STATUS_OK_MACRO(jOutput);
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else
    {
        g_waitmsg = false;
        string s = "command failed!";
        printError(s.c_str());
    }
}

void CmdExecutor::IsAlarmOutputEnabled(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jDevice = json::parse((const char *)msg);
    json jContent;
    STATUS_OK_MACRO(jOutput);
    jContent["value"] = jDevice["value"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::setPushNotificationTriggers(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jDevice = json::parse((const char *)msg);
    string res =  jDevice["result"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else
    {
        g_waitmsg = false;
        string s = "command failed!";
        printError(s.c_str());
    }
}

void CmdExecutor::CheckFirmwareUpgradeStatus(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    json res =  jDevice["result"];
    STATUS_OK_MACRO(jOutput);
    jContent["status"] = res["status"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
    return;
}

void CmdExecutor::UpgradeChannelFirmware(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jDevice = json::parse((const char *)msg);
    string res =  jDevice["result"];
    if(res == "true")
    {
        STATUS_OK_MACRO(jOutput);
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else
    {
        g_waitmsg = false;
        string s = "command failed!";
        printError(s.c_str());
    }
}

void CmdExecutor::CheckChannelUpgradeStatus(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    json res =  jDevice["result"];
    STATUS_OK_MACRO(jOutput);
    jContent["status"] = res["status"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
    return;
}

void CmdExecutor::EnablePushNotification(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jDevice = json::parse((const char *)msg);
    bool res =  jDevice["value"];
    if(res == true)
    {
        STATUS_OK_MACRO(jOutput);
        cout << jOutput.dump();
        g_waitmsg = false;
        return;
    }
    else
    {
        g_waitmsg = false;
        string s = "command failed!";
        printError(s.c_str());
    }
}

void CmdExecutor::IsPushNotificationEnabled(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jDevice = json::parse((const char *)msg);
    json jContent;
    STATUS_OK_MACRO(jOutput);
    jContent["value"] = jDevice["value"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}


void CmdExecutor::formatStorage(MsgHeader * pHd, const void * msg, int)
{
	if(0 == strcmp((const char *)msg, "no data"))
	{
		g_waitmsg = false;
		string s = "command failed!";
		printError(s.c_str());
		return;
	}
	json jOutput;
	json jDevice = json::parse((const char *)msg);
	string res = jDevice["result"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
		cout << jOutput.dump();
		g_waitmsg = false;
		return;
	}
	else
	{
		g_waitmsg = false;
		string s = "command failed!";
		printError(s.c_str());
	}
}

void CmdExecutor::StartZoomIn(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
	string res = jDevice["results"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
	    cout << jOutput.dump();
	    g_waitmsg = false;
		return;
	}
	else
	{
		string s = "command failed! camera not support ptz";
	    printError(s.c_str());
	    g_waitmsg = false;
	}
}

void CmdExecutor::StartZoomOut(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
	string res = jDevice["results"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
	    cout << jOutput.dump();
	    g_waitmsg = false;
		return;
	}
	else
	{
		string s = "command failed! camera not support ptz";
	    printError(s.c_str());
	    g_waitmsg = false;
	}
}

void CmdExecutor::StopZoomInOut(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
	string res = jDevice["results"];
	if(res == "true")
	{
		STATUS_OK_MACRO(jOutput);
	    cout << jOutput.dump();
	    g_waitmsg = false;
		return;
	}
	else
	{
		string s = "command failed! camera not support ptz";
	    printError(s.c_str());
	    g_waitmsg = false;
	}
}

void CmdExecutor::QueryEventList(CmdExecutor::MsgHeader *pHd, const void *msg, int)
{
    if(0 == strcmp((const char *)msg, "no data"))
    {
        g_waitmsg = false;
        string s = "command failed!" ;
        printError(s.c_str());
        return;
    }
    json jOutput;
    json jContent;
    json jDevice = json::parse((const char *)msg);
    STATUS_OK_MACRO(jOutput);
    jContent["value"] = jDevice["value"];
	jContent["totalCount"] = jDevice["totalCount"];
	jContent["countOfThisQuery"] = jDevice["countOfThisQuery"];
    jOutput["content"] = jContent;
    cout << jOutput.dump();
    g_waitmsg = false;
}

void CmdExecutor::replyTest(CmdExecutor::MsgHeader *pHd, const void *buf, int)
{
    g_waitmsg = false;
    std::string msg("reply from server, test ok !");
    sendMsg(pHd, msg.data(), msg.size());
}

